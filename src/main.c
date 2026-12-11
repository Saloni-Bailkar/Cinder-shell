#define _POSIX_C_SOURCE 200809L

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>
#include<signal.h>


int parse_command(char *line, char *args[])
{
    int argc = 0;
    char *p = line;
    char *write = line;

    while(*p != '\0' && argc < 63)
    {
        while(*p == ' ' || *p == '\t')
            p++;

        if(*p == '\0')
            break;

        args[argc] = write;

        char quote = '\0';

        while(*p != '\0')
        {
            if(quote != '\0')
            {
                if(quote == '"' && *p == '\\' && 
                    (p[1] == '"' || p[1] == '\\'))
                {
                    p++;
                    *write++ = *p++;
                }
                else if(*p == quote)
                {
                    quote = '\0';
                    p++;
                }
                else{
                    *write++ = *p++;
                }
            }
            else
            {
                if(*p == '\\' && p[1] == '\0')
                {
                    fprintf(stderr, "cinder: trailing escape character\n");
                    return -1;
                }
                else if (*p == '\\' && p[1] != '\0')
                {
                    p++;
                    *write++ = *p++;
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
                else
                {
                    *write++ = *p++;
                }
            }
        }

        if(quote != '\0'){
            return -1;
        }

        if(*p != '\0'){
            p++;
        }

        *write++ = '\0';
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

    args[argc] = NULL;
    return argc;

}


void execute_command(int argc, char *args[])
{
    //int i = 0;

    // char *token = strtok(line, " \t");
    // while(token != NULL && i < 63)
    // {
    //     args[i++] = token;
    //     token = strtok(NULL, " \t");
    // }

    // args[i] = NULL;

    if(argc == 0 || args[0] == NULL){
        return;
    }

    pid_t pid = fork();

    if(pid == 0)
    {
        signal(SIGINT, SIG_DFL);

        execvp(args[0], args);
        perror("cinder");
        exit(EXIT_FAILURE);
    }
    else if(pid > 0)
    {
        waitpid(pid, NULL, 0);
    }
    else
    {
        perror("fork");
    }
}

int handle_builtin(int argc, char* args[]){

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
            return 1;
        }

        //char *path = strtok(NULL, " \t");
        char *path = args[1];

        if(path == NULL || strcmp(path, "~") == 0)
        {

            path = getenv("HOME");

            if(path == NULL)
            {

                fprintf(stderr, "cinder: cd: HOME not set\n");
                return 1;
            }
        }

        if(chdir(path) != 0)
            perror("cinder: cd");

        return 1;
    }

    return (0);
}



int main(void)
{
    signal(SIGINT, SIG_IGN);

    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;

    int exit_status = 0;

    while(1)
    {
        printf("cinder> ");
        fflush(stdout);

        length = getline(&line, &capacity, stdin);
        if(length == -1)
        {
            printf("\n");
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

            char *args[64];

            int argc = parse_command(line, args);

            if(argc == -1){
                fprintf(stderr, "cinder: invalid command syntax\n");
                continue;
            }

            if(argc == 0)
                continue;

            int handled = handle_builtin(argc, args);

            if(!handled)
            {         // 1 : builtin  0: external
                    execute_command(argc, args);
            }
        }
    }

    free(line);
    return exit_status;
}
