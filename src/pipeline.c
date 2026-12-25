#define _POSIX_C_SOURCE 200809L

#include "pipeline.h"
#include "parser.h"
#include "builtins.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>

int contains_pipe(const char *line)
{
    int in_single_quotes = 0;
    int in_double_quotes = 0;
    int escaped = 0;

    for(int i = 0; line[i] != '\0'; i++)
    {
        if(escaped)
        {
            escaped = 0;
            continue;
        }

        if(line[i] == '\\' && !in_single_quotes)
        {
            escaped = 1;
            continue;
        }

        if(line[i] == '\'' && !in_double_quotes)
        {
            in_single_quotes = !in_single_quotes;
            continue;
        }

        if(line[i] == '"' && !in_single_quotes)
        {
            in_double_quotes = !in_double_quotes;
            continue;
        }

        if(line[i] == '|' && !in_single_quotes && !in_double_quotes)
        {
            return 1;
        }
    }

    return 0;
}

int parse_pipeline(const char *line, Command commands[], int last_status)
{
    int command_count = 0;
    int start = 0;

    int in_single_quotes = 0;
    int in_double_quotes = 0;
    int escaped = 0;

    for(int i = 0; ; i++)
    {
        char ch = line[i];

        if(ch == '\0' || (ch == '|' && !in_single_quotes && !in_double_quotes && !escaped))
        {
            if(command_count >= MAX_PIPE_COMMANDS)
                goto syntax_error;

            int length = i - start;

            char *command_line = malloc(length + 1);

            if(command_line == NULL)
                goto memory_error;

            memcpy(command_line, line + start, length);
            command_line[length] = '\0';

            commands[command_count].storage = NULL;

            int argc = parse_command(
                command_line,
                commands[command_count].args,
                &commands[command_count].storage,
                last_status,
                &commands[command_count].redirection
            );

            free(command_line);

            if(argc <= 0)
            {
                if(commands[command_count].storage != NULL)
                {
                    free(commands[command_count].storage);
                    commands[command_count].storage = NULL;
                }

                if(argc == -2)
                    goto memory_error;

                goto syntax_error;
            }

            commands[command_count].argc = argc;
            command_count++;

            if(ch == '\0')
                break;

            start = i + 1;

            in_single_quotes = 0;
            in_double_quotes = 0;
            escaped = 0;

            continue;
        }

        if(escaped)
        {
            escaped = 0;
            continue;
        }

        if(ch == '\\' && !in_single_quotes)
        {
            escaped = 1;
            continue;
        }
        if(ch == '\'' && !in_double_quotes)
        {
            in_single_quotes = !in_single_quotes;
            continue;
        }
        if(ch == '"' && !in_single_quotes)
        {
            in_double_quotes = !in_double_quotes;
            continue;
        }
    }

    return command_count;

syntax_error:
    for(int i = 0; i < command_count; i++)
        free(commands[i].storage);

    return -1;

memory_error:
    for(int i = 0; i < command_count; i++)
        free(commands[i].storage);

    return -2;

}

int execute_pipeline(
    Command commands[], 
    int command_count,
    char *history[],
    int history_count,
    char **old_directory
)
{
    if(command_count < 2 || command_count > MAX_PIPE_COMMANDS)
    {
        return 1;
    }

    // N-1 pipes for N commands
    int pipes[MAX_PIPE_COMMANDS-1][2];

    pid_t pids[MAX_PIPE_COMMANDS];
    int statuses[MAX_PIPE_COMMANDS];

    //creating all required pipes
    for(int i = 0; i < command_count - 1; i++)
    {
        if(pipe(pipes[i]) == -1)
        {
            perror("cinder: pipe");

            for(int j = 0; j < i; ++j)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            return 1;
        }
    }

    // one child process for each command
    for(int i = 0; i < command_count; i++)
    {
        pid_t pid = fork();

        if(pid == -1)
        {
            perror("cinder: fork");

            //close all pipe descriptors
            for(int j = 0; j < command_count - 1; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            // terminate all the created children
            for(int j = 0; j < i; j++)
            {
                kill(pids[j], SIGTERM);
            }

            //waiting for those children
            for(int j = 0; j < i; j++)
            {
                while(waitpid(pids[j], NULL, 0) == -1)
                {
                    if(errno == EINTR)
                    {
                        continue;
                    }

                    break;
                }
            }

            return 1;
        }

        if(pid == 0)
        {
            signal(SIGINT, SIG_DFL);

            //connecting input from the previous pipe
            if(i > 0)
            {
                if(dup2(pipes[i - 1][0], STDIN_FILENO) == -1)
                {
                    perror("cinder: dup2");
                    _exit(1);
                }
            }

            //connect output to the next pipe
            if(i < command_count - 1)
            {
                if(dup2(pipes[i][1], STDOUT_FILENO) == -1)
                {
                    perror("cinder: dup2");
                    _exit(1);
                }
            }

            //close all original descriptors
            for(int j = 0; j < command_count - 1; j++)
            {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            int command_status = 0;
            
            int handled = handle_builtin(
                commands[i].argc,
                commands[i].args,
                history,
                history_count,
                old_directory,
                &command_status
            );

            if(handled)
            {
                fflush(NULL);

                _exit(command_status);
            }

            execvp(commands[i].args[0], commands[i].args);

            perror("cinder");

            if(errno == EINTR)
                _exit(127);

            _exit(126);
        }

        // parent stors the child's PID
        pids[i] = pid;
    }

    //parent no longer need any pipe descriptors
    for(int i = 0; i < command_count - 1; i++)
    {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    //wait for every child process
    int wait_error = 0;

    for(int i = 0; i < command_count; i++)
    {
        while(waitpid(pids[i], &statuses[i], 0) == -1)
        {
            if(errno == EINTR)
            {
                continue;
            }

            perror("cinder: waitpid");
            wait_error = 1;
            break;
        }
    }

    if(wait_error)
        return 1;

    // pipeline status comes from the last command
    int last_status = statuses[command_count - 1];

    if(WIFEXITED(last_status))
        return WEXITSTATUS(last_status);

    if(WIFSIGNALED(last_status))
        return 128 + WTERMSIG(last_status);

    return 1;

}
