typedef struct partyVotes
{
    int votes;
    char *name;
    struct partyVotes *next; 
} partyVotes;


typedef struct 
{
    int count;
    partyVotes **table;
    
} hashVotes;

void voteInit(hashVotes *ht,int buckets);

int voteAddOrCount(char *name,hashVotes *ht);

void votePrintAndDestroy(hashVotes *ht,FILE *fd);