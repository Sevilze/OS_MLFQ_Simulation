/**
 * queue.c - Queue implementation for MLFQ
 *
 * Implements linked list queue operations for priority queues
 */

#include <stdio.h>
#include <stdlib.h>
#include "../include/queue.h"

void queue_init(queue_t *q, int level)
{
    if (!q)
        return;

    q->head = NULL;
    q->tail = NULL;
    q->count = 0;
    q->level = level;
}

void queue_destroy(queue_t *q)
{
    if (!q)
        return;

    list_node_t *current = q->head;
    while (current)
    {
        list_node_t *next = current->next;
        free(current);
        current = next;
    }

    q->head = NULL;
    q->tail = NULL;
    q->count = 0;
}

int queue_is_empty(queue_t *q)
{
    return (q == NULL || q->count == 0);
}

int queue_size(queue_t *q)
{
    return q ? q->count : 0;
}

void queue_enqueue(queue_t *q, web_request_t *request)
{
    if (!q || !request)
        return;

    list_node_t *node = (list_node_t *)malloc(sizeof(list_node_t));
    if (!node)
    {
        perror("Failed to allocate queue node");
        return;
    }

    node->request = request;
    node->next = NULL;
    node->prev = q->tail;

    if (q->tail)
    {
        q->tail->next = node;
    }
    else
    {
        q->head = node;
    }

    q->tail = node;
    q->count++;

    request->queue_node = node;
}

web_request_t *queue_dequeue(queue_t *q)
{
    if (!q || !q->head)
        return NULL;

    list_node_t *node = q->head;
    web_request_t *request = node->request;

    q->head = node->next;
    if (q->head)
    {
        q->head->prev = NULL;
    }
    else
    {
        q->tail = NULL;
    }

    q->count--;

    if (request)
    {
        request->queue_node = NULL;
    }

    free(node);
    return request;
}

web_request_t *queue_peek(queue_t *q)
{
    if (!q || !q->head)
        return NULL;
    return q->head->request;
}

void queue_remove(queue_t *q, web_request_t *request)
{
    if (!q || !request || !request->queue_node)
        return;

    list_node_t *node = request->queue_node;

    if (node->prev)
    {
        node->prev->next = node->next;
    }
    else
    {
        q->head = node->next;
    }

    if (node->next)
    {
        node->next->prev = node->prev;
    }
    else
    {
        q->tail = node->prev;
    }

    q->count--;
    request->queue_node = NULL;
    free(node);
}

void queue_print(queue_t *q)
{
    if (!q)
    {
        printf("Queue: NULL\n");
        return;
    }

    printf("Queue Level %d [%d items]: ", q->level, q->count);

    list_node_t *current = q->head;
    while (current)
    {
        if (current->request)
        {
            printf("R%d(P%d) ", current->request->request_id,
                   current->request->priority_level);
        }
        current = current->next;
    }
    printf("\n");
}
