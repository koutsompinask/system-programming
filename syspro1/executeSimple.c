#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <signal.h>
#include <errno.h>
#include <fnmatch.h>
#include "parcer.h"
#include "defs.h"

int signalCalled=0;

void handler(int signo){
    switch (fork()){
        case 0: 
            exit(0);
        case -1:
            perror("error in fork\n");
            exit(-1);
        default:
            signalCalled=1;
            return;
    }
}

int execute(const char * executable,const int fdInput,const int fdOutput,char **args);
int special(char *dir,char *pattern,char ***m);

int executeSimple(char *command){
    char *words[MAXWORD];   
    int status;
    int i=0;
    int input=-1,fdInput=0;
    int output=-1,fdOutput=1;
    int append=0,background=0;
    int firstSpecialCharacter=-1; //find last argument
    char *token;
    token=strtok_r(command,";",&command);
    if (token==NULL) return 0;
    parcer(token,&output,&input,&append,&background,&firstSpecialCharacter,&i,words);
    fflush(stdout);
    if (i==0) return 0;
    if (strcmp(words[0],"exit")==0){
        for (int j=0;j<i;j++) free(words[j]);
        return 1;
    }    
    if (strcmp(words[0],"history")==0){
        for (int j=0;j<i;j++) free(words[j]);
        return 2;
    }
    if (strcmp(words[0],"cd")==0){
        for (int j=0;j<i;j++) free(words[j]);
        return 3;
    }
    if (strcmp(words[0],"createalias")==0 || strcmp(words[0],"destroyalias")==0){
        for (int j=0;j<i;j++) free(words[j]);
        return 4;
    }
    //check for input redirect
    if (input>0 && input<i){
        fdInput=open(words[input],O_CREAT|O_RDONLY,PERMS);
        if (fdInput<0){
            perror("error in opening file");
            for (int j=0;j<i;j++) free(words[j]);
            return -1;
        }
    }
    //check for output redirect
    if (output>0 && output<i){
        int flag=O_CREAT|O_WRONLY;
        if (append) flag=flag|O_APPEND; //add append flag 
        else flag=flag|O_TRUNC; // else truncade file before rewriting
        fdOutput=open(words[output],flag,PERMS);
        if (fdOutput<0){
            perror("error in opening file");
            if (fdInput!=STDIN_FILENO) close(fdInput);
            for (int j=0;j<i;j++) free(words[j]);
            return -1;
        }
    }
    // make the arguments table
    if (firstSpecialCharacter==-1) firstSpecialCharacter = i;//no special character
    //printf("fsc is %d\n",firstSpecialCharacter);
    int spec=0,counter=firstSpecialCharacter+1,extra,k=0;
    char **args=malloc(sizeof(char*)*counter);
    if (args==NULL){
        perror("error in malloc");
        if (fdInput!=STDIN_FILENO) close(fdInput);
        if (fdOutput!=STDOUT_FILENO) close(fdOutput);
        for (int j=0;j<i;j++) free(words[j]);
        return -1;
    }
    char **matches;
    for (int j=0;j<firstSpecialCharacter;j++){
        //check for env vars '$'
        if (words[j][0]=='$'){
            char* temp=getenv((words[j])+1);
            if (temp==NULL) temp="\n";
            args[k]=malloc(strlen(temp)+1);
            if (args[k]==NULL){ perror("error in malloc"); exit(1); }
            strcpy(args[k],temp);
            k++;
        }
        //check for wild chars '?*
        else if(strchr(words[j],'?')!=NULL || strchr(words[j],'*')!=NULL){
            //replace word with all words that match
            char cwd[256];
            getcwd(cwd,sizeof(cwd));
            extra=special(cwd,words[j],&matches);
            //returns #extra words at matches
            counter+=extra-1;
            args=realloc(args,sizeof(char*)*counter);
            if (args==NULL){ perror("error in realloc"); exit(1); }
            for (int l=0;l<extra;l++){
                args[k]=matches[l];
                k++;
            }
            if (extra) free(matches);
            spec=1;
        }
        else{
            args[k]=malloc(strlen(words[j])+1);
            if (args[k]==NULL){ perror("error in malloc"); exit(1); }
            strcpy(args[k],words[j]);
            k++;
        }
        //printf("arg %d)%s\n",j,args[j]);
    }
    args[counter-1]=NULL;
    int pid=fork();
    switch (pid)
    {
    case -1:
        perror("error in fork");
        if (fdInput!=STDIN_FILENO) close(fdInput);
        if (fdOutput!=STDOUT_FILENO) close(fdOutput);
        for (int j=0;j<i;j++) free(words[j]);
        for (int j=0;j<counter-1;j++) free(args[j]);
        free(args);
        return -1;
    case 0: ;
        static struct sigaction act;
        act.sa_handler=SIG_DFL;
        sigfillset(&(act.sa_mask));
        sigaction(SIGINT, &act ,NULL);
        execute(words[0],fdInput,fdOutput,args);
        exit(1);
    default: ;
        int retPid;
        if (!background){//wait only if process is not in background
            static struct sigaction act;
            act.sa_handler=handler;
            sigfillset(&(act.sa_mask));
            sigaction(SIGTSTP, &act ,NULL);
            retPid = wait(&status);
            while(retPid!=pid && signalCalled==0) {
                //stop if there is nothing left to wait for (avoids spinning on ECHILD)
                if (retPid<0 && errno!=EINTR){
                    perror("error in wait");
                    break;
                }
                //collected wrong child (procces that was waiting in the background)
                retPid=wait(&status);
            }
            //reset global var
            if (signalCalled) signalCalled=0;
            //reset handler
            act.sa_handler=SIG_IGN;
            sigfillset(&(act.sa_mask));
            sigaction(SIGTSTP, &act ,NULL);
        }
        /*close files if opened and 
        check for errors in the process*/
        if (fdInput != STDIN_FILENO){
            if (close(fdInput)<0) perror("error in closing file");
        }
        if (fdOutput != STDOUT_FILENO){
            if (close(fdOutput)<0) perror("error in closing file");
        }      
    }
    //free args and words
    for (int j=0;j<i;j++) free(words[j]);
    for (int j=0;j<counter-1;j++) free(args[j]);
    free(args);
    return 0;
}


