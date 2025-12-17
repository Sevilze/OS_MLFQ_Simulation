/**
 * mlfq.c - Multi-Level Feedback Queue Scheduler Implementation
 *
 * Implements MLFQ scheduling with priority degradation and periodic boosting
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/mlfq.h"

void mlfq_init(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;

    for (int i = 0; i < MLFQ_LEVELS; i++)
    {
        queue_init(&sched->queues[i], i);
    }

    sched->current = NULL;
    sched->request_count = 0;
    sched->running = 0;
    sched->boost_counter = 0;

    memset(sched->requests, 0, sizeof(sched->requests));
    memset(&sched->metrics, 0, sizeof(sched_metrics_t));
}

void mlfq_destroy(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;

    for (int i = 0; i < MLFQ_LEVELS; i++)
    {
        queue_destroy(&sched->queues[i]);
    }

    for (int i = 0; i < sched->request_count; i++)
    {
        if (sched->requests[i])
        {
            request_destroy(sched->requests[i]);
            sched->requests[i] = NULL;
        }
    }

    sched->current = NULL;
    sched->request_count = 0;
    sched->running = 0;
}

void mlfq_start(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;
    sched->running = 1;
    printf("[MLFQ] Scheduler started\n");
}

void mlfq_stop(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;
    sched->running = 0;
    printf("[MLFQ] Scheduler stopped\n");
}

int mlfq_add_request(mlfq_scheduler_t *sched, web_request_t *request)
{
    if (!sched || !request)
        return -1;

    if (sched->request_count >= MAX_REQUESTS)
    {
        fprintf(stderr, "[MLFQ] Maximum requests reached\n");
        return -1;
    }

    sched->requests[sched->request_count++] = request;
    sched->metrics.total_requests++;

    request->priority_level = 0;
    request->state = STATE_READY;
    queue_enqueue(&sched->queues[0], request);

    printf("[MLFQ] Added request #%d to queue level 0\n", request->request_id);

    return 0;
}

void mlfq_remove_request(mlfq_scheduler_t *sched, web_request_t *request)
{
    if (!sched || !request)
        return;

    if (request->queue_node)
    {
        queue_remove(&sched->queues[request->priority_level], request);
    }

    if (sched->current == request)
    {
        sched->current = NULL;
    }
}

web_request_t *mlfq_select_next(mlfq_scheduler_t *sched)
{
    if (!sched)
        return NULL;

    for (int i = 0; i < MLFQ_LEVELS; i++)
    {
        if (!queue_is_empty(&sched->queues[i]))
        {
            web_request_t *request = queue_dequeue(&sched->queues[i]);

            // Safeguard completed requests
            if (request && request->state == STATE_COMPLETED)
            {
                continue;
            }

            if (request)
            {
                if (request->response_time_ms < 0)
                {
                    struct timespec now;
                    get_current_time(&now);
                    request->response_time_ms = timespec_diff_ms(&request->arrival_time, &now);
                    get_current_time(&request->start_time);
                }

                request->state = STATE_RUNNING;
                sched->current = request;
                sched->metrics.context_switches++;

                printf("[MLFQ] Selected request #%d (priority %d) to run\n",
                       request->request_id, request->priority_level);

                return request;
            }
        }
    }

    return NULL;
}

void mlfq_yield(mlfq_scheduler_t *sched)
{
    if (!sched || !sched->current)
        return;

    web_request_t *request = sched->current;
    request->state = STATE_READY;

    queue_enqueue(&sched->queues[request->priority_level], request);
    sched->current = NULL;

    printf("[MLFQ] Request #%d yielded, back to queue level %d\n",
           request->request_id, request->priority_level);
}

void mlfq_preempt(mlfq_scheduler_t *sched)
{
    if (!sched || !sched->current)
        return;

    web_request_t *request = sched->current;
    request->cpu_bursts++;
    request->total_cpu_time++;

    printf("[MLFQ] Request #%d preempted (bursts: %d)\n",
           request->request_id, request->cpu_bursts);

    if (request->cpu_bursts >= BURST_THRESHOLD)
    {
        mlfq_demote(sched, request);
        request->cpu_bursts = 0;
    }

    request->state = STATE_READY;
    queue_enqueue(&sched->queues[request->priority_level], request);
    sched->current = NULL;
}

void mlfq_demote(mlfq_scheduler_t *sched, web_request_t *request)
{
    if (!sched || !request)
        return;

    if (request->priority_level < MLFQ_LEVELS - 1)
    {
        int old_level = request->priority_level;
        request->priority_level++;
        sched->metrics.priority_demotions++;

        printf("[MLFQ] Request #%d demoted from level %d to %d\n",
               request->request_id, old_level, request->priority_level);
    }
}

void mlfq_boost_priority(mlfq_scheduler_t *sched, web_request_t *request)
{
    if (!sched || !request)
        return;

    if (request->state == STATE_COMPLETED)
        return;

    if (request->priority_level > 0)
    {
        if (request->queue_node)
        {
            queue_remove(&sched->queues[request->priority_level], request);
        }

        int old_level = request->priority_level;
        request->priority_level = 0;

        if (request->state != STATE_RUNNING)
        {
            queue_enqueue(&sched->queues[0], request);
        }

        sched->metrics.priority_boosts++;

        printf("[MLFQ] Request #%d boosted from level %d to 0 (I/O completion)\n",
               request->request_id, old_level);
    }
}

void mlfq_boost_all(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;

    printf("[MLFQ] Performing periodic priority boost for all requests\n");

    for (int level = 1; level < MLFQ_LEVELS; level++)
    {
        while (!queue_is_empty(&sched->queues[level]))
        {
            web_request_t *request = queue_dequeue(&sched->queues[level]);
            if (request && request->state != STATE_COMPLETED)
            {
                request->priority_level = 0;
                request->cpu_bursts = 0;
                queue_enqueue(&sched->queues[0], request);
                sched->metrics.priority_boosts++;
            }
        }
    }

    if (sched->current && sched->current->priority_level > 0 &&
        sched->current->state != STATE_COMPLETED)
    {
        sched->current->priority_level = 0;
        sched->current->cpu_bursts = 0;
        sched->metrics.priority_boosts++;
    }
}

void mlfq_complete_request(mlfq_scheduler_t *sched, web_request_t *request)
{
    if (!sched || !request)
        return;

    // Don't process the same request more than once
    if (request->state == STATE_COMPLETED)
        return;

    struct timespec now;
    get_current_time(&now);
    request->completion_time = now;
    request->turnaround_time_ms = timespec_diff_ms(&request->arrival_time, &now);
    request->state = STATE_COMPLETED;

    sched->metrics.completed_requests++;
    sched->metrics.total_response_time_ms += request->response_time_ms;
    sched->metrics.total_turnaround_time_ms += request->turnaround_time_ms;

    if (sched->current == request)
    {
        sched->current = NULL;
    }

    printf("[MLFQ] Request #%d completed (turnaround: %d ms)\n",
           request->request_id, request->turnaround_time_ms);
}

sched_metrics_t *mlfq_get_metrics(mlfq_scheduler_t *sched)
{
    return sched ? &sched->metrics : NULL;
}

void mlfq_print_metrics(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;

    sched_metrics_t *m = &sched->metrics;

    printf("\n");
    printf("========================================\n");
    printf("     MLFQ Scheduler Metrics Report      \n");
    printf("========================================\n");
    printf("Total Requests:       %d\n", m->total_requests);
    printf("Completed Requests:   %d\n", m->completed_requests);
    printf("Context Switches:     %d\n", m->context_switches);
    printf("Priority Boosts:      %d\n", m->priority_boosts);
    printf("Priority Demotions:   %d\n", m->priority_demotions);
    printf("----------------------------------------\n");

    if (m->completed_requests > 0)
    {
        printf("Avg Response Time:    %.2f ms\n",
               (double)m->total_response_time_ms / m->completed_requests);
        printf("Avg Turnaround Time:  %.2f ms\n",
               (double)m->total_turnaround_time_ms / m->completed_requests);
    }
    printf("========================================\n\n");
}

void mlfq_print_state(mlfq_scheduler_t *sched)
{
    if (!sched)
        return;

    printf("\n--- MLFQ Scheduler State ---\n");
    printf("Running: %s\n", sched->running ? "Yes" : "No");
    printf("Current Request: %s\n",
           sched->current ? "Yes" : "None");

    if (sched->current)
    {
        printf("  -> Request #%d (Priority %d)\n",
               sched->current->request_id, sched->current->priority_level);
    }

    printf("\nQueue States:\n");
    for (int i = 0; i < MLFQ_LEVELS; i++)
    {
        queue_print(&sched->queues[i]);
    }
    printf("----------------------------\n\n");
}
