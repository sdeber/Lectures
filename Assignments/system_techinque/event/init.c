#include "common.h"

int main(void)
{
  int shm_id,server_id,client_id,feedback_id,shm_lock;
  shm_id=shmget(SHM_KEY,sizeof(long)*1000,0);
  shm_lock=semget(SHM_LOCK,32,0);
