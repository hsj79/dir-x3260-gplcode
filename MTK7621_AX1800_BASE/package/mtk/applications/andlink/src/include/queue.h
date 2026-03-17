#ifndef __QUEUE_H__
#define __QUEUE_H__

#include "state_machine.h"

typedef struct Node {
    EVENT event;
    struct Node *next;
}Node, *Queue;

typedef struct {
    Queue front;
    Queue rear;
} LinkQueue;

void initQueue(LinkQueue *queue);
bool isEmpty(LinkQueue queue);
void enQueue(LinkQueue *queue, EVENT temp);
EVENT deQueue(LinkQueue *queue);
void traversal(LinkQueue queue);
void destoryQueue(LinkQueue *queue);

#endif