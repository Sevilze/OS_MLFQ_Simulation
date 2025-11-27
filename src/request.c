/**
 * request.c - Web Request implementation
 *
 * Implements web request management functions
 */

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/request.h"

long timespec_diff_ms(struct timespec *start, struct timespec *end)
{
    long sec_diff = end->tv_sec - start->tv_sec;
    long nsec_diff = end->tv_nsec - start->tv_nsec;
    return (sec_diff * 1000) + (nsec_diff / 1000000);
}

void get_current_time(struct timespec *ts)
{
    clock_gettime(CLOCK_MONOTONIC, ts);
}

web_request_t *request_create(int request_id, request_type_t type)
{
    web_request_t *request = (web_request_t *)malloc(sizeof(web_request_t));
    if (!request)
    {
        perror("Failed to allocate request");
        return NULL;
    }

    memset(request, 0, sizeof(web_request_t));

    request->pid = 0;
    request->request_id = request_id;
    request->priority_level = 0;
    request->cpu_bursts = 0;
    request->total_cpu_time = 0;
    request->type = type;
    request->state = STATE_READY;
    request->queue_node = NULL;

    switch (type)
    {
    case REQUEST_STATIC:
        request->work_remaining = 5 + (rand() % 10);
        request->io_probability = 60;
        break;
    case REQUEST_DYNAMIC:
        request->work_remaining = 15 + (rand() % 20);
        request->io_probability = 40;
        break;
    case REQUEST_COMPUTE:
        request->work_remaining = 30 + (rand() % 30);
        request->io_probability = 10;
        break;
    }

    get_current_time(&request->arrival_time);
    request->wait_time_ms = 0;
    request->turnaround_time_ms = 0;
    request->response_time_ms = -1;

    return request;
}

void request_destroy(web_request_t *request)
{
    if (request)
    {
        free(request);
    }
}

void request_reset(web_request_t *request)
{
    if (!request)
        return;

    request->priority_level = 0;
    request->cpu_bursts = 0;
    request->total_cpu_time = 0;
    request->state = STATE_READY;
    request->queue_node = NULL;
    get_current_time(&request->arrival_time);
    request->wait_time_ms = 0;
    request->turnaround_time_ms = 0;
    request->response_time_ms = -1;
}

int request_get_time_slice(web_request_t *request)
{
    if (!request)
        return TIME_QUANTUM_MS;

    int multiplier = 1;
    for (int i = 0; i < request->priority_level; i++)
    {
        multiplier *= QUANTUM_MULTIPLIER;
    }

    return TIME_QUANTUM_MS * multiplier;
}

static const char *request_type_str(request_type_t type)
{
    switch (type)
    {
    case REQUEST_STATIC:
        return "STATIC";
    case REQUEST_DYNAMIC:
        return "DYNAMIC";
    case REQUEST_COMPUTE:
        return "COMPUTE";
    default:
        return "UNKNOWN";
    }
}

static const char *request_state_str(request_state_t state)
{
    switch (state)
    {
    case STATE_READY:
        return "READY";
    case STATE_RUNNING:
        return "RUNNING";
    case STATE_BLOCKED:
        return "BLOCKED";
    case STATE_COMPLETED:
        return "COMPLETED";
    default:
        return "UNKNOWN";
    }
}

void request_print_stats(web_request_t *request)
{
    if (!request)
        return;

    printf("Request #%d Statistics:\n", request->request_id);
    printf("  Type: %s\n", request_type_str(request->type));
    printf("  State: %s\n", request_state_str(request->state));
    printf("  Priority Level: %d\n", request->priority_level);
    printf("  CPU Bursts: %d\n", request->cpu_bursts);
    printf("  Total CPU Time: %d quantum units\n", request->total_cpu_time);
    printf("  Response Time: %d ms\n", request->response_time_ms);
    printf("  Wait Time: %d ms\n", request->wait_time_ms);
    printf("  Turnaround Time: %d ms\n", request->turnaround_time_ms);
    printf("\n");
}
