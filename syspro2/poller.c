#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>	     /* sockets */
#include <sys/types.h>	     /* sockets */
#include <sys/socket.h>	     /* sockets */
#include <netinet/in.h>	     /* internet sockets */
#include <netdb.h>	         /* gethostbyaddr */
#include <stdlib.h>	         /* exit */
#include <signal.h>          /* signal */
#include <pthread.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include "buffer.h"
#include "hash.h"
#include "votes.h"

pthread_mutex_t mtxBuff = PTHREAD_MUTEX_INITIALIZER; //mutex for buffer
pthread_mutex_t mtxHash = PTHREAD_MUTEX_INITIALIZER; //mutex for hash table of names (used to see if somebody has already voted)
pthread_mutex_t mtxVotes = PTHREAD_MUTEX_INITIALIZER; //mutex for hash table of Votes (store parties and their votes)
pthread_mutex_t mtxLog = PTHREAD_MUTEX_INITIALIZER; //mutex for writing to file (pol-log)
pthread_cond_t readc,writec; //condition vars for reading (threads) and writing  (main-thread)
volatile sig_atomic_t stop=0; //flag that becomes 1 when sigint is given
FILE *pLog,*pStats;
void *thread_child(void *data);
void child_server(int newsock);

void perror_exit(char *message) {
    perror(message);
    exit(EXIT_FAILURE);
}

void ctrlc_handler(int sig){
    stop=1;//change stop flag to 1
    pthread_cond_broadcast(&readc);//if any worker thread is waiting make it continue
    return;
}

int isNumeric(char *x){
    if (x[0]=='\0') return 0;//empty string is not a number
    for (int i=0;x[i]!='\0';i++) 
        if (!(x[i]>='0' && x[i]<='9')) return 0;//false
    //else 
    return 1; 
}

myBuffer *buf;
hashTable *ht;
hashVotes *voteTable;

