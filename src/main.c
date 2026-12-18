#define _POSIX_C_SOURCE 200809L

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>
#include<signal.h>
#include<ctype.h>
#include<errno.h>
#include<stdint.h>

#define HISTORY_LIMIT 100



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


int execute_command(int argc, char *args[])
{
    //int i = 0;

    // char *token = strtok(line, " \t");
    // while(token != NULL && i < 63)
    // {
    //     args[i++] = token;
    //     token = strtok(NULL, " \t");
    // }

    // args[i] = NULL;

    if(argc == 0 || args[0] == NULL)
    {
        return 0;
    }

    pid_t pid = fork();

    if(pid == 0)
    {
        signal(SIGINT, SIG_DFL);

        execvp(args[0], args);

        int error = errno;

        perror("cinder");

        if(error == ENOENT)
        {
            _exit(127);
        }

        _exit(126);
    }
    else if(pid > 0)
    {
        int status;

        while(waitpid(pid, &status, 0) == -1)
        {
            if(errno == EINTR)
            {
                continue;
            }

            perror("cinder: waitpid");
            return 1;
        }

        if(WIFEXITED(status))
        {
            return WEXITSTATUS(status);
        }

        if(WIFSIGNALED(status))
        {
            return 128 + WTERMSIG(status);
        }

        return 1;
    }
    else
    {
        perror("cinder: fork");
        return 1;
    }
}

int handle_builtin(int argc, char* args[], char *history[], int history_count, char **old_directory, int *command_status)
{
    *command_status = 0;
    // char *token = strtok(line, " \t");

    // if(token == NULL)
    //     return 1;

    if(argc == 0){
        return 1;
    }

    if(strcmp(args[0] , "cd") == 0)
    {
        if(argc > 2){
            fprintf(stderr, "cinder: cd: too many arguments\n");
            *command_status = 1;
            return 1;
        }

        //char *path = strtok(NULL, " \t");
        char *path = NULL;
        char *expanded_path = NULL;
        int print_directory = 0;

        if(argc == 1 || strcmp(args[1], "~") == 0)
        {
            path = getenv("HOME");

            if(path == NULL)
            {

                fprintf(stderr, "cinder: cd: HOME not set\n");
                *command_status = 1;
                return 1;
            }
        }
        else if(strcmp(args[1], "-") == 0)
        {
            if(*old_directory == NULL)
            {
                fprintf(stderr, "cinder: cd: OLDPWD not set\n");
                *command_status = 1;
                return 1;
            }

            path = *old_directory;
            print_directory = 1;
        }
        else
        {
            path = args[1];

            if(path[0] == '~' && path[1] == '/')
            {
                char *home = getenv("HOME");

                if(home == NULL)
                {
                    fprintf(stderr, "cinder: cd: HOME not set\n");
                    *command_status = 1;
                    return 1;
                }

                size_t home_length = strlen(home);
                size_t suffix_length = strlen(path + 1);

                expanded_path = malloc(home_length + suffix_length + 1);

                if(expanded_path == NULL)
                {
                    perror("cinder: cd");
                    *command_status = 1;
                    return 1;
                }

                memcpy(expanded_path, home, home_length);
                memcpy(expanded_path + home_length, path + 1, suffix_length + 1);

                path = expanded_path;
            }
        }
        
        char *current_directory = getcwd(NULL, 0);

        if(current_directory == NULL)
        {
            perror("cinder: cd");
            free(expanded_path);
            *command_status = 1;
            return 1;
        }

        if(chdir(path) != 0)
        {
            perror("cinder: cd");
            free(current_directory);
            free(expanded_path);
            *command_status = 1;
            return 1;
        }

        free(expanded_path);    

        free(*old_directory);
        *old_directory = current_directory;

        /* Updating OLDPWD*/
        if(setenv("OLDPWD", *old_directory, 1) != 0)
        {
            perror("cinder: cd: OLDPWD");
            *command_status = 1;
        }
        
        char *new_directory = getcwd(NULL, 0);

        if(new_directory == NULL)
        {
            perror("cinder: cd");
            *command_status = 1;
        }
        else
        {
            /* Updating PWD*/
            if(setenv("PWD", new_directory, 1) != 0)
            {
                perror("cinder: cd: PWD");
                *command_status = 1;
            }

            /*Print only when using cd -*/
            if(print_directory)
            {
                printf("%s\n", new_directory);    
            }

            free(new_directory);
        }

        return 1;
    }

    if(strcmp(args[0], "pwd") == 0)
    {

        if(argc > 1)
        {
            fprintf(stderr, "cinder: pwd: too many arguments\n");
            *command_status = 1;
            return 1;
        }

        char cwd[4096];

        if(getcwd(cwd, sizeof(cwd)) == NULL)
        {
            perror("cinder: pwd");
            *command_status = 1;
            return 1;
        }

        printf("%s\n", cwd);
        return 1;
    }

    if(strcmp(args[0], "echo") == 0)
    {
        for(int i = 1; i < argc; i++)
        {
            printf("%s", args[i]);

            if(i < argc - 1)
            {
                printf(" ");
            }
        }
        printf("\n");
        return 1;
    }

    if(strcmp(args[0], "clear") == 0)
    {
        if(argc > 1)
        {
            fprintf(stderr, "cinder: clear: too many arguments\n");
            *command_status = 1;
            return 1;
        }

        printf("\033[2J\033[3J\033[H");
        fflush(stdout);

        return 1;
    }

    if(strcmp(args[0], "history") == 0)
    {
        if(argc > 1)
        {
            fprintf(stderr, "cinder: history: too many arguments\n");
            *command_status = 1;
            return 1;
        }

        for(int i = 0; i < history_count; i++)
        {
            printf("%d  %s\n", i + 1, history[i]);
        }

        return 1;
    }

    if(strcmp(args[0], "help") == 0)
    {
        if(argc > 1)
        {
            fprintf(stderr, "cinder: help: too many arguments\n");
            *command_status = 1;
            return 1;
        }

        printf("Cinder Shell - Available Commands\n\n");

        printf("cd       Change the current directory\n");
        printf("pwd      Print the current directory\n");
        printf("echo     Display text\n");
        printf("clear    Clear the terminal\n");
        printf("export   Set an environment variable\n");
        printf("unset    Remove an environment variable\n");
        printf("history  Display command history\n");
        printf("help     Display available commands\n");
        printf("exit     Exit Cinder\n");

        return 1;
    }

    if(strcmp(args[0], "export") == 0)
    {
        
        if(argc != 2)
        {
            fprintf(stderr, "cinder: export: expected NAME=value\n");
            *command_status = 1;
            return 1;
        }

        char *equal = strchr(args[1], '=');

        if(equal == NULL)
        {
            fprintf(stderr, "cinder: export: expected NAME=value\n");
            *command_status = 1;
            return 1;
        }

        *equal = '\0';

        if(setenv(args[1], equal + 1, 1) != 0)
        {
            perror("cinder: export");
            *command_status = 1;
        }
        return 1;
    }

    if(strcmp(args[0], "unset") == 0)
    {
        if(argc != 2)
        {
            fprintf(stderr, "cinder: unset: expected variable name\n");
            *command_status = 1;
            return 1;
        }

        if(unsetenv(args[1]) != 0)
        {
            perror("cinder: unset");
            *command_status = 1;
        }

        return 1;
    }

    return (0);
}

