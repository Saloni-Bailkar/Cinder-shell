#define _POSIX_C_SOURCE 200809L

#include "signals.h"
#include<unistd.h>

volatile sig_atomic_t sigint_received = 0;

/*signal handler for sigint*/
void handle_sigint(int signal)
{
    (void)signal;

    sigint_received = 1;
    write(STDOUT_FILENO, "\n", 1);
}

int setup_signal_handling(void)
{
    struct sigaction sa;

    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1)
    {
        return 1;
    }

    return 0;
}