int main(int argc, char *argv[]) {

    //set signal handler
    struct sigaction act;
    memset(&act,0,sizeof(act));
    act.sa_handler=ctrlc_handler;
    sigemptyset(&act.sa_mask);
    act.sa_flags=0;
    sigaction(SIGINT,&act,NULL);
    signal(SIGPIPE,SIG_IGN);//a client that disconnects early must not kill the server

    int port, sock, newsock;
    struct sockaddr_in server;

    pthread_cond_init(&readc,NULL);
    pthread_cond_init(&writec,NULL);

    // check args
    if (argc != 6){
        printf("wrong number of arguments given\n");
        printf("usage: ./poller [portnum] [numWorkerThreads] [bufferSize] [poll-log] [poll-status]\n");
        exit(-1);
    }

    if (!isNumeric(argv[1])){
        printf("port must be numeric, %s given\n",argv[1]);
        exit(-1);
    }
    if (!isNumeric(argv[2])){
        printf("numOfThreads must be numeric, %s given\n",argv[2]);
        exit(-1);
    }
    if (!isNumeric(argv[3])){
        printf("buffer size must be numeric, %s given\n",argv[3]);
        exit(-1);
    }
    //at most 9 digits so atoi can not overflow
    if (strlen(argv[1])>9 || strlen(argv[2])>9 || strlen(argv[3])>9){
        printf("arguments are too large\n");
        exit(-1);
    }
    port = atoi(argv[1]);
    int numOfThreads=atoi(argv[2]);
    int bufferSize=atoi(argv[3]);
    if (port<1 || port>65535){
        printf("port must be between 1 and 65535, %s given\n",argv[1]);
        exit(-1);
    }
    if (numOfThreads<1){
        printf("numOfThreads must be at least 1, %s given\n",argv[2]);
        exit(-1);
    }
    if (bufferSize<1){
        printf("buffer size must be at least 1, %s given\n",argv[3]);
        exit(-1);
    }
    pthread_t *threads=malloc(sizeof(pthread_t)*numOfThreads);
    if (threads==NULL) perror_exit("malloc");
    memset(&server,0,sizeof(server));

    struct sockaddr *serverptr=(struct sockaddr *)&server;

    buf=malloc(sizeof(myBuffer));
    ht=malloc(sizeof(hashTable));
    voteTable=malloc(sizeof(hashVotes));
    if (buf==NULL || ht==NULL || voteTable==NULL) perror_exit("malloc");

    bfInit(buf,bufferSize);
    hashInit(ht,100);
    voteInit(voteTable,10);
    //create files
    if ((pLog=fopen(argv[4],"w"))==NULL)
        perror_exit("fopen");
    if ((pStats=fopen(argv[5],"w"))==NULL)
        perror_exit("fopen");

    /* Create socket */
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
        perror_exit("socket");
    server.sin_family = AF_INET;       /* Internet domain */
    server.sin_addr.s_addr = htonl(INADDR_ANY);
    server.sin_port = htons(port);      /* The given port */
    /* Bind socket to address */
    if (bind(sock, serverptr, sizeof(server)) < 0)
        perror_exit("bind");
    /* Listen for connections */
    if (listen(sock, 128) < 0) perror_exit("listen");
    printf("Listening for connections to port %d\n", port);

    //create threads
    int created=0;
    for (int i =0 ; i<numOfThreads ; i++){
        if (pthread_create(&(threads[i]),NULL,thread_child,NULL)!=0){
            fprintf(stderr,"could not create worker thread %d\n",i);
            break;
        }
        created++;
    }
    if (created==0){
        fprintf(stderr,"no worker threads available, exiting\n");
        exit(EXIT_FAILURE);
    }
    numOfThreads=created;

    while (!stop) {
        /* accept connection */
    	if ((newsock = accept(sock, NULL, NULL)) < 0) {
            if (stop) break; //if accept was interupted because of ctrl-c dont throw error, just exit loop
            perror_exit("accept");
        }
    	printf("Accepted connection\n");
        
        // put newsock in buffer using mtx and cond
        pthread_mutex_lock(&mtxBuff);

        while (bfFull(buf)){ //if buffer full wait for someone to read
            pthread_cond_wait(&writec,&mtxBuff);
        }

        bfAdd(buf,newsock);

        if (buf->count==1) pthread_cond_broadcast(&readc);
        //if buffer was empty signal that a connection was added
        pthread_mutex_unlock(&mtxBuff);
        
    }
    //exited loop (means stop == 1) 
    //collect threads
    for (int i=0;i<numOfThreads;i++){
        pthread_join(threads[i],NULL);
    }
    //close connections that were accepted but never served
    while (!bfEmpty(buf)) close(bfGet(buf));
    //destroy mutexes
    pthread_mutex_destroy(&mtxBuff);
    pthread_mutex_destroy(&mtxHash);
    pthread_mutex_destroy(&mtxVotes);
    pthread_mutex_destroy(&mtxLog);

    //free memory (buffer, hashtables)
    bfDestroy(buf);
    free(buf);
    hashDestroy(ht);
    free(ht);
    votePrintAndDestroy(voteTable,pStats); //alse creates poll-stats
    free(voteTable);

    fclose(pLog);
    fclose(pStats);

    free(threads);
    pthread_cond_destroy(&readc);
    pthread_cond_destroy(&writec);
    close(sock);
    return 0;
}

//main thread function
void *thread_child(void *data){
    //block signal so that signal handler executes only from main thread
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set,SIGINT);
    if(pthread_sigmask(SIG_BLOCK,&set,NULL)!=0){
        fprintf(stderr,"sigmask failed\n");
        return (void *) 0;
    }

    while(!stop){
        pthread_mutex_lock(&mtxBuff);
        while (bfEmpty(buf)){//if buffer is empty wait for writer to add a con
            if (stop) { //if cond var was signaled but buffer is still empty , check if the stop flag was changed
                pthread_mutex_unlock(&mtxBuff);
                //pthread_ext(NULL) //-> this gives valgrind "still reachable" in di linux (apparently pthread_exit calls pthread_cancel which causes this leak)
                return (void *) 0;
            }
            pthread_cond_wait(&readc,&mtxBuff);
        }

        int sock=bfGet(buf);//get first socket number from buffer

        if (buf->count==buf->max-1) pthread_cond_signal(&writec); 
        //if buffer was full signal writer that a space was created
        pthread_mutex_unlock(&mtxBuff);
        child_server(sock); //call helper function
    }
    return (void *) 0;
}


