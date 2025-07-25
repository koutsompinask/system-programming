#include "defs.h"
#define MAXHISTORY 20

typedef struct 
{
    int start;
    int finish;
    char history[MAXHISTORY][MAXCHARS];
    int isEmpty;
} historyKeeper;

void storeInHistory(char *buff,historyKeeper *hist);
void printHistory(historyKeeper hist);