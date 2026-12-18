#ifndef BUILTIN_H
#define BUILTIN_H

int handle_builtin(int argc, 
    char* args[], 
    char *history[], 
    int history_count, 
    char **old_directory, 
    int *command_status);

#endif