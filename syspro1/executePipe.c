#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include "defs.h"
#include "executeSimple.h"

int executePipe(char *command1,char *command2){
    int fd[2];
    int status1,status2;
    //create pipe
    pipe(fd);
    int pid1=fork();
    int pid2;
    switch (pid1){
    case -1:
        perror("error in fork");
        return -1;
    case 0:
        //child1 executes first command
        //with output stream fd[1]
        // static struct sigaction act;
        // act.sa_handler=SIG_DFL;
        // sigfillset(&(act.sa_mask));
        // sigaction(SIGINT, &act ,NULL);
        close(fd[0]);
        dup2(fd[1],STDOUT_FILENO);
        executeSimple(command1);
        close(fd[1]);
        exit(0);
    default://father calls 2nd fork
        pid2=fork();
        switch (pid2){
            case -1:
                perror("error in fork");
                exit(-1);
            case 0: ;//child 2 executes
                static struct sigaction act;
                act.sa_handler=SIG_DFL;
                sigfillset(&(act.sa_mask));
                sigaction(SIGINT, &act ,NULL);
                close(fd[1]);
                dup2(fd[0],STDIN_FILENO);
                //check if there is another pipe
                char *temp=malloc(strlen(command2)+1);
                strcpy(temp,command2);
                char *rest=temp;
                char *cmd;
                cmd=strtok_r(rest,"|",&rest);
                if(strcmp(rest,"")!=0){//another pipe
                    executePipe(cmd,rest);
                    free(temp);
                }
                else {
                    free(temp);
                    executeSimple(command2);
                }
                close(fd[0]);
                exit(0);
            default:
                close(fd[0]);close(fd[1]);
                int retPid1,retPid2;
                retPid1 = wait(&status1);
                if (retPid1<0) perror("error in wait\n");
                while(retPid1!=pid1 && retPid1!=pid2) {
                //collected wrong child (procces that was waiting in the background)
                    retPid1=wait(&status1);                
                }
                retPid2 = wait(&status2);
                if (retPid2<0) perror("error in wait\n");
                while(retPid2!=pid1 && retPid2!=pid2) {
                //collected wrong child (procces that was waiting in the background)
                    retPid2=wait(&status1);                
                }
                break;
            }
        break;
    }
    return 0;
}