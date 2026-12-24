#include "pipeline.h"
#include "parser.h"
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

int execute_pipeline(Command commands[], int command_count)
{
    if(command_count < 2)
    {
        return 1;
    }

    int pipe_fd[2];

    if(pipe(pipe_fd) == -1)
    {
        perror("cinder: pipe");
        return 1;
    }

    pid_t first_pid = fork();

    if(first_pid == -1)
    {
        perror("cinder: fork");
        close(pipe_fd[0]);
        close(pipe_fd[1]);
        return 1;
    }

    if(first_pid == 0)
    {
        close(pipe_fd[0]);

        if(dup2(pipe_fd[1], STDOUT_FILENO) == -1)
        {
            perror("cinder: dup2");
            _exit(1);
        }
        close(pipe_fd[1]);

        execvp(commands[0].args[0], commands[0].args);

        perror("cinder");
        _exit(127);
    }

    pid_t second_pid = fork();

    if(second_pid == -1)
    {
        perror("cinder: fork");

        close(pipe_fd[0]);
        close(pipe_fd[1]);

        while(waitpid(first_pid, NULL, 0) == -1 && errno == EINTR);

        return 1;
    }

    if(second_pid == 0)
    {
        close(pipe_fd[1]);

        if(dup2(pipe_fd[0], STDIN_FILENO) == -1)
        {
            perror("cinder: dup2");
            _exit(1);
        }

        close(pipe_fd[0]);

        execvp(commands[1].args[0], commands[1].args);

        perror("cinder");
        _exit(127);
    }

    close(pipe_fd[0]);
    close(pipe_fd[1]);

    int first_status;
    int second_status;

    while(waitpid(first_pid, &first_status, 0) == -1)
    {
        if(errno == EINTR)
            continue;

        perror("cinder: waitpid");
        return 1;
    }

    while(waitpid(second_pid, &second_status, 0) == -1)
    {
        if(errno == EINTR)
            continue;

        perror("cinder: waitpid");
        return 1;
    }

    if(WIFEXITED(second_status))
        return WEXITSTATUS(second_status);

    if(WIFSIGNALED(second_status))
        return 128 + WTERMSIG(second_status);

    return 1;
}
