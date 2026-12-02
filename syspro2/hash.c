#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash.h"

//hash table for name storing (to prevent duplicates)

void hashInit(hashTable *ht,int buckets){
    ht->count=buckets;
    ht->table=malloc(sizeof(hashItem*)*buckets);
    if (ht->table==NULL){
        perror("hashInit: malloc");
        exit(EXIT_FAILURE);
    }
    for (int i=0;i<buckets;i++){
        ht->table[i]=NULL;
    }
}

// Djb2 hash function copied from stack overflow (good for strings hashing)
int hashFunc(hashItem *x,int buckets){
    unsigned long hash = 5381;
    int c;
    char *str=x->name;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    
    str=x->surname;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */

    return hash % buckets;
}

//add name if it doesnt exist (returns 0), return -1 if it already exists, -2 if out of memory
int hashAddIfNew(char *name,char *surname,hashTable *ht){
    hashItem *x=malloc(sizeof(hashItem));
    if (x==NULL) return -2;
    x->name=malloc(strlen(name)+1);
    x->surname=malloc(strlen(surname)+1);
    if (x->name==NULL || x->surname==NULL){
        free(x->name);
        free(x->surname);
        free(x);
        return -2;
    }
    strcpy(x->name,name);
    strcpy(x->surname,surname);
    int v=hashFunc(x,ht->count);
    hashItem *temp=ht->table[v];
    while(temp!=NULL){
        if (strcmp(temp->name,x->name)==0 && strcmp(temp->surname,x->surname)==0){
            free(x->name);
            free(x->surname);
            free(x);
            return -1;// -> add failed
        }
        temp = temp->next;
    }
    //else got out without finding it
    x->next=ht->table[v];
    ht->table[v]=x;
    return 0;//succes
}

void hashDestroy(hashTable *ht){ //memory management -> free alloced memory
    for (int i=0;i<ht->count;i++){
        hashItem *temp=ht->table[i];
        hashItem *next;
        while (temp!=NULL){
            free(temp->name);
            free(temp->surname);
            next=temp->next;
            free(temp);
            temp=next;
        }
    }
    free(ht->table);
}
