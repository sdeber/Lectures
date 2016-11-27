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
  i=semget(SHM_SEM,0,0);
  if(i==-1)
    printf("sem already exists\n");
  j=shmget(SHM_KEY,0,0);
  if(j==-1)
    printf("shm already exists\n");
  printf("%d\t%d\n",i,j);
  k=msgget(MSG_KEY,0);
  if(k==-1)
    printf("msgq: %d\t%s\n",errno,strerror(errno));
semctl(i,IPC_RMID,NULL);
msgctl(k,IPC_RMID,NULL);
shmctl(j,IPC_RMID,NULL);
}
