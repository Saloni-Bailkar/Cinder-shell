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

int contains_pipe(const char *line);

int parse_pipeline(const char *line, Command commands[], int last_status);


int execute_pipeline(
    Command commands[], 
    int command_count,
    char *history[],
    int history_count,
    char **old_directory,
    int background
);

#endif