volatile sig_atomic_t sigint_received = 0;

/*signal handler for sigint*/
void handle_sigint(int signal)
{
    (void)signal;

    sigint_received = 1;
    write(STDOUT_FILENO, "\n", 1);
}


int main(void)
{
    // signal(SIGINT, SIG_IGN);
    struct sigaction sa;

    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1)
    {
        perror("cinder: sigaction");
        return 1;
    }

    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;

    int exit_status = 0;
    int last_status = 0;
    int command_status = 0;

    char *history[HISTORY_LIMIT] = {NULL};
    int history_count = 0;
    char *old_directory = NULL;
    char *initial_old_directory = getenv("OLDPWD");

    if(initial_old_directory != NULL)
    {
        old_directory = strdup(initial_old_directory);

        if(old_directory == NULL)
        {
            perror("cinder: OLDPWD");
        }
    }
    

    while(1)
    {
        printf("cinder> ");
        fflush(stdout);

        sigint_received = 0;

        length = getline(&line, &capacity, stdin);
        if(length == -1)
        {
            if(sigint_received)
            {
                clearerr(stdin);
                continue;
            }

            if(feof(stdin))
            {
                printf("\n");
                break;
            }

            perror("cinder: getline");
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        if(strncmp(line, "exit", 4) == 0 && (line[4] == '\0'
            || line[4] == ' ' || line[4] == '\t'))
            {
            
                char *arg = line + 4;

                while(*arg == ' ' || *arg == '\t')
                {
                    arg++;
                }

                if(*arg != '\0')
                {
                    exit_status = atoi(arg);
                }

            break;
        }

        if(line[0] != '\0')
        {
            char *command = strdup(line);

            if(command == NULL)
            {
                perror("cinder: history");
            }
            else
            {
                if(history_count == HISTORY_LIMIT)
                {
                    free(history[0]);

                    memmove(history, history + 1, (HISTORY_LIMIT - 1) * sizeof(char*));

                    history_count--;
                }

                history[history_count++] = command;
            }

            char *args[64];
            char *storage = NULL;

            int argc = parse_command(line, args, &storage, last_status);

            if(argc == -1)
            {
                last_status = 2;
                continue;
            }

            if(argc == -2)
            {
                last_status = 1;
                continue;
            }

            if(argc == 0)
            {
                free(storage);
                continue;
            }

            int handled = handle_builtin(argc, args, history, history_count, &old_directory, &command_status);

            if(handled)
            {           
                // 1 : builtin  0: external
                last_status = command_status;
            }
            else
            {        
                    last_status = execute_command(argc, args);
            }

            free(storage);
        }
    }

    for(int i = 0; i < history_count; i++)
    {
        free(history[i]);
    }

    free(old_directory);
    free(line);
    return exit_status;
}
