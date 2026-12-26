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


int extract_background(char *line)
{
    char quote = '\0';
    char *background_pos = NULL;

    for(char *p = line; *p != '\0'; p++)
    {
        if(quote != '\0')
        {
            if(*p == quote)
            {
                quote = '\0';
            }
            else if(quote == '"' && *p == '\\' && p[1] != '\0')
            {
                p++;
            }
        }
        else
        {
            if(*p == '\\' && p[1] != '\0')
            {
                p++;
            }
            else if(*p == '"' || *p == '\'')
            {
                quote = *p;
            }
            else if(*p == '&')
            {
                background_pos = p;
            }
        }
    }

    if(background_pos == NULL)
    {
        return 0;
    }

    // allowing only & at the end followed by whitespaces
    char *p = background_pos + 1;

    while(*p == ' ' || *p == '\t')
        p++;

    if(*p != '\0')
    {
        fprintf(stderr, "cinder: '&' is only supported at the end of the command\n");
        return -1;
    }

    *background_pos = '\0';

    // remove whitespace before & 
    while(background_pos > line &&
          (background_pos[-1] == ' ' || background_pos[-1] == '\t'))
    {
      *--background_pos = '\0';
    }

    return 1;
}


int parse_command(char *line, char *args[], char **storage, int last_status, Redirection *redirection)
{
    int argc = 0;
    size_t arg_offsets[64];
    char *p = line;

    *storage = NULL;

    redirection->input_file = NULL;

    redirection->output_file = NULL;
    redirection->append = 0;

    redirection->error_file = NULL;
    redirection->error_append = 0;

    size_t input_file_offset = 0;
    int has_input_redirection = 0;

    size_t output_file_offset = 0;
    int has_output_redirection = 0;

    size_t error_file_offset = 0;
    int has_error_redirection = 0;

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

        if(*p == '<')
        {
            if(has_input_redirection)
            {
                fprintf(stderr, "cinder: multiple input redirections\n");
                free(output);
                return -1;
            }

            has_input_redirection = 1;
            p++;

            while(*p == ' ' || *p == '\t')
                p++;

            if(*p == '\0' || *p == '>' || *p == '<')
            {
                fprintf(stderr, "cinder: missing input filename\n");
                free(output);
                return -1;
            }

            input_file_offset = write_pos;

            while(*p != '\0' && *p != ' ' && *p != '\t')
            {
                if(ensure_capacity(&output, &capacity, write_pos + 2) != 0)
                {
                    free(output);
                    return -2;
                }
            
                output[write_pos++] = *p++;
            }

            output[write_pos++] = '\0';

            continue;
        }

        if(*p == '2' && *(p + 1) == '>')
        {
            if(has_error_redirection)
            {
                fprintf(stderr, "cinder: multiple error redirection\n");
                free(output);
                return -1;
            }

            has_error_redirection = 1;
            p++;   //skip 1
            p++;   // skip >

            if(*p == '>')
            {
                redirection->error_append = 1;
                p++;
            }

            while(*p == ' ' || *p == '\t')
                p++;

            if(*p == '\0' || *p == '>')
            {
                fprintf(stderr, "cinder: missing error filename");
                free(output);
                return -1;
            }

            error_file_offset = write_pos;

            while(*p != '\0' && *p != ' ' && *p != '\t')
            {
                if(ensure_capacity(&output, &capacity, write_pos + 2) != 0)
                {
                    free(output);
                    return -2;
                }
            
                output[write_pos++] = *p++;
            }
            output[write_pos++] = '\0';

            continue;
        }

        if(*p == '>')
        {
            if(has_output_redirection)
            {
                fprintf(stderr, "cinder: multiple output redirections\n");
                free(output);
                return -1;
            }
        
            has_output_redirection = 1;
            p++;  // Skip >

            if(*p == '>')
            {
                redirection->append = 1;
                p++;
            }
            
            while(*p == ' ' || *p == '\t')
                p++;
        
            if(*p == '\0' || *p == '>')
            {
                fprintf(stderr, "cinder: missing output filename\n");
                free(output);
                return -1;
            }
        
            output_file_offset = write_pos;
        
            while(*p != '\0' && *p != ' ' && *p != '\t')
            {
                if(ensure_capacity(&output, &capacity, write_pos + 2) != 0)
                {
                    free(output);
                    return -2;
                }
            
                output[write_pos++] = *p++;
            }
        
            output[write_pos++] = '\0';
        
            continue;
        }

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
                else if(*p == '>' || *p == '<')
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

        // if(*p != '\0'){
        //     p++;
        // }

        if(*p == ' ' || *p == '\t')
        {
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

    if(has_input_redirection)
    {
        redirection->input_file = output + input_file_offset;
    }

    if(has_output_redirection)
    {
        redirection->output_file = output + output_file_offset;
    }

    if(has_error_redirection)
    {
        redirection->error_file = output + error_file_offset;
    }

    args[argc] = NULL;
    *storage = output;
    return argc;

}

