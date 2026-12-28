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

    return 0;
}
