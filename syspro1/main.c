#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <time.h>
#include <signal.h>
#include "parcer.h"
#include "executeSimple.h"
#include "executePipe.h"
#include "history.h"
#include "alias.h"

void clearInput(){
    int c;
    while ((c=getchar())!= '\n' && c!=EOF);
}

int checkBasic(char *buff);

int main(int argc,char **argv){
    static struct sigaction act;
    act.sa_handler=SIG_IGN;
    sigfillset(&(act.sa_mask));
    sigaction(SIGINT,&act,NULL);//ignore ctrl c
    sigaction(SIGTSTP,&act,NULL);//ignore ctrl z
    char *buffer=malloc(MAXCHARS);
    if (buffer==NULL){
        perror("error in malloc");
        return 1;
    }
    //char *str;
    int status;
    historyKeeper hist;
    hist.start=0;
    hist.finish=0;
    hist.isEmpty=1;
    size_t maxsize=MAXCHARS;//must match the allocated size of buffer
    int repeat=0;
    alias aliasTable;
    aliasTable.count=0;
    while(1){
        if (!repeat){//if previous command wasnt history
            fflush(stdout);
            fprintf(stdout,"in-mysh-now:>");
            fflush(stdout);
            if (getline(&buffer,&maxsize,stdin)<0){
                //EOF or read error: leave the shell
                if (!feof(stdin)) perror("error in reading command");
                else printf("\n");
                free(buffer);
                deleteAlias(&aliasTable,NULL);
                exit(0);
            }
            char *temp=malloc(strlen(buffer)+1);
            if (temp==NULL){
                perror("error in malloc");
                continue;
            }
            strcpy(temp,buffer);
            char *firstWord=strtok(temp," \n");
            if (firstWord!=NULL) getAlias(&aliasTable,firstWord,buffer);
            free(temp);
        }
        else repeat=0;//reset repeat
        storeInHistory(buffer,&hist);
        int br=0;
        int check=checkBasic(buffer);
        //printf("check was %d\n",check);
        switch (check){
            case 1:
                /* command was "exit" */
                free(buffer);
                deleteAlias(&aliasTable,NULL);
                printf("bye :)\n");
                exit(0);
                break;
            case 2:
                /*command was "history"*/
                printHistory(hist);
                int max=hist.finish-hist.start;
                if (!hist.isEmpty && max==0) max=MAXHISTORY;
                if(max>0) max--;
                int pick=0,cancel=0;
                char y[3];
                char num[10];
                while (1){
                    fprintf(stdout,"pick a number from 0 to %d to re-execute command\n",max);
                    if (fgets(num,sizeof(num),stdin)==NULL){
                        cancel=1;
                        break;
                    }
                    if (strchr(num,'\n')==NULL){
                        fprintf(stderr,"number too long\n");
                        clearInput();
                        continue;
                    }
                    pick=atoi(num);
                    if (pick<=max && pick>=0) break;
                    fprintf(stdout,"invalid number (%d) pls repick or cancel\n",pick);
                    fprintf(stdout,"cancel? (Y/N)");
                    if (fgets(y,sizeof(y),stdin)==NULL){
                        cancel=1;
                        break;
                    }
                    if (strchr(y,'\n')==NULL) clearInput();
                    if (y[0]=='Y' || y[0]=='y'){
                        cancel=1;
                        break;
                    }
                }
                if (!cancel){
                    pick+=hist.start;
                    if (pick>=MAXHISTORY) pick-=MAXHISTORY;
                    strcpy(buffer,hist.history[pick]);
                    repeat=1;
                }
                //break from loop that checks for ";" too
                br=1;
                break;
            case 3: ;
                //command was "cd"
                char *str=buffer;
                char *path;
                strtok_r(str," ",&str);//get cd
                path=strtok_r(str," ;&|\n\t",&str);
                if (path==NULL) path=getenv("HOME");//plain "cd" goes home
                if (path==NULL || chdir(path)<0) perror("error in cd");
                char cwd[256];
                if (getcwd(cwd,sizeof(cwd))!=NULL) printf("%s\n",cwd);
                //break from loop that checks for ";" too
                br=1;
                break;
            case 4: ;
                //command was createalias/destroyalias
                char *temp=buffer;
                char *aliasKey,*aliasValue,*command;
                command=strtok_r(temp," ",&temp);//get "command"
                aliasKey=strtok_r(temp," \n",&temp);//get key
                if (command==NULL || aliasKey==NULL){
                    fprintf(stderr,"alias: missing name\n");
                } else if (strcmp(command,"createalias")==0){
                    aliasValue=strtok_r(temp,"\"",&temp);
                    if (aliasValue==NULL) fprintf(stderr,"createalias: missing \"value\"\n");
                    else storeAlias(&aliasTable,aliasKey,aliasValue);
                } else {
                    deleteAlias(&aliasTable,aliasKey);
                }
                //alias value is in " "
                //printAlias(aliasTable);
                //break from loop that checks for ";" too
                br=1;
                break;
        }
        if (br) continue;;
        char *rest=buffer;
        //loop for multiple commands in single line
        while (strcmp(rest,"")!=0 && strcmp(rest,"\n")!=0){
            char *token;
            token=strtok_r(rest,";\n",&rest);//get first command if there is a ;
            if (token==NULL) break;

            //search for pipes
            char *command,*pipeString=malloc(strlen(token)+1);
            if (pipeString==NULL){
                perror("error in malloc");
                break;
            }
            strcpy(pipeString,token);
            char *pipeRest=pipeString;
            command=strtok_r(pipeRest,"|",&pipeRest);
            if (command!=NULL && strcmp(pipeRest,"")!=0) {
                //there is a pipe
                executePipe(command,pipeRest);
                free(pipeString);
                continue;//next loop
            }
            //else
            free(pipeString); //just reset 
            //end of pipe code//
            //normal execution
            if (executeSimple(token)<0) 
                perror("error in executing command\n");    
        }
    }
    return 0;
}

int checkBasic(char *buff){
    char *temp=malloc(strlen(buff)+1);
    if (temp==NULL){
        perror("error in malloc");
        return 0;
    }
    strcpy(temp,buff);
    char *word=strtok(temp," \n");//get fist word
    int res=0;
    if (word==NULL) res=0;
    else if (strcmp(word,"exit")==0) res=1;
    else if (strcmp(word,"history")==0) res=2;
    else if (strcmp(word,"cd")==0) res=3;
    else if (strcmp(word,"createalias")==0 || strcmp(word,"destroyalias")==0) res=4;
    free(temp);
    return res;
}