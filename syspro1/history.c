#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "history.h"

void storeInHistory(char *buff,historyKeeper *hist){
    if(hist->finish==hist->start && hist->isEmpty==0){
        //table is full and we have to rewrite
        hist->start++;
        if (hist->start==MAXHISTORY){
            hist->start=0;
        }
    }
    strncpy(hist->history[hist->finish],buff,MAXCHARS-1);
    hist->history[hist->finish][MAXCHARS-1]='\0';
    if(hist->isEmpty) hist->isEmpty=0;
    hist->finish++;
    if(hist->finish==MAXHISTORY){
        hist->finish=0;
    }
}

void printHistory(historyKeeper hist){
    if (hist.isEmpty) {
        //no entry
        printf("\n");
        return;
    }
    int i=hist.start;
    int index;
    //surelly one
    do
    {   
        index=i-hist.start;
        if (index<0) index+=MAXHISTORY;
        printf("%d)%s",index,hist.history[i]);
        i++;
        if(i==MAXHISTORY) i=0;
    } while (i!=hist.finish);
    return;
}

