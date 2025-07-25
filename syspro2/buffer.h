typedef struct 
{
    int *buf;
    int start;
    int finish;
    int count;
    int max;
} myBuffer;

void bfInit(myBuffer *d,int size);

void bfAdd(myBuffer *d,int num);

int bfGet(myBuffer *d);

void bfDestroy(myBuffer *d);

int bfEmpty(myBuffer *d);

int bfFull(myBuffer *d);