#ifndef PIPELINE_H
#define PIPELINE_H

#include "execution.h"

#define MAX_ARGS 64
#define MAX_PIPE_COMMANDS 16

typedef struct{
    char *args[MAX_ARGS];
    int argc;
    char* storage;
    Redirection redirection;  
}Command;

int parse_pipeline(const char *line, Command commands[], int last_status);

#endif