#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "defs.h"
#include "alias.h"

void storeAlias(alias *A,char *key,char *val){
    if (key==NULL || val==NULL) return;
    if (strlen(val)>=MAXCHARS) {
        fprintf(stderr,"alias value too long\n");
        return;
    }
    char **table;
    if (A->count==0) {
        table=malloc(2*(sizeof(char*)));
    }
    else {
        table=realloc(A->alias,2*(A->count+1)*(sizeof(char*)));
    }
    if (table==NULL){
        perror("error in alias allocation");
        return;
    }
    A->alias=table;
    char *k=malloc(strlen(key)+1);
    char *v=malloc(strlen(val)+1);
    if (k==NULL || v==NULL){
        perror("error in alias allocation");
        free(k);
        free(v);
        if (A->count==0){
            free(A->alias);
            A->alias=NULL;
        }
        return;
    }
    strcpy(k,key);
    strcpy(v,val);
    A->alias[2*(A->count)]=k;
    A->alias[2*(A->count)+1]=v;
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
        A->alias=NULL;
        A->count=0;
        return;
    }
    for (i=0;i<A->count;i++){
        if (strcmp(key,A->alias[2*i])==0){
            A->count--;
            free(A->alias[2*i]);
            free(A->alias[2*i+1]);
            //move last in it's place (if its not last)
            if(i!=A->count){
                A->alias[2*i]=A->alias[2*(A->count)];
                A->alias[2*i+1]=A->alias[2*(A->count)+1];
            }
            if (A->count==0){
                free(A->alias);
                A->alias=NULL;
            }
            else {
                char **table=realloc(A->alias,2*(A->count)*(sizeof(char*)));
                if (table!=NULL) A->alias=table;
            }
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
    if (key==NULL) return 0;
    for (i=0;i<A->count;i++){
        if (strcmp(key,A->alias[2*i])==0){
            strcpy(ret,A->alias[2*i+1]);
            return 1;
        }
    }
    return 0;
}