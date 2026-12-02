#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "votes.h"

//hash table for parties and their votes (just for storing to create results)

void voteInit(hashVotes *ht,int buckets){
    ht->count=buckets;
    ht->table=malloc(sizeof(partyVotes*)*buckets);
    if (ht->table==NULL){
        perror("voteInit: malloc");
        exit(EXIT_FAILURE);
    }
    for (int i=0;i<buckets;i++){
        ht->table[i]=NULL;
    }
}

// Djb2 hash function copied from stack overflow
int hashFunction(char *str,int buckets){
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */

    return hash % buckets;
}

int voteAddOrCount(char *name,hashVotes *ht){
    int v=hashFunction(name,ht->count);
    partyVotes *temp=ht->table[v];
    while(temp!=NULL){
        if (strcmp(temp->name,name)==0){
            //foundparty
            temp->votes++;
            return 0;// success
        }
        temp = temp->next;
    }
    //else got out without finding it
    partyVotes *x=malloc(sizeof(partyVotes));
    if (x==NULL) return -1;
    x->name=malloc(strlen(name)+1);
    if (x->name==NULL){
        free(x);
        return -1;
    }
    strcpy(x->name,name);
    x->votes=1;
    x->next=ht->table[v];
    ht->table[v]=x;
    //added new party
    return 0; //success
}


//method called for creating result , 
//printing result and freeing memory at the same time 
//(only used at the end of the poller to create poll-stats)
void votePrintAndDestroy(hashVotes *ht,FILE *fd){
    for (int i=0;i<ht->count;i++){
        partyVotes *temp=ht->table[i];
        partyVotes *next;
        while (temp!=NULL){
            //no need for mutex only main thread writes stats
            fprintf(fd,"%s %d\n",temp->name,temp->votes);
            fflush(fd);
            free(temp->name);
            next=temp->next;
            free(temp);
            temp=next;
        }
    }
    free(ht->table);
}
