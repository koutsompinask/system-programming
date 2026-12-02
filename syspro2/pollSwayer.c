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
#include <errno.h>

void perror_exit(char *message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

void *thread_client(void *data);

int isNumeric(char *x){
    if (x[0]=='\0') return 0;//empty string is not a number
    for (int i=0;x[i]!='\0';i++) 
        if (!(x[i]>='0' && x[i]<='9')) return 0;//false
    //else 
    return 1; 
}

struct sockaddr_in server;
struct sockaddr *serverptr = (struct sockaddr*)&server;

int main(int argc, char *argv[]) {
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
    if (strlen(argv[2])>9){
        printf("port is too large, %s given\n",argv[2]);
        exit(-1);
    }
    port = atoi(argv[2]); /*Convert port number to integer*/
    if (port<1 || port>65535){
        printf("port must be between 1 and 65535, %s given\n",argv[2]);
        exit(-1);
    }
    signal(SIGPIPE,SIG_IGN);//a server that closes early must not kill the client
    memset(&server,0,sizeof(server));
    server.sin_family = AF_INET;       /* Internet domain */
    if (rem->h_length>(int)sizeof(server.sin_addr)){
        printf("unsupported address length\n");
        exit(1);
    }
    memcpy(&server.sin_addr, rem->h_addr, rem->h_length);
    server.sin_port = htons(port);         /* Server port */

    FILE *fd;
    if((fd=fopen(argv[3],"r"))==NULL) perror_exit("fopen"); //open input file

    int i=0;
    pthread_t *threads=NULL;
    char **lines=NULL;
    while (fgets(buf,256,fd)!=NULL){ //read line by line
        if (strlen(buf)<5) break;//buffer has to be "name surname vote" so at least (name)+1+(surname)+1+(party)=5 chars
        
        pthread_t *newThreads=realloc(threads,sizeof(pthread_t)*(i+1));
        if (newThreads==NULL){
            perror("realloc");
            break;
        }
        threads=newThreads;
        char **newLines=realloc(lines,sizeof(char*)*(i+1));
        if (newLines==NULL){
            perror("realloc");
            break;
        }
        lines=newLines;
        lines[i]=malloc(strlen(buf)+1);
        if (lines[i]==NULL){
            perror("malloc");
            break;
        }
        strcpy(lines[i],buf);
        if (pthread_create(&(threads[i]),NULL,thread_client,(void*)lines[i])!=0){//create thread and give line as argument
            fprintf(stderr,"could not create thread for line %d\n",i);
            free(lines[i]);
            break;
        }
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
    return 0;
}

void *thread_client(void *data){
    char *buf=(char*) data;
    int sock,n;
    /* Create socket */
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
        perror_exit("socket");
    if (connect(sock, serverptr, sizeof(server)) < 0){
        perror("connect");
        close(sock);
        return (void *) -1;
    }

    char message[256]="";
    char incoming[256]="";

    if ((n=read(sock, incoming, sizeof(incoming)-1))<0){//read first message
        perror("read");
        close(sock);
        return (void *) 0;
    }
    incoming[n]='\0';

    if (strcmp(incoming,"SEND NAME PLEASE\n")!=0){//if this wasnt the message exit
        close(sock);
        return (void *) -1;
    }

    char *rest=buf;
    char *token;
    char *nameTok=strtok_r(rest," \n",&rest);//get name
    char *surnameTok=(nameTok!=NULL)? strtok_r(rest," \n",&rest) : NULL;
    if (nameTok==NULL || surnameTok==NULL){
        close(sock);
        return (void *) -1;
    }
    snprintf(message,sizeof(message),"%s %s",nameTok,surnameTok);//name and surname

    if (write(sock, message , strlen(message)) < 0){//send
        perror("write");
        close(sock);
        return (void *) -1;
    }

    if ((n=read(sock, incoming, sizeof(incoming)-1))<0){
        perror("read");
        close(sock);
        return (void *) -1;
    }
    incoming[n]='\0';

    if (strcmp(incoming,"SEND VOTE PLEASE\n")!=0){//if message was not "SEND VOTE PLEASE" (e.g. Already voted)
        close(sock);
        return (void *) -1;
    }
    
    token=strtok_r(rest," \n",&rest);//get vote
    if (token==NULL){
        close(sock);
        return (void *) -1;
    }
    snprintf(message,sizeof(message),"%s",token);

    if (write(sock, message , strlen(message)) < 0){//send
        perror("write");
        close(sock);
        return (void *) -1;
    }

    if ((n=read(sock, incoming, sizeof(incoming)-1))<0){
        perror("read");
        close(sock);
        return (void *) -1;
    }
    incoming[n]='\0';
    printf("%s",incoming);
    fflush(stdout);
    close(sock);
    return (void *) 0;
}