#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash.h"

//hash table for name storing (to prevent duplicates)

void hashInit(hashTable *ht,int buckets){
    ht->count=buckets;
    ht->table=malloc(sizeof(hashItem*)*buckets);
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

//add name if it doesnt exist, else return -1
int hashAddIfNew(char *name,char *surname,hashTable *ht){
    hashItem *x=malloc(sizeof(hashItem));
    x->name=malloc(strlen(name)+1);
    x->surname=malloc(strlen(surname)+1);
    strcpy(x->name,name);
    strcpy(x->surname,surname);
    int v=hashFunc(x,ht->count);
    hashItem *temp=ht->table[v];
    hashItem **ptr=&(ht->table[v]);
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
