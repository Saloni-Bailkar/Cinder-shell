#define _POSIX_C_SOURCE 200809L

#include "parser.h"
#include "execution.h"
#include "builtins.h"
#include "signals.h"
#include "pipeline.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>

#define HISTORY_LIMIT 100

int main(void)
{
    if(setup_signal_handling() == -1)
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
        reap_background_children();
        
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

            if(errno == EINTR)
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

            int background = extract_background(line);

            if(background == -1)
            {
                last_status = 2;
                continue;
            }

             //checking whether the command contains a pipeline
            if(contains_pipe(line))
            {
                Command commands[MAX_PIPE_COMMANDS];

                int command_count = parse_pipeline(line, commands, last_status);

                if(command_count == -1)
                {
                    last_status = 2;
                    continue;
                }

                if(command_count == -2)
                {
                    last_status = 1;
                    continue;
                }

                last_status = execute_pipeline(
                    commands, 
                    command_count,
                    history,
                    history_count,
                    &old_directory,
                    background
                );

                //free the allocated memory for each parsed command
                for(int i = 0; i < command_count; i++)
                {
                    free(commands[i].storage);
                }

                continue;
            }

            char *args[64];
            char *storage = NULL;
            Redirection redirection = {NULL, NULL, 0, NULL, 0};

            int argc = parse_command(line, args, &storage, last_status, &redirection);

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

            int saved_stdin = -1;
            int saved_stdout = -1;
            int saved_stderr = -1;

            int input_fd = -1;
            int output_fd = -1;
            int error_fd = -1;

            if(redirection.input_file != NULL)
            {
                saved_stdin = dup(STDIN_FILENO);

                if(saved_stdin == -1)
                {
                    perror("cinder: dup");
                    free(storage);
                    last_status = 1;
                    continue;
                }
            
                input_fd = open(redirection.input_file, O_RDONLY);
            
                if(input_fd == -1)
                {
                    perror("cinder: open");
                    close(saved_stdin);
                    free(storage);
                    last_status = 1;
                    continue;
                }
            
                if(dup2(input_fd, STDIN_FILENO) == -1)
                {
                    perror("cinder: dup2");
                    close(input_fd);
                    close(saved_stdin);
                    free(storage);
                    last_status = 1;
                    continue;
                }
            
                close(input_fd);
            }

            if(redirection.output_file != NULL)
            {
                fflush(stdout);
                saved_stdout = dup(STDOUT_FILENO);

                if(saved_stdout == -1)
                {
                    perror("cinder: dup");

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }

                int flags = O_WRONLY | O_CREAT;

                if(redirection.append)
                {
                    flags |= O_APPEND;
                }
                else
                {
                    flags |= O_TRUNC;
                }

                output_fd = open(redirection.output_file, flags, 0644);

                if(output_fd == -1)
                {
                    perror("cinder: open");
                    close(saved_stdout);

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }

                if(dup2(output_fd, STDOUT_FILENO) == -1)
                {
                    perror("cinder: dup2");
                    close(output_fd);
                    close(saved_stdout);

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }

                close(output_fd);
            }

            if(redirection.error_file != NULL)
            {
                fflush(stderr);
                saved_stderr = dup(STDERR_FILENO);

                if(saved_stderr == -1)
                {
                    perror("cinder: dup");

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }

                    if(saved_stdout != -1)
                    {
                        dup2(saved_stdout, STDOUT_FILENO);
                        close(saved_stdout);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }

                int flags = O_WRONLY | O_CREAT;

                if(redirection.error_append)
                {
                    flags |= O_APPEND;
                }
                else
                {
                    flags |= O_TRUNC;
                }

                error_fd = open(redirection.error_file, flags, 0644);

                if(error_fd == -1)
                {
                    perror("cinder: open");
                    close(saved_stderr);

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }
                    
                    if(saved_stdout != -1)
                    {
                        dup2(saved_stdout, STDOUT_FILENO);
                        close(saved_stdout);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }
                
                if(dup2(error_fd, STDERR_FILENO) == -1)
                {
                    perror("cinder: dup2");
                    close(error_fd);
                    close(saved_stderr);

                    if(saved_stdin != -1)
                    {
                        dup2(saved_stdin, STDIN_FILENO);
                        close(saved_stdin);
                    }

                    if(saved_stdout != -1)
                    {
                        dup2(saved_stdout, STDOUT_FILENO);
                        close(saved_stdout);
                    }

                    free(storage);
                    last_status = 1;
                    continue;
                }
            
                close(error_fd);
            }
            
            pid_t background_pid = -1;
            

            if(background)
            {
                pid_t pid = fork();

                if(pid == 0)
                {
                    signal(SIGINT, SIG_DFL);

                    int bg_command_status = 0;

                    int handled = handle_builtin(
                        argc, 
                        args, 
                        history, 
                        history_count, 
                        &old_directory, 
                        &bg_command_status
                    );

                    if(handled)
                    {
                        fflush(NULL);
                        _exit(bg_command_status);
                    }

                    //if not built in , execute external command
                    execvp(args[0], args);

                    int error = errno;
                    perror("cinder");

                    if(error == ENOENT)
                        _exit(127);

                    _exit(126);

                }
                else if(pid > 0)
                {
                    background_pid = pid;

                    last_status = 0;
                }
                else
                {
                    perror("cinder: fork");
                    last_status = 1;
                }
            }
            else
            {
                // foreground execution
                int handled = handle_builtin(
                    argc, 
                    args, 
                    history, 
                    history_count, 
                    &old_directory, 
                    &command_status
                );

                if(handled)
                {           
                    // 1 : builtin  0: external
                    last_status = command_status;
                }
                else
                {        
                        last_status = execute_command(argc, args, &redirection, background);
                }

            }

            if(saved_stdin != -1)
            {
                if(dup2(saved_stdin, STDIN_FILENO) == -1)
                {
                    perror("cinder: restore stdin");
                    last_status = 1;
                }

                close(saved_stdin);
            }

            if(saved_stdout != -1)
            {
                fflush(stdout);

                if(dup2(saved_stdout, STDOUT_FILENO) == -1)
                {
                    perror("cinder: restore stdout");
                    last_status = 1;
                }

                close(saved_stdout);
            }

            if(saved_stderr != -1)
            {
                fflush(stderr);

                if(dup2(saved_stderr, STDERR_FILENO) == -1)
                {
                    perror("cinder: restore stderr");
                    last_status = 1;
                }

                close(saved_stderr);
            }

            if(background_pid > 0)
            {
                printf("[cinder] Started background process %d\n", (int)background_pid);
                fflush(stdout);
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
