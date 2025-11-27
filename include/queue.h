/**
 * queue.h - Queue data structure for MLFQ
 *
 * Implements a simple linked list queue for managing requests at each priority level
 */

#ifndef QUEUE_H
#define QUEUE_H
#include "request.h"

/**
 * List node structure for queue implementation
 */
typedef struct list_node
{
    web_request_t *request;
    struct list_node *next;
    struct list_node *prev;
} list_node_t;

/**
 * Queue structure - represents one priority level queue
 */
typedef struct
{
    list_node_t *head;
    list_node_t *tail;
    int count;
    int level; // Priority level this queue represents
} queue_t;

// Queue operations
void queue_init(queue_t *q, int level);
void queue_destroy(queue_t *q);
int queue_is_empty(queue_t *q);
int queue_size(queue_t *q);

// Enqueue/Dequeue operations
void queue_enqueue(queue_t *q, web_request_t *request);
web_request_t *queue_dequeue(queue_t *q);
web_request_t *queue_peek(queue_t *q);

// Remove specific request from queue
void queue_remove(queue_t *q, web_request_t *request);

// Debug/Print operations
void queue_print(queue_t *q);

#endif
