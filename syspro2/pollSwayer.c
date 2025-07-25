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
#include <netdb.h>	
#include <fcntl.h>

void perror_exit(char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

void *thread_client(void *data);

int isNumeric(char *x){
    for (int i=0;i<strlen(x);i++) 
        if (!(x[i]>='0' && x[i]<='9')) return 0;//false
    //else 
    return 1; 
}

struct sockaddr_in server;
struct sockaddr *serverptr = (struct sockaddr*)&server;

void main(int argc, char *argv[]) {
    int             port;
    char            buf[256];
    
    struct hostent *rem;

    if (argc != 4) {
    	printf("Please give correct arguments\n");
        printf("Usage: ./pollSwayer [serverName] [portNumber] [inputFile]\n");
       	exit(1);}
	/* Find server address */
    if ((rem = gethostbyname(argv[1])) == NULL) {	
	   herror("gethostbyname"); exit(1);
    }
    if (!isNumeric(argv[2])){
        printf("port must be numeric, %s given\n",argv[2]);
        exit(-1);
    }
    port = atoi(argv[2]); /*Convert port number to integer*/
    server.sin_family = AF_INET;       /* Internet domain */
    memcpy(&server.sin_addr, rem->h_addr, rem->h_length);
    server.sin_port = htons(port);         /* Server port */

    FILE *fd;
    if((fd=fopen(argv[3],"r"))==NULL) perror_exit("fopen"); //open input file

    int i=0;
    pthread_t *threads;
    char **lines;
    while (fgets(buf,256,fd)!=NULL){ //read line by line
        if (strlen(buf)<5) break;//buffer has to be "name surname vote" so at least (name)+1+(surname)+1+(party)=5 chars
        
        if (i==0) { //memory allocation for storing thread and line
            threads=malloc(sizeof(pthread_t));
            lines=(char **)malloc(sizeof(char*));
            // perror("error");
        }
        else { 
            threads=realloc(threads,sizeof(pthread_t)*(i+1));
            lines=realloc(lines,sizeof(char*)*(i+1));
        }
        lines[i]=malloc(strlen(buf)+1);
        strcpy(lines[i],buf);
        pthread_create(&(threads[i]),NULL,thread_client,(void*)lines[i]);//create thread and give line as argument
        i++;
    }

    //join threads
    for (int j=0;j<i;j++){
        pthread_join(threads[j],NULL);
        free(lines[j]);
    }
    free(lines);
    free(threads);
    fclose(fd);
}

void *thread_client(void *data){
    char *buf=(char*) data;
    int sock,n;
    /* Create socket */
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
        perror_exit("socket");
    if (connect(sock, serverptr, sizeof(server)) < 0)
	    perror_exit("connect");

    char message[256]="";
    char incoming[256]="";

    if ((n=read(sock, incoming, 256))<0){//read first message
        perror("read");
        return (void *) 0;
    }
    incoming[n]='\0';

    if (strcmp(incoming,"SEND NAME PLEASE\n")!=0){//if this wasnt the message exit
        close(sock);
        return (void *) -1;
    }

    char *rest=buf;
    char *token;
    token=strtok_r(rest," \n",&rest);
    strcpy(message,token);//get name

    strncat(message," ",2);
    token=strtok_r(rest," \n",&rest);
    strncat(message,token,strlen(token));//concat with surname

    if (write(sock, message , strlen(message)) < 0)//send
    	perror_exit("write");

    if ((n=read(sock, incoming, 256))<0){
        perror("read");
        return (void *) -1;
    }
    incoming[n]='\0';

    if (strcmp(incoming,"SEND VOTE PLEASE\n")!=0){//if message was not "SEND VOTE PLEASE" (e.g. Already voted)
        close(sock);
        return (void *) -1;
    }
    
    token=strtok_r(rest," \n",&rest);
    strcpy(message,token);//get vote

    if (write(sock, message , strlen(message)) < 0)//send
    	perror_exit("write");

    if ((n=read(sock, incoming, 256))<0){
        perror("read");
        return (void *) -1;
    }
    incoming[n]='\0';
    printf("%s",incoming);
    fflush(stdout);
    close(sock);
    return (void *) 0;
}