#ifndef EXECUTION_H
#define EXECUTION_H

typedef struct
{
    char *output_file;
}Redirection;

int execute_command(int argc, char *args[], Redirection *Redirection);

#endif