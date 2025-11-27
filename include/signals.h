/**
 * signals.h - Signal handling for time-sharing simulation
 *
 * Implements SIGALRM, SIGUSR2, and SIGPROF handlers for scheduling simulation
 */

#ifndef SIGNALS_H
#define SIGNALS_H
#include "mlfq.h"

// Signal handler setup
int signals_init(mlfq_scheduler_t *sched);
void signals_cleanup(void);

// Timer setup
int timer_setup_quantum(void); // SIGALRM - 10ms quantum timer
int timer_setup_boost(void);   // SIGPROF - 1000ms priority booster
void timer_stop_all(void);

// Signal trigger functions (for testing/simulation)
void signal_io_complete(pid_t pid); // Send SIGUSR2 for I/O completion

// Handler functions (called by signal handlers)
void handle_quantum_expired(void);
void handle_io_completion(int request_id);
void handle_priority_boost(void);

#endif