//write the whole string to the socket, returns -1 on error
static int sendStr(int sock,const char *s){
    size_t len=strlen(s);
    while (len>0){
        ssize_t w=write(sock,s,len);
        if (w<0){
            if (errno==EINTR) continue;
            perror("write");
            return -1;
        }
        s+=w;
        len-=w;
    }
    return 0;
}

//read one message (at most size-1 bytes), returns bytes read, 0 if peer closed, -1 on error
static int readMsg(int sock,char *b,size_t size){
    ssize_t n;
    do {
        n=read(sock,b,size-1);
    } while (n<0 && errno==EINTR);
    if (n<0){
        perror("read");
        return -1;
    }
    b[n]='\0';
    return (int)n;
}

//truncate s at the first illegal character (letters, plus digits and '_' if allowDigits)
static void sanitise(char *s,int allowDigits){
    int i=0;
    while (s[i]!='\0'){
        char c=s[i];
        int ok=(c>='a' && c<='z') || (c>='A' && c<='Z');
        if (allowDigits && ((c>='0' && c<='9') || c=='_')) ok=1;
        if (!ok) break;
        i++;
    }
    s[i]='\0';
}

//function called from thread
void child_server(int newsock) { //argument is socket for this specific client
    char input[256]="",input2[256]="",reply[320];
    char *name,*surname,*vote,*rest;
    int r;

    if (sendStr(newsock,"SEND NAME PLEASE\n")<0) goto done; //send first message

    if (readMsg(newsock,input,sizeof(input))<=0) goto done; //read response message (name surname)

    rest=input;
    name=strtok_r(rest," \n",&rest);
    surname=(name!=NULL)? strtok_r(rest," \n",&rest) : NULL;
    if (name==NULL || surname==NULL){
        sendStr(newsock,"INVALID NAME\n");
        goto done;
    }
    //checking for illegal chars that might break the save mechanism
    sanitise(name,0);
    sanitise(surname,0);
    if (name[0]=='\0' || surname[0]=='\0'){
        sendStr(newsock,"INVALID NAME\n");
        goto done;
    }

    //save name to hash table but check if it exists first (with use of mutex)
    pthread_mutex_lock(&mtxHash);
    r=hashAddIfNew(name,surname,ht);
    pthread_mutex_unlock(&mtxHash);
    if (r==-1){ //if it already exists
        sendStr(newsock,"ALREADY VOTED\n"); //send message and close connection
        goto done;
    }
    if (r!=0){
        sendStr(newsock,"SERVER ERROR\n");
        goto done;
    }
    //else succesfull

    if (sendStr(newsock,"SEND VOTE PLEASE\n")<0) goto done;//send message

    if (readMsg(newsock,input2,sizeof(input2))<=0) goto done; //read vote

    rest=input2;
    vote=strtok_r(rest," \n",&rest);
    if (vote!=NULL) sanitise(vote,1);
    if (vote==NULL || vote[0]=='\0'){
        sendStr(newsock,"INVALID VOTE\n");
        goto done;
    }

    //save vote
    pthread_mutex_lock(&mtxVotes);
    r=voteAddOrCount(vote,voteTable);
    pthread_mutex_unlock(&mtxVotes);
    if (r!=0){
        sendStr(newsock,"SERVER ERROR\n");
        goto done;
    }

    //write to pol-log file
    pthread_mutex_lock(&mtxLog);
    fprintf(pLog,"%s %s %s\n",name,surname,vote);
    fflush(pLog);
    pthread_mutex_unlock(&mtxLog);

    snprintf(reply,sizeof(reply),"VOTE for Party %s RECORDED\n",vote);
    sendStr(newsock,reply); //send final message

done:
    printf("Closing connection.\n");
    close(newsock);	  /* Close socket */
}
