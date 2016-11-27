#include "c.h"
int server_id,client_id;
int counter=0;
struct queue_addrs
{
  int eventno;
  void *addr;
};
struct queue_addrs event_addrs[64];

int event_producer(int eventno)
{
  struct reg_request request;
  pid_t pid=getpid();
  request.type=REG_SENDER;
  request.pid=pid;
  request.eventno=eventno;
  server_id=msgget(SERVER_KEY,0);
  client_id=msgget(CLIENT_KEY,0);
  if(counter>=64) //max # of events exceeds.
    return -1;
  msgsnd(server_id,&request,sizeof(struct reg_request),0);
