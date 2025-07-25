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
#include "buffer.h"
#include "hash.h"
#include "votes.h"

pthread_mutex_t mtxBuff = PTHREAD_MUTEX_INITIALIZER; //mutex for buffer
pthread_mutex_t mtxHash = PTHREAD_MUTEX_INITIALIZER; //mutex for hash table of names (used to see if somebody has already voted)
pthread_mutex_t mtxVotes = PTHREAD_MUTEX_INITIALIZER; //mutex for hash table of Votes (store parties and their votes)
pthread_mutex_t mtxLog = PTHREAD_MUTEX_INITIALIZER; //mutex for writing to file (pol-log)
pthread_cond_t readc,writec; //condition vars for reading (threads) and writing  (main-thread)
int stop=0; //flag that becomes 1 when sigint is given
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
    for (int i=0;i<strlen(x);i++) 
        if (!(x[i]>='0' && x[i]<='9')) return 0;//false
    //else 
    return 1; 
}

myBuffer *buf;
hashTable *ht;
hashVotes *voteTable;

void main(int argc, char *argv[]) {

    //set signal handler
    struct sigaction act;
    act.sa_handler=ctrlc_handler;
    sigemptyset(&act.sa_mask);
    act.sa_flags=0;
    sigaction(SIGINT,&act,NULL);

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
    port = atoi(argv[1]);
    int numOfThreads=atoi(argv[2]);
    pthread_t *threads=malloc(sizeof(pthread_t)*numOfThreads);

    struct sockaddr *serverptr=(struct sockaddr *)&server;

    buf=malloc(sizeof(myBuffer));
    ht=malloc(sizeof(hashTable));
    voteTable=malloc(sizeof(hashVotes));

    bfInit(buf,atoi(argv[3]));
    hashInit(ht,100);
    voteInit(voteTable,10);
    //create files
    if ((pLog=fopen(argv[4],"w"))<0)
        perror_exit("fopen");
    if ((pStats=fopen(argv[5],"w"))<0)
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
    for (int i =0 ; i<numOfThreads ; i++){
        pthread_create(&(threads[i]),NULL,thread_child,NULL);
    }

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
    exit(0);
}

//main thread function
void *thread_child(void *data){
    //block signal so that signal handler executes only from main thread
    __sigset_t set;
    sigemptyset(&set);
    sigaddset(&set,SIGINT);
    if(pthread_sigmask(SIG_BLOCK,&set,NULL)<0){
        perror_exit("sigmask");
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


//function called from thread
void child_server(int newsock) { //argument is socket for this specific client
    char buf[256]="",input[256]="";

    strcpy(buf,"SEND NAME PLEASE\n");
    if (write(newsock, buf , strlen(buf)) < 0) perror_exit("write"); //send first message

    int n;
    if ((n=read(newsock, input, 256))<0) perror_exit("read"); //read response message (name surname)
    input[n]='\0';

    char *name,*surname;//create strings
    char *rest=input;
    name=strtok_r(rest," \n",&rest);
    int i;
    //checking for illegal chars that might break the save mechanism
    for(i=0; ((name[i]>='a' && name[i]<='z') || (name[i]>='A' && name[i]<='Z')) && i<strlen(name) ; i++ );
    name[i]='\0';

    surname=strtok_r(rest," \n",&rest);
    for(i=0; ((surname[i]>='a' && surname[i]<='z') || (surname[i]>='A' && surname[i]<='Z')) && i<strlen(surname) ; i++ );
    surname[i]='\0';

    //save name to hash table but check if it exists first (with use of mutex)
    pthread_mutex_lock(&mtxHash);
    if (hashAddIfNew(name,surname,ht)!=0){ //if it already exists
        pthread_mutex_unlock(&mtxHash);
        strcpy(buf,"ALREADY VOTED\n");
        if (write(newsock, buf , strlen(buf)) < 0) //send message and close connection
        	perror_exit("write");
        printf("Closing connection.\n");
        close(newsock);	  /* Close socket */
        return;
    }
    //else succesfull
    pthread_mutex_unlock(&mtxHash);
    
    strcpy(buf,"SEND VOTE PLEASE\n"); 
    if (write(newsock, buf , strlen(buf)) < 0) perror_exit("write");//send message

    char input2[256]="";
    if ((n=read(newsock, input2, 256))<0) perror_exit("read"); //read vote
        
    input2[n]='\0';

    char *vote;
    rest=input2;
    vote=strtok_r(rest," \n",&rest);
    for(i=0; ((vote[i]>='a' && vote[i]<='z') || (vote[i]>='A' && vote[i]<='Z') || (vote[i]>'0' && vote[i]<'9') || vote[i]=='_') && i<strlen(vote) ; i++ );
    vote[i]='\0';

    //save vote
    pthread_mutex_lock(&mtxVotes);
    voteAddOrCount(vote,voteTable);
    pthread_mutex_unlock(&mtxVotes);

    strcpy(buf,"VOTE for Party ");
    strncat(buf,vote,strlen(vote));
    strncat(buf," RECORDED\n",11);
    if (write(newsock, buf , strlen(buf)) < 0) perror_exit("write"); //send final message

    //write to pol-log file
    pthread_mutex_lock(&mtxLog);
    fprintf(pLog,"%s %s %s\n",name,surname,vote);
    fflush(pLog);
    pthread_mutex_unlock(&mtxLog);

    printf("Closing connection.\n");
    close(newsock);	  /* Close socket */
}
