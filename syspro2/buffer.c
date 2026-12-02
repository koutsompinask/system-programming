#include "buffer.h"
#include <stdlib.h>
#include <stdio.h>

//cyclic buffer 

void bfInit(myBuffer *d,int size){ //initialize
    if (size<1) size=1;
    d->buf=malloc(size*sizeof(int));
    if (d->buf==NULL){
        perror("bfInit: malloc");
        exit(EXIT_FAILURE);
    }
    d->start=0;
    d->finish=0;
    d->count=0;
    d->max=size;
    for (int i=0;i<size;i++) d->buf[i]=-1; //init each value to -1 just for debugging purposes
    return;
}

void bfAdd(myBuffer *d,int num){ //add element
    if (d->count==d->max){
        printf("buffer is full\n");
        return;
    }
    d->buf[d->finish]=num;
    d->finish++;
    if (d->finish == d->max) d->finish=0; //reset finish index
    d->count++;
}

int bfGet(myBuffer *d){ //get first element 
    if (d->count==0){
        printf("empty buffer");
        return -1;
    }
    int x=d->buf[d->start];
    d->buf[d->start]=-1;
    d->start++;
    if (d->start==d->max) d->start=0;
    d->count--;
    return x;
}

void bfDestroy(myBuffer *d){ //memory management
    free(d->buf);
    d->buf=NULL;
}

int bfEmpty(myBuffer *d){
    return (d->count==0);
}

int bfFull(myBuffer *d){
    return (d->count==d->max);
}