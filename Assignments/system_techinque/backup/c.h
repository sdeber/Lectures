#include <sys/types.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#define MSG_R SHM_R
#define MSG_W SHM_W
#define SEM_R SHM_R
#define SEN_A SHM_W

#define REG_SENDER 10
#define REG_LISTENER 11
#define SEND 12
#define DEREG_SENDER 13
#define DEREG_LISTENER 14

#define SERVER_KEY 111112
#define CLIENT_KEY 111113
#define MAX_EVENT 64
#define MSG_LENGTH 64*sizeof(long)
#define SIZE_OF_MSGQUEUE sizeof(int)+2*sizeof(char)+32*MSG_LENGTH
#define SHM_SIZE MAX_EVENT*SIZE_OF_MSGQUEUE+sizeof(int) 

#define GET_NO_OF_LISTENER(Addr) *((int*)(Addr+2*sizeof(char)))
#define GET_SHM_OFFSET(Shm_Addr) *((int*)Shm_Addr)
#define GET_MSGQUEUE_HEAD(Addr) *((char*)Addr)
#define GET_MSGQUEUE_TAIL(Addr) *((char*)(Addr+sizeof(char)))

#define MSG_ALL_RW MSG_R|MSG_W|(MSG_R>>3)|(MSG_W>>3)|(MSG_R>>6)|(MSG_W>>6)
#define SHM_ALL_RW SHM_R|SHM_W|(SHM_R>>6)|(SHM_W>>6)|(SHM_R>>3)|(SHM_W>>3)
struct sembuf semarray[10]={{0,-1,0},{0,1,0},{0,-1,IPC_NOWAIT},{0,1,IPC_NOWAIT}};

struct reg_request
{
  long type;
  pid_t pid;
  int eventno;
};

struct reg_reply
{
  long pid;
  int shm_id;
  int offset;
};
