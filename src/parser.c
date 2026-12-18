#include "parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>


int ensure_capacity(char **output, size_t *capacity, size_t required)
{
    if(required <= *capacity)
        return 0;

    size_t new_capacity = (*capacity == 0) ? 1 : *capacity;

    while (new_capacity < required)
    {
        if(new_capacity > SIZE_MAX / 2)
        {
            new_capacity = required;
            break;
        }

        new_capacity *= 2;
    }

    char *temp = realloc(*output, new_capacity);

    if(temp == NULL)
    {
        return -1;
    }

    *output = temp;
    *capacity = new_capacity;

    return (0);
}


int parse_command(char *line, char *args[], char **storage, int last_status)
{
    int argc = 0;
    size_t arg_offsets[64];
    *storage = NULL;
    char *p = line;
    //char *write = line;

    size_t capacity = strlen(line) + 1;
    char *output = malloc(capacity);

    if(output == NULL)
    {
        perror("cinder: malloc");
        return -2;
    }

    //char *write = output;

    size_t write_pos = 0;

    while(*p != '\0' && argc < 63)
    {
        while(*p == ' ' || *p == '\t')
            p++;

        if(*p == '\0')
            break;

        //args[argc] = write;   rebuilding later
        arg_offsets[argc] = write_pos;

        char quote = '\0';

        while(*p != '\0')
        {
            if(quote != '\0')
            {
                if(quote == '"' && *p == '\\' && 
                    (p[1] == '"' || p[1] == '\\'))
                {
                    p++;

                    if(ensure_capacity(&output, &capacity, write_pos+2) != 0)
                    {
                        free(output);
                        return -2;
                    }

                    output[write_pos++] = *p++;
                }
                else if(quote == '"' && *p == '$')
                {
                    p++;

                    if(*p == '?')
                    {
                        p++;

                        char status_text[12];
                        int status_length = snprintf(status_text, sizeof(status_text), "%d", last_status);

                        if(status_length < 0)
                        {
                            free(output);
                            return -1;
                        }

                        if(ensure_capacity(&output, &capacity, write_pos + (size_t)status_length + 1) != 0)
                        {
                            free(output);
                            return -2;
                        }

                        memcpy(output + write_pos, status_text, (size_t)status_length);
                        write_pos += (size_t)status_length;
                    }
                    else
                    {

                        const char *name_start = p;

                        if(isalpha((unsigned char)*p) || *p == '_')
                        {
                            while(isalnum((unsigned char)*p) || *p == '_')
                                p++;

                            size_t name_len = p - name_start;

                            char *name = malloc(name_len + 1);

                            if(name == NULL)
                            {
                                perror("cinder: malloc");
                                free(output);
                                return -2;
                            }

                            memcpy(name, name_start, name_len);
                            name[name_len] = '\0';

                            const char* value = getenv(name);
                            free(name);

                            if(value != NULL)
                            {
                                size_t value_len = strlen(value);

                                if(ensure_capacity(&output, &capacity, write_pos + value_len + 1) != 0)
                                {
                                    free(output);
                                    return -2;
                                }

                                memcpy(output + write_pos, value, value_len);
                                write_pos += value_len;
                            }
                        }
                        else
                        {
                            if(ensure_capacity(&output, &capacity, write_pos + 2) != 0)
                            {
                                free(output);
                            
                                return -2;
                            }

                            output[write_pos++] = '$';
                        } 
                    }
                }
                else if(*p == quote)
                {
                    quote = '\0';
                    p++;
                }
                else
                {
                    if(ensure_capacity(&output, &capacity, write_pos+2) != 0)
                    {
                        free(output);
                        return -2;
                    }

                    output[write_pos++] = *p++;
                }
            }
            else
            {
                if(*p == '\\' && p[1] == '\0')
                {
                    fprintf(stderr, "cinder: trailing escape character\n");
                    free(output);
                    return -1;
                }
                else if (*p == '\\' && p[1] != '\0')
                {
                    p++;

                    if(ensure_capacity(&output, &capacity, write_pos+2) != 0)
                    {
                        free(output);
                        return -2;
                    }

                    output[write_pos++] = *p++;
                }
                else if(*p == '"' || *p == '\'')
                {
                    quote = *p;
                    p++;
                }
                else if(*p == ' ' || *p == '\t')
                {
                    break;
                }
                else if(*p == '$')
                {
                    p++;
                    
                    if(*p == '?')
                    {
                        p++;
                    
                        char status_text[12];
                        int status_length = snprintf(status_text, sizeof(status_text),
                                                     "%d", last_status);
                    
                        if(status_length < 0)
                        {
                            free(output);
                            return -1;
                        }
                    
                        if(ensure_capacity(&output, &capacity,
                                           write_pos + (size_t)status_length + 1) != 0)
                        {
                            free(output);
                            return -2;
                        }
                    
                        memcpy(output + write_pos, status_text, (size_t)status_length);
                        write_pos += (size_t)status_length;
                    }
                    else
                    {

                        const char *name_start = p;

                        if(isalpha((unsigned char)*p) || *p == '_')
                        {
                            while(isalnum((unsigned char)*p) || *p == '_')
                                p++;

                            size_t name_len = p - name_start;
                            char *name = malloc(name_len + 1);

                            if(name == NULL)
                            {
                                perror("cinder: malloc");
                                free(output);
                                return -2;
                            }

                            memcpy(name, name_start, name_len);
                            name[name_len] = '\0';

                            const char *value = getenv(name);
                            free(name);

                            if(value != NULL)
                            {
                                size_t value_len = strlen(value);

                                if(ensure_capacity(&output, &capacity, write_pos + value_len + 1) != 0)
                                {
                                    free(output);
                                    return -2;
                                }

                                memcpy(output + write_pos, value, value_len);
                                write_pos += value_len;
                            }
                        }
                        else
                        {
                            if(ensure_capacity(&output, &capacity, write_pos + 2) != 0)
                            {
                                free(output);
                                return -2;
                            }

                            output[write_pos++] = '$';
                        }
                    }
                }
                else
                {
                    if(ensure_capacity(&output, &capacity, write_pos+2) != 0)
                    {
                        free(output);
                        return -2;
                    }
                    output[write_pos++] = *p++;
                }
            }
        }

        if(quote != '\0')
        {   
            fprintf(stderr, "cinder: unmatched quote\n");
            free(output);
            return -1;
        }

        if(*p != '\0'){
            p++;
        }

        //*write++ = '\0';
        if(ensure_capacity(&output, &capacity, write_pos+1) != 0)
                    {
                        free(output);
                        return -2;
                    }

        output[write_pos++] = '\0';
        argc++;


        // if(*p == '"' || *p == '\'')
        // {
        //     char quote = *p;
        //     p++;

        //     args[argc] = p;

        //     while(*p != '\0' && *p != quote)
        //         p++;

        //     if(*p == '\0')
        //         return -1;

        //     *p++ = '\0'; 
        //     //p++;
        //     argc++;
        // }
        // else
        // {
        //     args[argc++] = p;

        //     while(*p != '\0' && *p != ' ' && *p != '\t')
        //         p++;

        //     if(*p != '\0')
        //         *p++ = '\0';
        // }
    }

    for(int i = 0; i < argc; i++)
    {
        args[i] = output + arg_offsets[i];
    }

    args[argc] = NULL;
    *storage = output;
    return argc;

}

