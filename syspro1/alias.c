#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "alias.h"

void storeAlias(alias *A,char *key,char *val){
    if (A->count==0) {
        A->alias=malloc(2*(sizeof(char*)));
    }
    else {
        A->alias=realloc(A->alias,2*(A->count+1)*(sizeof(char*)));
    }
    A->alias[2*(A->count)]=malloc(strlen(key)+1);
    strcpy(A->alias[2*(A->count)],key);
    A->alias[2*(A->count)+1]=malloc(strlen(val)+1);
    strcpy(A->alias[2*(A->count)+1],val);
    A->count++;
}

void deleteAlias(alias *A,char *key){
    int i;
    if (key==NULL){//if null is given delete all
        if (A->count==0) return;
        for(i=0;i<A->count;i++){
            free(A->alias[2*i]);
            free(A->alias[2*i+1]);
        }
        free(A->alias);
        return;
    }
    for (i=0;i<A->count;i++){
        if (strcmp(key,A->alias[2*i])==0){            
            A->count--;
            //copy last in it's place (if its not last)
            if(i!=A->count){
                A->alias[2*i]=realloc(A->alias[2*i],strlen(A->alias[2*(A->count)])+1);
                strcpy(A->alias[2*i],A->alias[2*(A->count)]);
                A->alias[2*i+1]=realloc(A->alias[2*i+1],strlen(A->alias[2*(A->count)+1])+1);
                strcpy(A->alias[2*i+1],A->alias[2*(A->count)+1]);
            }
            free(A->alias[2*(A->count)]);
            free(A->alias[2*(A->count)+1]);
            A->alias=realloc(A->alias,2*(A->count)*(sizeof(char*)));
            break;
        }
    }
    return;
}

void printAlias(alias A){
    for (int i=0;i<A.count;i++){
        printf("%s-%s\n",A.alias[2*i],A.alias[2*i+1]);
    }
}

int getAlias(alias *A,char *key,char *ret){
    int i;
    for (i=0;i<A->count;i++){
        if (strcmp(key,A->alias[2*i])==0){
            strcpy(ret,A->alias[2*i+1]);
            return 1;
        }
    }
    return 0;
}