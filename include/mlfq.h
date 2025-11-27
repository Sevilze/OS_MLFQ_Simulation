/**
 * mlfq.h - Multi-Level Feedback Queue Scheduler
 *
 * Main scheduler interface for the MLFQ implementation
 */

#ifndef MLFQ_H
#define MLFQ_H

#include "config.h"
#include "queue.h"
#include "request.h"

/**
 * Scheduler metrics structure
 */
typedef struct
{
    int total_requests;
    int completed_requests;
    long total_wait_time_ms;
    long total_turnaround_time_ms;
    long total_response_time_ms;
    int context_switches;
    int priority_boosts;
    int priority_demotions;
} sched_metrics_t;

/*
 * MLFQ Scheduler structure
 */
typedef struct
{
    queue_t queues[MLFQ_LEVELS];           // Priority queues
    web_request_t *current;                // Currently running request
    web_request_t *requests[MAX_REQUESTS]; // All requests
    int request_count;                     // Number of requests
    sched_metrics_t metrics;               // Scheduling metrics
    int running;                           // Scheduler running flag
    int boost_counter;                     // Counter for priority boost
} mlfq_scheduler_t;

// Scheduler lifecycle
void mlfq_init(mlfq_scheduler_t *sched);
void mlfq_destroy(mlfq_scheduler_t *sched);
void mlfq_start(mlfq_scheduler_t *sched);
void mlfq_stop(mlfq_scheduler_t *sched);

// Request management
int mlfq_add_request(mlfq_scheduler_t *sched, web_request_t *request);
void mlfq_remove_request(mlfq_scheduler_t *sched, web_request_t *request);

// Scheduling operations
web_request_t *mlfq_select_next(mlfq_scheduler_t *sched);
void mlfq_yield(mlfq_scheduler_t *sched);
void mlfq_preempt(mlfq_scheduler_t *sched);

// Priority management
void mlfq_demote(mlfq_scheduler_t *sched, web_request_t *request);
void mlfq_boost_priority(mlfq_scheduler_t *sched, web_request_t *request);
void mlfq_boost_all(mlfq_scheduler_t *sched);

// Metrics
void mlfq_print_metrics(mlfq_scheduler_t *sched);
void mlfq_print_state(mlfq_scheduler_t *sched);
sched_metrics_t *mlfq_get_metrics(mlfq_scheduler_t *sched);

#endif
