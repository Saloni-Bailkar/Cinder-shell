#define _POSIX_C_SOURCE 200809L

#include "builtins.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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


