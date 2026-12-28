#include "pipeline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int test_valid_pipeline(char *line, int expected_count)
{
    Command commands[MAX_PIPE_COMMANDS];

    int count = parse_pipeline(line, commands, 0);

    if(count != expected_count)
    {
        printf("FAIL: %s (expected %d commands, got %d)\n",
               line, expected_count, count);
        return 1;
    }

    for(int i = 0; i < count; i++)
    {
        free(commands[i].storage);
    }

    printf("PASS: %s\n", line);
    return 0;
}

int test_invalid_pipeline(char *line)
{
    Command commands[MAX_PIPE_COMMANDS];

    int count = parse_pipeline(line, commands, 0);

    if(count != -1)
    {
        printf("FAIL: %s (expected invalid syntax, got %d)\n",
               line, count);
        return 1;
    }

    printf("PASS: %s (invalid syntax detected)\n", line);
    return 0;
}

int main(void)
{
    int failures = 0;

    char valid1[] = "ls -l | grep txt | sort";
    char valid2[] = "echo \"hello | world\" | grep hello";

    char invalid1[] = "ls || sort";
    char invalid2[] = "ls |";
    char invalid3[] = "| ls";

    failures += test_valid_pipeline(valid1, 3);
    failures += test_valid_pipeline(valid2, 2);

    failures += test_invalid_pipeline(invalid1);
    failures += test_invalid_pipeline(invalid2);
    failures += test_invalid_pipeline(invalid3);

    if(failures > 0)
    {
        printf("\n%d pipeline test(s) failed.\n", failures);
        return 1;
    }

    printf("\nAll pipeline tests passed!\n");
    return 0;
}
