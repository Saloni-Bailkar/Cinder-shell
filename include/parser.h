#ifndef PARSER_H
#define PARSER_H

#include<stddef.h>
#include "execution.h"

int ensure_capacity(char **output, size_t *capacity, size_t required);

int extract_background(char *line);

int parse_command(char *line, char *args[], char **storage, int last_status, Redirection *redirection);

#endif