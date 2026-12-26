#ifndef SIGNALS_H
#define SIGNALS_H

#include<signal.h>

extern volatile sig_atomic_t  sigint_received;
extern volatile sig_atomic_t child_changed;

int setup_signal_handling(void);
void reap_background_children(void);

#endif