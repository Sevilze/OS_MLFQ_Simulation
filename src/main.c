/**
 * main.c - Web Server Load Balancer Simulation (MLFQ)
 *
 * Simulates Apache-style scheduling where requests start at high priority
 * and degrade with CPU usage. Uses signals and timers for time-sharing.
 *
 * Signal Architecture:
 * - SIGALRM: 10ms quantum timer
 * - SIGUSR2: I/O completion (boosts priority)
 * - SIGPROF: Periodic priority booster every 1000ms
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/wait.h>
#include <string.h>
#include <getopt.h>

#include "../include/config.h"
#include "../include/request.h"
#include "../include/queue.h"
#include "../include/mlfq.h"
#include "../include/signals.h"

static mlfq_scheduler_t scheduler;
static volatile sig_atomic_t simulation_running = 1;

extern void mlfq_complete_request(mlfq_scheduler_t *sched, web_request_t *request);
extern int is_quantum_expired(void);
extern int is_io_complete(void);
extern int is_boost_needed(void);
extern void clear_quantum_flag(void);
extern void clear_io_flag(void);
extern void clear_boost_flag(void);

static void sigint_handler(int signo)
{
    (void)signo;
    simulation_running = 0;
    printf("\n[MAIN] Received SIGINT, stopping simulation...\n");
}

static void print_usage(const char *prog_name)
{
    printf("Usage: %s [options]\n", prog_name);
    printf("\nOptions:\n");
    printf("  -n NUM    Number of requests to simulate (default: %d)\n", NUM_REQUESTS);
    printf("  -t TIME   Simulation time in seconds (default: %d)\n", SIMULATION_TIME_S);
    printf("  -q MS     Time quantum in milliseconds (default: %d)\n", TIME_QUANTUM_MS);
    printf("  -v        Verbose output\n");
    printf("  -h        Show this help message\n");
    printf("\nSignal Architecture:\n");
    printf("  SIGALRM   10ms quantum timer (preemption)\n");
    printf("  SIGUSR2   I/O completion (boosts priority)\n");
    printf("  SIGPROF   Periodic priority booster (1000ms)\n");
}

static int create_requests(int num_requests)
{
    printf("\n[MAIN] Creating %d web requests...\n", num_requests);

    for (int i = 0; i < num_requests; i++)
    {
        request_type_t type;
        int r = rand() % 100;
        if (r < 30)
        {
            type = REQUEST_STATIC;
        }
        else if (r < 70)
        {
            type = REQUEST_DYNAMIC;
        }
        else
        {
            type = REQUEST_COMPUTE;
        }

        web_request_t *req = request_create(i + 1, type);
        if (!req)
        {
            fprintf(stderr, "[MAIN] Failed to create request %d\n", i + 1);
            return -1;
        }

        if (mlfq_add_request(&scheduler, req) < 0)
        {
            fprintf(stderr, "[MAIN] Failed to add request %d to scheduler\n", i + 1);
            request_destroy(req);
            return -1;
        }

        printf("  Created Request #%d: Type=%s, Work=%d units\n",
               req->request_id,
               type == REQUEST_STATIC ? "STATIC" : type == REQUEST_DYNAMIC ? "DYNAMIC"
                                                                           : "COMPUTE",
               req->work_remaining);
    }

    return 0;
}

static void simulate_io_event(void)
{
    if (!scheduler.current)
        return;

    web_request_t *current = scheduler.current;

    int r = rand() % 100;
    if (r < current->io_probability)
    {
        printf("[MAIN] Request #%d triggered I/O event\n", current->request_id);
        current->state = STATE_BLOCKED;
        signal_io_complete(0);
    }
}

static void process_signals(void)
{
    if (is_quantum_expired())
    {
        clear_quantum_flag();

        if (scheduler.current)
        {
            web_request_t *current = scheduler.current;

            current->work_remaining--;
            current->total_cpu_time++;

            simulate_io_event();

            if (current->work_remaining <= 0)
            {
                mlfq_complete_request(&scheduler, current);
            }
            else if (current->state == STATE_RUNNING)
            {
                mlfq_preempt(&scheduler);
            }
        }
    }

    if (is_io_complete())
    {
        clear_io_flag();

        for (int i = 0; i < scheduler.request_count; i++)
        {
            web_request_t *req = scheduler.requests[i];
            if (req && req->state == STATE_BLOCKED)
            {
                req->state = STATE_READY;
                mlfq_boost_priority(&scheduler, req);
            }
        }
    }

    if (is_boost_needed())
    {
        clear_boost_flag();
        mlfq_boost_all(&scheduler);
    }
}

static int all_requests_completed(void)
{
    for (int i = 0; i < scheduler.request_count; i++)
    {
        if (scheduler.requests[i] &&
            scheduler.requests[i]->state != STATE_COMPLETED)
        {
            return 0;
        }
    }
    return 1;
}

static void print_request_stats(void)
{
    printf("\n========================================\n");
    printf("     Individual Request Statistics      \n");
    printf("========================================\n");

    for (int i = 0; i < scheduler.request_count; i++)
    {
        web_request_t *req = scheduler.requests[i];
        if (req)
        {
            request_print_stats(req);
        }
    }
}

static void run_simulation(int simulation_time_s, int verbose)
{
    struct timespec start_time, current_time;
    get_current_time(&start_time);

    int elapsed_ms = 0;
    int last_print_s = 0;

    printf("\n[MAIN] Starting simulation (duration: %d seconds)...\n\n", simulation_time_s);

    mlfq_start(&scheduler);

    if (timer_setup_quantum() < 0)
    {
        fprintf(stderr, "[MAIN] Failed to setup quantum timer\n");
        return;
    }

    if (timer_setup_boost() < 0)
    {
        fprintf(stderr, "[MAIN] Failed to setup boost timer\n");
        return;
    }

    while (simulation_running)
    {
        get_current_time(&current_time);
        elapsed_ms = timespec_diff_ms(&start_time, &current_time);

        if (elapsed_ms >= simulation_time_s * 1000)
        {
            printf("\n[MAIN] Simulation time (%d s) reached\n", simulation_time_s);
            break;
        }

        if (all_requests_completed())
        {
            printf("\n[MAIN] All requests completed!\n");
            break;
        }

        process_signals();

        if (!scheduler.current)
        {
            mlfq_select_next(&scheduler);
        }

        if (verbose && (elapsed_ms / 1000) > last_print_s)
        {
            last_print_s = elapsed_ms / 1000;
            printf("\n--- Progress at %d seconds ---\n", last_print_s);
            mlfq_print_state(&scheduler);
        }

        usleep(1000);
    }

    timer_stop_all();
    mlfq_stop(&scheduler);
}

int main(int argc, char *argv[])
{
    int num_requests = NUM_REQUESTS;
    int simulation_time = SIMULATION_TIME_S;
    int verbose = 0;
    int opt;

    while ((opt = getopt(argc, argv, "n:t:q:vh")) != -1)
    {
        switch (opt)
        {
        case 'n':
            num_requests = atoi(optarg);
            if (num_requests < 1 || num_requests > MAX_REQUESTS)
            {
                fprintf(stderr, "Number of requests must be between 1 and %d\n",
                        MAX_REQUESTS);
                return 1;
            }
            break;
        case 't':
            simulation_time = atoi(optarg);
            if (simulation_time < 1)
            {
                fprintf(stderr, "Simulation time must be at least 1 second\n");
                return 1;
            }
            break;
        case 'v':
            verbose = 1;
            break;
        case 'h':
            print_usage(argv[0]);
            return 0;
        default:
            print_usage(argv[0]);
            return 1;
        }
    }

    printf("========================================\n");
    printf("  Web Server Load Balancer Simulation   \n");
    printf("    Multi-Level Feedback Queue (MLFQ)   \n");
    printf("========================================\n");
    printf("Configuration:\n");
    printf("  MLFQ Levels:       %d\n", MLFQ_LEVELS);
    printf("  Time Quantum:      %d ms\n", TIME_QUANTUM_MS);
    printf("  Boost Interval:    %d ms\n", BOOST_INTERVAL_MS);
    printf("  Num Requests:      %d\n", num_requests);
    printf("  Simulation Time:   %d seconds\n", simulation_time);
    printf("  Verbose Mode:      %s\n", verbose ? "ON" : "OFF");
    printf("========================================\n");

    srand(time(NULL));

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa, NULL);

    mlfq_init(&scheduler);

    if (signals_init(&scheduler) < 0)
    {
        fprintf(stderr, "[MAIN] Failed to initialize signals\n");
        mlfq_destroy(&scheduler);
        return 1;
    }

    if (create_requests(num_requests) < 0)
    {
        fprintf(stderr, "[MAIN] Failed to create requests\n");
        signals_cleanup();
        mlfq_destroy(&scheduler);
        return 1;
    }

    if (verbose)
    {
        mlfq_print_state(&scheduler);
    }

    run_simulation(simulation_time, verbose);

    print_request_stats();
    mlfq_print_metrics(&scheduler);

    signals_cleanup();
    mlfq_destroy(&scheduler);

    printf("[MAIN] Simulation completed successfully\n");
    return 0;
}
