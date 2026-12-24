#include "pipeline.h"
#include <stdio.h>
#include <stdlib.h>

#include "pipeline.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    // char line[] = "ls -l | grep txt | sort";

    // char line[] = "echo \"hello | world\" | grep hello";

    // char line[] = "echo hello \\| world";

    // char line[] = "ls |";

    // char line[] = "| ls";

    char line[] = "ls || sort";

    Command commands[MAX_PIPE_COMMANDS];

    int count = parse_pipeline(line, commands, 0);

    if(count < 0)
    {
        printf("Pipeline parsing failed: %d\n", count);
        return 1;
    }

    printf("Number of commands: %d\n", count);

    for(int i = 0; i < count; i++)
    {
        printf("\nCommand %d:\n", i + 1);

        for(int j = 0; j < commands[i].argc; j++)
        {
            printf("  args[%d] = %s\n", j, commands[i].args[j]);
        }

        free(commands[i].storage);
    }

    return 0;
}

