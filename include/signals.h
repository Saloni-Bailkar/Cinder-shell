#ifndef SIGNALS_H
#define SIGNALS_H

#include<signal.h>

extern volatile sig_atomic_t  sigint_received;

int setup_signal_handling(void);

#endif