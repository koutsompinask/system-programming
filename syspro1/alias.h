typedef struct alias{
    int count;
    char **alias;
} alias;

void printAlias(alias A);
void storeAlias(alias *A,char *key,char *val);
void deleteAlias(alias *A,char *key);
int getAlias(alias *A,char *key,char *ret);