#define _POSIX_C_SOURCE 200809L

#include "parser.h"
#include "execution.h"
#include "builtins.h"
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>
#include<signal.h>
#include<ctype.h>
#include<errno.h>
#include<stdint.h>

#define HISTORY_LIMIT 100

volatile sig_atomic_t sigint_received = 0;

/*signal handler for sigint*/
void handle_sigint(int signal)
{
    (void)signal;

    sigint_received = 1;
    write(STDOUT_FILENO, "\n", 1);
}


int main(void)
{
    // signal(SIGINT, SIG_IGN);
    struct sigaction sa;

    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1)
    {
        perror("cinder: sigaction");
        return 1;
    }

    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;

    int exit_status = 0;
    int last_status = 0;
    int command_status = 0;

    char *history[HISTORY_LIMIT] = {NULL};
    int history_count = 0;
    char *old_directory = NULL;
    char *initial_old_directory = getenv("OLDPWD");

    if(initial_old_directory != NULL)
    {
        old_directory = strdup(initial_old_directory);

        if(old_directory == NULL)
        {
            perror("cinder: OLDPWD");
        }
    }
    

    while(1)
    {
        printf("cinder> ");
        fflush(stdout);

        sigint_received = 0;

        length = getline(&line, &capacity, stdin);
        if(length == -1)
        {
            if(sigint_received)
            {
                clearerr(stdin);
                continue;
            }

            if(feof(stdin))
            {
                printf("\n");
                break;
            }

            perror("cinder: getline");
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if(strncmp(line, "exit", 4) == 0 && (line[4] == '\0'
            || line[4] == ' ' || line[4] == '\t'))
            {
            
                char *arg = line + 4;

                while(*arg == ' ' || *arg == '\t')
                {
                    arg++;
                }

                if(*arg != '\0')
                {
                    exit_status = atoi(arg);
                }

            break;
        }

        if(line[0] != '\0')
        {
            char *command = strdup(line);

            if(command == NULL)
            {
                perror("cinder: history");
            }
            else
            {
                if(history_count == HISTORY_LIMIT)
                {
                    free(history[0]);

                    memmove(history, history + 1, (HISTORY_LIMIT - 1) * sizeof(char*));

                    history_count--;
                }

                history[history_count++] = command;
            }

            char *args[64];
            char *storage = NULL;

            int argc = parse_command(line, args, &storage, last_status);

            if(argc == -1)
            {
                last_status = 2;
                continue;
            }

            if(argc == -2)
            {
                last_status = 1;
                continue;
            }

            if(argc == 0)
            {
                free(storage);
                continue;
            }

            int handled = handle_builtin(argc, args, history, history_count, &old_directory, &command_status);

            if(handled)
            {           
                // 1 : builtin  0: external
                last_status = command_status;
            }
            else
            {        
                    last_status = execute_command(argc, args);
            }

            free(storage);
        }
    }

    for(int i = 0; i < history_count; i++)
    {
        free(history[i]);
    }

    free(old_directory);
    free(line);
    return exit_status;
}
