#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct hashItem
{
    char *name;
    char *surname;
    struct hashItem *next;
} hashItem;

typedef struct 
{
    hashItem **table;
    int count;
} hashTable;

void hashInit(hashTable *ht,int buckets);
int hashAddIfNew(char *name,char *surname,hashTable *ht);
void hashDestroy(hashTable *ht);