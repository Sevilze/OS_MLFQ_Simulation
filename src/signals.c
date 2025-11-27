/*
 * signals.c - Signal handling for time-sharing simulation
 *
 * Implements signal handlers for:
 * - SIGALRM: 10ms quantum timer (preemption)
 * - SIGUSR2: I/O completion (priority boost)
 * - SIGPROF: Periodic priority booster (1000ms)
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/time.h>
#include <unistd.h>
#include <string.h>
#include "../include/signals.h"

static mlfq_scheduler_t *g_scheduler = NULL;
static volatile sig_atomic_t g_quantum_expired = 0;
static volatile sig_atomic_t g_io_complete = 0;
static volatile sig_atomic_t g_boost_needed = 0;

extern void mlfq_complete_request(mlfq_scheduler_t *sched, web_request_t *request);

static void sigalrm_handler(int signo)
{
    (void)signo;
    g_quantum_expired = 1;
}

static void sigusr2_handler(int signo)
{
    (void)signo;
    g_io_complete = 1;
}

static void sigprof_handler(int signo)
{
    (void)signo;
    g_boost_needed = 1;
}

int signals_init(mlfq_scheduler_t *sched)
{
    if (!sched)
        return -1;

    g_scheduler = sched;
    g_quantum_expired = 0;
    g_io_complete = 0;
    g_boost_needed = 0;

    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigalrm_handler;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGALRM, &sa, NULL) < 0)
    {
        perror("sigaction SIGALRM");
        return -1;
    }

    sa.sa_handler = sigusr2_handler;
    if (sigaction(SIGUSR2, &sa, NULL) < 0)
    {
        perror("sigaction SIGUSR2");
        return -1;
    }

    sa.sa_handler = sigprof_handler;
    if (sigaction(SIGPROF, &sa, NULL) < 0)
    {
        perror("sigaction SIGPROF");
        return -1;
    }

    printf("[SIGNALS] Signal handlers initialized\n");
    return 0;
}

void signals_cleanup(void)
{
    signal(SIGALRM, SIG_DFL);
    signal(SIGUSR2, SIG_DFL);
    signal(SIGPROF, SIG_DFL);

    timer_stop_all();

    g_scheduler = NULL;
    printf("[SIGNALS] Signal handlers cleaned up\n");
}

int timer_setup_quantum(void)
{
    struct itimerval timer;

    timer.it_value.tv_sec = 0;
    timer.it_value.tv_usec = TIME_QUANTUM_MS * 1000;
    timer.it_interval.tv_sec = 0;
    timer.it_interval.tv_usec = TIME_QUANTUM_MS * 1000;

    if (setitimer(ITIMER_REAL, &timer, NULL) < 0)
    {
        perror("setitimer REAL");
        return -1;
    }

    printf("[SIGNALS] Quantum timer started (interval: %d ms)\n", TIME_QUANTUM_MS);
    return 0;
}

int timer_setup_boost(void)
{
    struct itimerval timer;

    timer.it_value.tv_sec = BOOST_INTERVAL_MS / 1000;
    timer.it_value.tv_usec = (BOOST_INTERVAL_MS % 1000) * 1000;
    timer.it_interval.tv_sec = BOOST_INTERVAL_MS / 1000;
    timer.it_interval.tv_usec = (BOOST_INTERVAL_MS % 1000) * 1000;

    if (setitimer(ITIMER_PROF, &timer, NULL) < 0)
    {
        perror("setitimer PROF");
        return -1;
    }

    printf("[SIGNALS] Priority boost timer started (interval: %d ms)\n", BOOST_INTERVAL_MS);
    return 0;
}

void timer_stop_all(void)
{
    struct itimerval timer;
    memset(&timer, 0, sizeof(timer));

    setitimer(ITIMER_REAL, &timer, NULL);
    setitimer(ITIMER_PROF, &timer, NULL);
    setitimer(ITIMER_VIRTUAL, &timer, NULL);

    printf("[SIGNALS] All timers stopped\n");
}

void signal_io_complete(pid_t pid)
{
    if (pid > 0)
    {
        kill(pid, SIGUSR2);
    }
    else
    {
        raise(SIGUSR2);
    }
}

void handle_quantum_expired(void)
{
    if (!g_quantum_expired || !g_scheduler)
        return;

    g_quantum_expired = 0;

    if (g_scheduler->current)
    {
        web_request_t *current = g_scheduler->current;

        current->work_remaining--;

        if (current->work_remaining <= 0)
        {
            mlfq_complete_request(g_scheduler, current);
        }
        else
        {
            mlfq_preempt(g_scheduler);
        }
    }
}

void handle_io_completion(int request_id)
{
    if (!g_scheduler)
        return;

    g_io_complete = 0;

    for (int i = 0; i < g_scheduler->request_count; i++)
    {
        web_request_t *req = g_scheduler->requests[i];
        if (req && req->request_id == request_id && req->state != STATE_COMPLETED)
        {
            mlfq_boost_priority(g_scheduler, req);
            return;
        }
    }
}

void handle_priority_boost(void)
{
    if (!g_boost_needed || !g_scheduler)
        return;

    g_boost_needed = 0;
    mlfq_boost_all(g_scheduler);
}

int is_quantum_expired(void)
{
    return g_quantum_expired;
}

int is_io_complete(void)
{
    return g_io_complete;
}

int is_boost_needed(void)
{
    return g_boost_needed;
}

void clear_quantum_flag(void)
{
    g_quantum_expired = 0;
}

void clear_io_flag(void)
{
    g_io_complete = 0;
}

void clear_boost_flag(void)
{
    g_boost_needed = 0;
}
