#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#define SHM_KEY 111114
#define SHM_SEM 111112
#define MSG_KEY 111113
#define MAX_EVENT 64
#define MAX_NO_LISTENER 32
#define MAX_NO_SENDER 32
#define MSG_LENGTH (64*sizeof(long))
#define SIZE_OF_MSGQUEUE (5*sizeof(int)+2*sizeof(char)+32*MSG_LENGTH+(MAX_NO_LISTENER+MAX_NO_SENDER)*sizeof(pid_t))
#define SHM_SIZE (sizeof(int)+MAX_EVENT*SIZE_OF_MSGQUEUE) 
#define EVENT_GP 1000

struct sembuf lock[1]={{0,-1,0}};
struct sembuf unlock[1]={{0,1,0}};
