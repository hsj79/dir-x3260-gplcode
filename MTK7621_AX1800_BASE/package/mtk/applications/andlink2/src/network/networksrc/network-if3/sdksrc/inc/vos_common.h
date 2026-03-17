

#ifndef VOS_COMMON_H
#define VOS_COMMON_H


#define SEM_NO_WAIT          (0)
#define SEM_WAIT_FOREVER     (-1)

#define vosMalloc 	malloc
#define vosFree 	free

typedef int (*timer_handler_t)(void *);

typedef struct {
	int valid;
	int index;
	char name[16];
	int interval;  //ms
	unsigned long long timeout; // ms
	timer_handler_t timerHandler;
	void *args;
	int timer_state;
}vos_timer_t;

typedef struct node_t
{
    struct node_t * previous;
    struct node_t * next;
}vos_node;

typedef struct voslist
{
    vos_node node;
    int count;
}vos_list;


void vosInit(void);
void vosSleep(int sec, int nsec);
long vosGetCurrentTimeSec(void);

void vosStartTimer(void);

int vosAddTimer(vos_timer_t *timer);

int vosDelTimerByIdx(int idx);

int vosCreateThread(char *name, int stackSize, int threadPri, void (*f)(void *), void *args);

int vosThreadLockInit(char *name);

int vosThreadLock(int lockid);

int vosThreadUnLock(int lockid);

int vosThreadLockDestroy(int lockid);

int vosSemInit(char *name, int initial_value);

int vosSemWait(int id, int timeout);

int vosSemPost(int id);

int vosSemDestroy(int id);

void vosListInit(vos_list * pList);

vos_node * vosListFirst(vos_list * pList);

void vosListAdd(vos_list * pList, vos_node * pNode);

void vosListDelete(vos_list * pList, vos_node * pNode);

vos_node * vosListNext(vos_node * pNode);

void strtolower(char *str);


#endif


