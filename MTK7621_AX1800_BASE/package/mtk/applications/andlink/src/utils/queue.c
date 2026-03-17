#include <queue.h>
#include <utils.h>

void initQueue(LinkQueue *queue) {
    queue->front = queue->rear = (Queue)malloc(sizeof(Node));

    if (NULL == queue->front) {
        exit(0);
    }

    queue->front->next = NULL;
}

bool isEmpty(LinkQueue queue) {
    return queue.rear == queue.front ? true : false;
}

void enQueue(LinkQueue *queue, EVENT temp) {
    DBGPRINT(DEBUG_INFO, "event: %d\n", temp);
    Queue q = (Queue)malloc(sizeof(Node));

    if (NULL == q) {
        exit(0);
    }

    q->event = temp;
    q->next = NULL;
    queue->rear->next = q;
    queue->rear = q;
}

EVENT deQueue(LinkQueue *queue) {
    Queue q = NULL;
    EVENT e = -1;

    if (!isEmpty(*queue)) {
        q = queue->front->next;
        queue->front->next = q->next;

        if (queue->rear == q) {
            queue->rear = queue->front;
        }
        e = q->event;

        free(q);
    }
    return e;
}

void traversal(LinkQueue queue) {
    int i = 1;
    Queue q = queue.front->next;

    while (q != NULL) {
        DBGPRINT(DEBUG_WARN, "queue[%d]£º%d\n", i, q->event);
        q = q->next;
        i++;
    }
}

void destoryQueue(LinkQueue *queue) {
    while (queue->front != NULL) {
        queue->rear = queue->front->next;
        free(queue->front);
        queue->front = queue->rear;
    }

    puts("destroy success");
}