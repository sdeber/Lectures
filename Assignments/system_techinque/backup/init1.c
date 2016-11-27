#include "common.h"
#define SEM_R SHM_R
#define SEM_A SHM_W
union semun
{
  int val;                           
  struct semid_ds *buf;              
  unsigned short int *array;                    
};
int main(void)
{
  int i,j,k;
  void *init;
  union semun initval,arg;
  initval.val=1;
  arg.val=0;
  i=semget(SHM_SEM,1,IPC_CREAT|IPC_EXCL|SHM_R|SHM_W|(SHM_R >>6)|(SHM_W >>6));
  if(i==-1)
    printf("sem already exists\n");
  j=shmget(SHM_KEY,SHM_SIZE,IPC_CREAT|IPC_EXCL|SHM_R|SHM_W|(SHM_R >>6)|(SHM_W >>6));
  if(j==-1)
    printf("shm already exists\n");
  printf("%d\t%d\n",i,j);

  if(semctl(i,0,SETVAL,initval)==-1)
   printf("sem: %d\t%s\n",errno,strerror(errno));
  
  init=shmat(j,0,0);
  if(init==NULL)
    printf("shm: %d\t%s\n",errno,strerror(errno));
  k=msgget(MSG_KEY,IPC_CREAT|IPC_EXCL|SHM_R|SHM_W|(SHM_R >>6)|(SHM_W >>6));
  if(k==-1)
    printf("msgq: %d\t%s\n",errno,strerror(errno));
//initialise the head of the entire shared memory.
  *((int*)init)=0;
}
