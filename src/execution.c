#include "execution.h"

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include<fcntl.h>

int execute_command(int argc, char *args[], Redirection *redirection, int background)
{
    //int i = 0;

    // char *token = strtok(line, " \t");
    // while(token != NULL && i < 63)
    // {
    //     args[i++] = token;
    //     token = strtok(NULL, " \t");
    // }

    // args[i] = NULL;

    (void)redirection;

    if(argc == 0 || args[0] == NULL)
    {
        return 0;
    }

    pid_t pid = fork();

    if(pid == 0)
    {
        signal(SIGINT, SIG_DFL);

        //open the output file, youll get a fd
        //redirect stdout to the file pointed by fd
        //using dup2
        //close extra file descriptor

        // if(redirection->output_file != NULL)
        // {
        //     int fd = open(redirection->output_file, 
        //         O_WRONLY | O_CREAT | O_TRUNC,
        //          0644);

        //     if(fd == -1)
        //     {
        //         perror("cinder: open");
        //         _exit(1);
        //     }

        //     if(dup2(fd, STDOUT_FILENO) == -1)
        //     {
        //         perror("cinder: dup2");
        //         close(fd);
        //         _exit(1);
        //     }

        //     close(fd);

        // }
       

        execvp(args[0], args);

        int error = errno;

        perror("cinder");

        if(error == ENOENT)
        {
            _exit(127);
        }

        _exit(126);
    }
    else if(pid > 0)
    {
        if(background)
        {
            printf("[cinder] Started background process %d\n", pid);
            fflush(stdout);
            return 0;
        }

        //foreground command: wait for completion
        int status;

        while(waitpid(pid, &status, 0) == -1)
        {
            if(errno == EINTR)
            {
                continue;
            }

            perror("cinder: waitpid");
            return 1;
        }

        if(WIFEXITED(status))
        {
            return WEXITSTATUS(status);
        }

        if(WIFSIGNALED(status))
        {
            return 128 + WTERMSIG(status);
        }

        return 1;
    }
    else
    {
        perror("cinder: fork");
        return 1;
    }
}

