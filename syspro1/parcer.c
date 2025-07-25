#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>

void addspaces(char *buffer,char **newBuf);

void parcer(char *buffer,int *output,int *input, int *append, int *background, int *firstSpecialCharacter,int *i,char **words){
    char *newBuf=malloc(strlen(buffer)+10);
    addspaces(buffer,&newBuf);
    char *rest=newBuf;
    char *word= strtok_r(rest," ;\t\n",&rest);
    while (word!= NULL){
        if (!strcmp(word,">")){
            *output=*i;
            word=strtok_r(rest," ;\t\n",&rest);
            if (*firstSpecialCharacter==-1) *firstSpecialCharacter=*i;
            continue;
        }
        if (!strcmp(word,">>")){
            *output=*i;
            *append=1;
            word=strtok_r(rest," ;\t\n",&rest);
            if (*firstSpecialCharacter==-1) *firstSpecialCharacter=*i;
            continue;
        }
        if (!strcmp(word,"<")){
            *input=*i;
            word=strtok_r(rest," ;\t\n",&rest);
            if (*firstSpecialCharacter==-1) *firstSpecialCharacter=*i;
            continue;
        }
        if (!strcmp(word,"&") && !strcmp(rest,"")){
            *background=1;
            word=strtok_r(rest," ;\t\n",&rest);
            continue;
        }
        words[*i]=malloc(strlen(word)+1);
        strcpy(words[*i],word);
        (*i)++;
        word = strtok_r(rest," ;\t\n",&rest);
    }
    free(newBuf);
}

void addspaces(char *buffer,char **newBuf){
    int i=0,j=0;
    while(1){
        if (buffer[i]=='<' && i>0){
            if (buffer[i-1] != ' '){
                (*newBuf)[j]=' ';
                j++;
            }
            (*newBuf)[j]=buffer[i];
            i++;
            j++;
            if (buffer[i] != ' ' && buffer[i]!='\0'){
                (*newBuf)[j]=' ';
                j++;
            }
            continue;
        }
        else if (buffer[i]=='>' && i>0){
            if (buffer[i-1] != ' ' && buffer[i-1] != '>'){
                (*newBuf)[j]=' ';
                j++;
            }
            (*newBuf)[j]=buffer[i];
            i++;
            j++;
            if (buffer[i]!=' ' && buffer[i]!='>' && buffer[i]!='\0'){
                (*newBuf)[j]=' ';
                j++;
            }
            continue;
        }
        else if (buffer[i]=='\0'){
            (*newBuf)[j]='\0';
            return;
        }
        else {
            (*newBuf)[j]=buffer[i];
            i++;
            j++;
        }
    }
}