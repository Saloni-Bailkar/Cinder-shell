#ifndef REDIRECTION_H
#define REDIRECTION_H

#include "execution.h"

typedef struct
{
    int saved_stdin;
    int saved_stdout;
    int saved_stderr;
} RedirectionState;

int apply_redirection(Redirection *redirection, RedirectionState *state);
int restore_redirection(RedirectionState *state);

#endif