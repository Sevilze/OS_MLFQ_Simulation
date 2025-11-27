/**
 * request.h - Web Request data structure definition
 *
 * Defines the web_request_t structure and related operations
 */

#ifndef REQUEST_H
#define REQUEST_H

#include <sys/types.h>
#include <time.h>
#include "config.h"

// Forward declaration
struct list_node;

/**
 * Web Request structure
 * Represents a simulated web server request with MLFQ scheduling properties
 */
typedef struct web_request
{
    pid_t pid;             // Process ID of the request handler
    int request_id;        // Unique request identifier
    int priority_level;    // Current priority level (0=highest)
    int cpu_bursts;        // Number of CPU bursts consumed
    int total_cpu_time;    // Total CPU time used (in quantum units)
    request_type_t type;   // Type of request
    request_state_t state; // Current state

    // Timing information
    struct timespec arrival_time;    // When request arrived
    struct timespec start_time;      // When request first started executing
    struct timespec completion_time; // When request completed
    int wait_time_ms;                // Total time spent waiting
    int turnaround_time_ms;          // Total time from arrival to completion
    int response_time_ms;            // Time from arrival to first execution

    // Queue linkage - one for each priority level
    struct list_node *queue_node; // Node in the priority queue

    // Simulation parameters
    int work_remaining; // Remaining work units
    int io_probability; // Probability of I/O (0-100)
} web_request_t;

// Request management functions
web_request_t *request_create(int request_id, request_type_t type);
void request_destroy(web_request_t *request);
void request_reset(web_request_t *request);
void request_print_stats(web_request_t *request);
int request_get_time_slice(web_request_t *request);

// Time utility functions
long timespec_diff_ms(struct timespec *start, struct timespec *end);
void get_current_time(struct timespec *ts);

#endif
