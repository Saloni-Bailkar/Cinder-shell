#ifndef EXECUTION_H
#define EXECUTION_H

typedef struct
{
    char *input_file;

    char *output_file;
    int append;

    char *error_file;
    int error_append;
}Redirection;


int execute_command(
    int argc, 
    char *args[], 
    Redirection *Redirection,
    int background
);

#endif