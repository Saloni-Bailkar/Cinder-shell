#define _POSIX_C_SOURCE 200809L

#include "signals.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>

volatile sig_atomic_t sigint_received = 0;
volatile sig_atomic_t child_changed = 0;

/*signal handler for sigint*/
void handle_sigint(int signal)
{
    (void)signal;

    sigint_received = 1;
    write(STDOUT_FILENO, "\n", 1);
}

/*signal handler for sigchld*/
void handle_sigchld(int signal)
{
    (void)signal;

    child_changed = 1;
}

void reap_background_children(void)
{
    int status;
    pid_t pid;

    if(!child_changed)
    {
        return;
    }

    child_changed = 0;

    while((pid = waitpid(-1, &status, WNOHANG)) > 0)
    {
        printf("[cinder] Background process %d finished\n", pid);
    }
}

int setup_signal_handling(void)
{
    struct sigaction sa;

    /* Handle Ctrl+C */
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGINT, &sa, NULL) == -1)
    {
        return 1;
    }

    /* Handle child process state change*/
    sa.sa_handler = handle_sigchld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if(sigaction(SIGCHLD, &sa, NULL) == -1)
    {
        return -1;
    }

    return 0;
}
