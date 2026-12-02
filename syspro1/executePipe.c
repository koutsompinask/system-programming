#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <signal.h>
#include "defs.h"
#include "executeSimple.h"

static void waitFor(pid_t pid,int *status){
    //wait for a specific child, retrying if interrupted by a signal
    while (waitpid(pid,status,0)<0){
        if (errno!=EINTR){
            perror("error in wait");
            break;
        }
    }
}

int executePipe(char *command1,char *command2){
    int fd[2];
    int status1,status2;
    //create pipe
    if (pipe(fd)<0){
        perror("error in pipe");
        return -1;
    }
    int pid1=fork();
    int pid2;
    switch (pid1){
    case -1:
        perror("error in fork");
        close(fd[0]);
        close(fd[1]);
        return -1;
    case 0:
        //child1 executes first command
        //with output stream fd[1]
        close(fd[0]);
        if (dup2(fd[1],STDOUT_FILENO)<0){
            perror("error in dup2");
            exit(1);
        }
        close(fd[1]);
        executeSimple(command1);
        exit(0);
    default://father calls 2nd fork
        pid2=fork();
        switch (pid2){
            case -1:
                perror("error in fork");
                close(fd[0]);
                close(fd[1]);
                waitFor(pid1,&status1);
                return -1;
            case 0: ;//child 2 executes
                static struct sigaction act;
                act.sa_handler=SIG_DFL;
                sigfillset(&(act.sa_mask));
                sigaction(SIGINT, &act ,NULL);
                close(fd[1]);
                if (dup2(fd[0],STDIN_FILENO)<0){
                    perror("error in dup2");
                    exit(1);
                }
                close(fd[0]);
                //check if there is another pipe
                char *temp=malloc(strlen(command2)+1);
                if (temp==NULL){
                    perror("error in malloc");
                    exit(1);
                }
                strcpy(temp,command2);
                char *rest=temp;
                char *cmd;
                cmd=strtok_r(rest,"|",&rest);
                if(cmd!=NULL && strcmp(rest,"")!=0){//another pipe
                    executePipe(cmd,rest);
                }
                else {
                    executeSimple(command2);
                }
                free(temp);
                exit(0);
            default:
                close(fd[0]);close(fd[1]);
                waitFor(pid1,&status1);
                waitFor(pid2,&status2);
                break;
            }
        break;
    }
    return 0;
}
