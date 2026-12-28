#include "redirection.h"

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int apply_redirection(Redirection *redirection, RedirectionState *state)
{
    state->saved_stdin = -1;
    state->saved_stdout = -1;
    state->saved_stderr = -1;

    if(redirection->input_file != NULL)
    {
        state->saved_stdin = dup(STDIN_FILENO);

        if(state->saved_stdin == -1)
        {
            perror("cinder: dup");
            return -1;
        }

        int input_fd = open(redirection->input_file, O_RDONLY);

        if(input_fd == -1)
        {
            perror("cinder: open");
            close(state->saved_stdin);
            state->saved_stdin = -1;
            return -1;
        }

        if(dup2(input_fd, STDIN_FILENO) == -1)
        {
            perror("cinder: dup2");
            close(input_fd);
            close(state->saved_stdin);
            state->saved_stdin = -1;
            return -1;
        }

        close(input_fd);
    }

    if(redirection->output_file != NULL)
    {
        fflush(stdout);

        state->saved_stdout = dup(STDOUT_FILENO);

        if(state->saved_stdout == -1)
        {
            perror("cinder: dup");
            restore_redirection(state);
            return -1;
        }

        int flags = O_WRONLY | O_CREAT;

        if(redirection->append)
            flags |= O_APPEND;
        else
            flags |= O_TRUNC;

        int output_fd = open(redirection->output_file, flags, 0644);

        if(output_fd == -1)
        {
            perror("cinder: open");
            restore_redirection(state);
            return -1;
        }

        if(dup2(output_fd, STDOUT_FILENO) == -1)
        {
            perror("cinder: dup2");
            restore_redirection(state);
            close(output_fd);
            return -1;
        }

        close(output_fd);
    }

    if(redirection->error_file != NULL)
    {
        fflush(stderr);

        state->saved_stderr = dup(STDERR_FILENO);

        if(state->saved_stderr == -1)
        {
            perror("cinder: dup");
            restore_redirection(state);
            return -1;
        }

        int flags = O_WRONLY | O_CREAT;

        if(redirection->error_append)
            flags |= O_APPEND;
        else
            flags |= O_TRUNC;

        int error_fd = open(redirection->error_file, flags, 0644);

        if(error_fd == -1)
        {
            perror("cinder: open");
            restore_redirection(state);
            return -1;
        }

        if(dup2(error_fd, STDERR_FILENO) == -1)
        {
            perror("cinder: dup2");
            restore_redirection(state);
            close(error_fd);
            return -1;
        }

        close(error_fd);
    }

    return 0;
}



int restore_redirection(RedirectionState *state)
{
    int result = 0;

    if(state->saved_stdin != -1)
    {
        if(dup2(state->saved_stdin, STDIN_FILENO) == -1)
        {
            perror("cinder: restore stdin");
            result = -1;
        }
        else
        {
            close(state->saved_stdin);
            state->saved_stdin = -1;
        }
    }

    if(state->saved_stdout != -1)
    {
        fflush(stdout);

        if(dup2(state->saved_stdout, STDOUT_FILENO) == -1)
        {
            perror("cinder: restore stdout");
            result = -1;
        }
        else
        {
            close(state->saved_stdout);
            state->saved_stdout = -1;
        }
    }

    if(state->saved_stderr != -1)
    {
        fflush(stderr);

        if(dup2(state->saved_stderr, STDERR_FILENO) == -1)
        {
            perror("cinder: restore stderr");
            result = -1;
        }
        else
        {
            close(state->saved_stderr);
            state->saved_stderr = -1;
        }
    }

    return result;
}

