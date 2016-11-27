#include "common.h"
#define SEM_R SHM_R
#define SEM_A SHM_W
union semun
{
  int val;                           
  struct semid_ds *buf;              
  unsigned short int *array;                    
};
struct sembuf sem2[1]={{0,1,0}};
int main(void)
{
  int i,j,k;
  void *init;
  union semun initval,arg;
  initval.val=1;
  arg.val=0;
  semarray[0].sem_num=0;
  semarray[1].sem_num=0;
  semarray[0].sem_op=1;
  semarray[1].sem_op=1;
  semarray[0].sem_flg=0;
  semarray[1].sem_flg=0;
  i=semget(IPC_PRIVATE,1,IPC_CREAT|IPC_EXCL|SHM_R|SHM_W|(SHM_R >>6)|(SHM_W >>6));
  printf("%d\n",i);

  printf("semval:%d\n",semctl(i,0,GETVAL,arg));

  semctl(i,0,SETVAL,initval);

  printf("semval:%d\n",semctl(i,0,GETVAL,arg));
  semop(i,semarray,1);
  printf("semval:%d\n",semctl(i,0,GETVAL,arg));

  semop(i,sem2,1);
  printf("semval:%d\n",semctl(i,0,GETVAL,arg));
}