int execute(const char * executable,const int fdInput,const int fdOutput,char **args){  
    if (fdInput!=0) {
        if(dup2(fdInput,0)<0) perror("error in dup\n");
    }
    if (fdOutput!=0) {
        if(dup2(fdOutput,1)<0) perror("error in dup\n");
    }
    if(execvp(executable,args)<0){
        perror("error in execute\n");
        return -1;
    }
    return 0;
}

int special(char *dir,char *pattern,char ***m){
    char **matches;
    int count = 0;
    DIR * d=opendir(dir);
    struct dirent *di;
    while(d!=NULL && (di=readdir(d))!=NULL){
        if (fnmatch(pattern,di->d_name,0)==0){
            if (count==0) {
                matches=malloc(sizeof(char*));
                if (matches==NULL){ perror("error in malloc"); exit(1); }
            }//printf("matched %s\n",di->d_name);
            else {
                matches=realloc(matches,sizeof(char*)*(count+1));
                if (matches==NULL){ perror("error in realloc"); exit(1); }
            }
            matches[count]=malloc(strlen(di->d_name)+1);
            if (matches[count]==NULL){ perror("error in malloc"); exit(1); }
            strcpy(matches[count],di->d_name);
            count++;
        }
    }
    if (d!=NULL) closedir(d);
    //if no match
    if (count==0){
        matches=malloc(sizeof(char*));
        if (matches==NULL){ perror("error in malloc"); exit(1); }
        matches[0]=malloc(strlen(pattern)+1);
        if (matches[0]==NULL){ perror("error in malloc"); exit(1); }
        strcpy(matches[0],pattern);
        count++;
    }
    *m=matches;
    return count;
}
