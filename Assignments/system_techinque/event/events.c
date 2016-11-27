#include "events.h"
#define SYNC 0
#define ASYNC 1
//get the number of producer.
#define GET_SENDER(Addr) *((int*)(Addr+sizeof(int)))
//get the number of listener
#define GET_NO_LISTENER(Addr) *((int*)(Addr+2*sizeof(int)))
//get the event number
#define GET_EVENTNO(Addr) *((int*)(Addr))
//get the place where the head and tail pointer of the msg queue are stored.
#define GET_MSGQUEUE_HEAD(Addr) *((int*)(Addr+3*sizeof(int)))
#define GET_MSGQUEUE_TAIL(Addr) *((int*)(Addr+3*sizeof(int)+sizeof(int)))
//get the memory address of the event queue.
#define GET_MSGQUEUE_INIT_ADDR(Addr) (Addr+3*sizeof(int)+2*sizeof(int))
//get the space management information of the sender list and the listener list.
#define GET_LISTENER_NODE(Addr) *((unsigned int*)(GET_MSGQUEUE_INIT_ADDR(Addr)+32*MSG_LENGTH))
#define GET_SENDER_NODE(Addr) *((unsigned int*)((GET_MSGQUEUE_INIT_ADDR(Addr)+32*MSG_LENGTH)+sizeof(int)+MAX_NO_LISTENER*sizeof(pid_t)))
//Position range 0-31
//get a particular listnener(sender)'s pid
#define GET_LISTENER(Addr,Position) *((pid_t*)(GET_MSGQUEUE_INIT_ADDR(Addr)+32*MSG_LENGTH+sizeof(int)+(Position)*sizeof(pid_t)))
#define GET_SENDER_PID(Addr,Position) *((pid_t*)(GET_MSGQUEUE_INIT_ADDR(Addr)+32*MSG_LENGTH+MAX_NO_LISTENER*sizeof(pid_t)+2*sizeof(int)+(Position)*sizeof(pid_t)))
//get the number of listener that is written by the sender in a cell of the event queue. 
#define NO_OF_PROCESSOR(MSG_Addr) *((int*)(MSG_Addr+MSG_LENGTH-sizeof(int)))

 union semun
{
  int val;                           
  struct semid_ds *buf;              
  unsigned short int *array;                    
};
struct queue_addr 
{
  int eventno;
  unsigned int position_in_list;
  void *addr,*msg_q_addr;
};

struct listening_array
{
  int eventno,private_q_start,type;
  unsigned int position_in_list;
  void *addr,*msg_q_addr;
  event_handler *handler;
};

struct msg_
{
  long pid;
  int eventno;
  int sizeofevent;
};
union semun arg;
struct queue_addr sending_list[MAX_EVENT];
struct listening_array listening_list[MAX_EVENT];
int send_counter=0,listen_counter=0;
int shm_lock,shm_id,msgq_id;
void *shm_addr;
sigset_t sigsets;

int _read(int i,void* event, int sizeofevent)
{
  int no_of_processor;
  bcopy(listening_list[i].msg_q_addr+listening_list[i].private_q_start*MSG_LENGTH,
	event,
	sizeofevent);
  no_of_processor=NO_OF_PROCESSOR(listening_list[i].msg_q_addr+listening_list[i].private_q_start*MSG_LENGTH);
  if(no_of_processor<=0)
    return -1;
  NO_OF_PROCESSOR(listening_list[i].msg_q_addr+listening_list[i].private_q_start*MSG_LENGTH)=--no_of_processor;
  if(no_of_processor==0)
    GET_MSGQUEUE_TAIL(listening_list[i].addr)=(listening_list[i].private_q_start+1)%32;
  listening_list[i].private_q_start=(listening_list[i].private_q_start+1)%32;
  return 0;
}

void async_handler(int eventno)
{
  int i,status;
  void *event_addr,*event;
  pid_t pid=getpid();
  struct msg_ m;
  while(msgrcv(msgq_id,&m,sizeof(struct msg_)-sizeof(long),(long)pid,IPC_NOWAIT)!=-1)
    {
      for(i=0;i<=MAX_EVENT;i++)
	if(listening_list[i].eventno==m.eventno)
	  {
	    if(listening_list[i].type!=SYNC)
	      {
		event_addr=GET_MSGQUEUE_INIT_ADDR(listening_list[i].addr)+listening_list[i].private_q_start*MSG_LENGTH;
		event=malloc(m.sizeofevent);
		semop(shm_lock,lock,1);
		status=_read(i,event,m.sizeofevent);
		semop(shm_lock,unlock,1);
		listening_list[i].handler(eventno,event,&(m.sizeofevent));
		free(event);
	      }
	    break;
	  }
    }
}

void auto_producer_off(void)
{
  int i;
  for(i=0;i<MAX_EVENT;i++)
    if(sending_list[i].eventno!=0)
      event_producer_off(sending_list[i].eventno);
}
void auto_subscribe_off(void)
{
  int i;
  for(i=0;i<MAX_EVENT;i++)
    if(listening_list[i].eventno!=0)
      event_subscribe_off(listening_list[i].eventno);
}

int initialization()
{
  static int count=0;
  //each process call the function only once.
  if(count>0)
    return 0;
  shm_lock=semget(SHM_SEM,0,0);
  if(shm_lock==-1)
    printf("sem: %d\t%s\n",errno,strerror(errno));
  shm_id=shmget(SHM_KEY,0,SHM_R|SHM_W);
  if(shm_id==-1)
    printf("shm_id: %d\t%s\n",errno,strerror(errno));
  shm_addr=shmat(shm_id,0,0);
  if(shm_addr==NULL)
    printf("shmat: %d\t%s\n",errno,strerror(errno));
  msgq_id=msgget(MSG_KEY,0);
  if(msgq_id==-1)
    printf("msgq: %d\t%s\n",errno,strerror(errno));
  if(shm_lock==-1||shm_id==-1||msgq_id==-1||shm_addr==NULL)
    return -1;
  count++;
  sigemptyset(&sigsets);
  sigaddset(&sigsets,SIGUSR1);
  return 0;   
}

int setup_listener(int eventno,event_handler * handler,int type)
{
  int i,e,offset=0,free;
  unsigned int k;
  struct sigaction sigact;
  sigact.sa_handler=async_handler;
  sigact.sa_mask=sigsets;
  sigact.sa_flags=0;
  //check if the process has registered.
  for(i=0;i<MAX_EVENT;i++)
    if(listening_list[i].eventno==eventno)
      return -1; 
  //find a empty slot in local listener array.
  for(free=0;free<MAX_EVENT;free++)
    if(listening_list[free].eventno==0)
      break;
  //create a event description structure in the shared memory.
  semop(shm_lock,lock,1);
  e=add_event(eventno,shm_addr);
  semop(shm_lock,unlock,1);
  if(e==-1)
    return -1;
  listening_list[free].eventno=eventno;
  listening_list[free].addr=shm_addr+sizeof(int)+e*SIZE_OF_MSGQUEUE;
  listening_list[free].msg_q_addr=GET_MSGQUEUE_INIT_ADDR(listening_list[free].addr);

  semop(shm_lock,lock,1);
  if(GET_NO_LISTENER(listening_list[free].addr)>=MAX_NO_LISTENER)
    {
      listening_list[free].eventno=0;
      semop(shm_lock,unlock,1);
      return -1;
    }
  //update the number of listener in the shared memory.
  GET_NO_LISTENER(listening_list[free].addr)=GET_NO_LISTENER(listening_list[free].addr)+1;
  //find a free slot in the shared memory.
  for(k=1;k<=256;k=k*2)
      {
	if((k&GET_LISTENER_NODE(listening_list[free].addr))==0)
	  {
	    //adding pid to the shared memory
	    GET_LISTENER_NODE(listening_list[free].addr)=k|GET_LISTENER_NODE(listening_list[free].addr);
	    break;
	  }
	else 
	  offset++;
      }
  GET_LISTENER(listening_list[free].addr,offset)=getpid();
  listening_list[free].private_q_start=GET_MSGQUEUE_HEAD(listening_list[free].addr);
  listening_list[free].position_in_list=k;
  listening_list[free].handler=handler;
  listening_list[free].type=type;
  listen_counter++;
  sigaction(SIGUSR1,&sigact,NULL);
  semop(shm_lock,unlock,1);
  return 0;
}

int search_event(int eventno,void *addr)
{
  int current_pos=*((int*)addr),i=0;
  while(current_pos>i)
    if(GET_EVENTNO(addr+sizeof(int)+i*SIZE_OF_MSGQUEUE)==eventno)
      return i;
    else 
      i++;
  return -1;
}

int add_event(int eventno,void *addr)
{
  int event_position=search_event(eventno,addr);
  if(event_position==-1)
    //no such event has been registered.
    {
      int current_pos=*((int*)addr);
      void *writing_position=addr+sizeof(int)+current_pos*SIZE_OF_MSGQUEUE;
      //update the head of shared memory.
      *((int*)addr)=current_pos+1;
      //creating a new event queue.
      GET_EVENTNO(writing_position)=eventno;
      //initialise the number of senders.
      GET_SENDER(writing_position)=1;
      GET_NO_LISTENER(writing_position)=0;
      //initialise the head and tail of the queue
      GET_MSGQUEUE_HEAD(writing_position)=0;
      GET_MSGQUEUE_TAIL(writing_position)=0;
      GET_SENDER_NODE(writing_position)=0;
      GET_LISTENER_NODE(writing_position)=0;
      return current_pos;
    }
  else
    {
      GET_SENDER(addr+sizeof(int)+event_position*SIZE_OF_MSGQUEUE)=GET_SENDER(addr+sizeof(int)+event_position*SIZE_OF_MSGQUEUE)+1;
      return event_position;
    }
}

int event_producer(int eventno)
{
  int i,free,tmp_offset,offset=0,k;
  if(send_counter>MAX_EVENT)
    return -1;
  if(initialization()==-1)
    return -1;
  //check if the process is already a producer of this event.
  for(i=0;i<MAX_EVENT;i++)
    if(sending_list[i].eventno==eventno)
      return -1; 
  for(free=0;free<MAX_EVENT;free++)
    if(sending_list[free].eventno==0)
      break;
  //lock the shared memory.
  semop(shm_lock,lock,1);
  tmp_offset=add_event(eventno,shm_addr);
  semop(shm_lock,unlock,1);
  if(tmp_offset==-1)
    return -1;
  sending_list[free].addr=shm_addr+sizeof(int)+tmp_offset*SIZE_OF_MSGQUEUE;  
  sending_list[free].eventno=eventno;
  semop(shm_lock,lock,1);
  //test if the limit on the number of sender is reached.
  if(GET_SENDER(sending_list[free].addr)>=MAX_NO_SENDER)
    {
      sending_list[free].eventno=0;
      semop(shm_lock,unlock,1);
      return -1;
    }
  for(k=1;k<=256;k=k*2)
    {
      if((k&GET_SENDER_NODE(sending_list[free].addr))==0)
	{
	  GET_SENDER_NODE(sending_list[free].addr)=k|GET_SENDER_NODE(sending_list[free].addr);
	  break;
	}
      else 
	offset++;
    }
  GET_SENDER_PID(sending_list[free].addr,offset)=getpid();
  semop(shm_lock,unlock,1);
  sending_list[free].position_in_list=k;
  send_counter++;
  //automatically deregister when the process is terminated normally.
  atexit(auto_producer_off);
  return 0;
}

int event_producer_off(int eventno)
{
  int i;
  //find the event
  for(i=0;i<MAX_EVENT;i++)
    if(sending_list[i].eventno==eventno)
      break;
    else if(i==MAX_EVENT-1) return -1;
  semop(shm_lock,lock,1);
  GET_SENDER(sending_list[i].addr)=GET_SENDER(sending_list[i].addr)-1;
  //mark the slot occupied by this preocess in the sender list in the shared memory free,
  //so that other processes can use it.
  GET_SENDER_NODE(sending_list[i].addr)=~(sending_list[i].position_in_list)&GET_SENDER_NODE(sending_list[i].addr);
  semop(shm_lock,unlock,1);
  sending_list[i].eventno=0;
  send_counter--;
  return 0;
}

int send_event(int eventno,void *event,int sizeofevent)
{
  int i,j,c=0;
  unsigned int k=1;
  char head,tail;
  void *event_pos;
  struct msg_ m,useless;
  if(sizeofevent>MSG_LENGTH-sizeof(int))
    return -1;
  m.eventno=eventno;
  m.sizeofevent=sizeofevent;
  for(i=0;i<MAX_EVENT;i++)
      if(sending_list[i].eventno==eventno)
	break;
      else if(i==MAX_EVENT-1) return -1;
  //lock the shm.
  semop(shm_lock,lock,1);
  head=GET_MSGQUEUE_HEAD(sending_list[i].addr);
  tail=GET_MSGQUEUE_TAIL(sending_list[i].addr);
  if(tail==(head+1)%32)
    {//queue is full.
      semop(shm_lock,unlock,1);
      printf("Error,message queue is full\n");
      return -1;
    }
  else 
    {
      event_pos=GET_MSGQUEUE_INIT_ADDR(sending_list[i].addr)+head*MSG_LENGTH;
      bcopy(event,event_pos,sizeofevent);
      //initialise the no of listener for this particular event.
      NO_OF_PROCESSOR(event_pos)=GET_NO_LISTENER(sending_list[i].addr);
      //update the head pointer.
      head=(head+1)%32;
      GET_MSGQUEUE_HEAD(sending_list[i].addr)=head;
    }
  semop(shm_lock,unlock,1);
  for(k=1;k<=256;k=k*2)
    {
      if((k&GET_LISTENER_NODE(sending_list[i].addr))==k)
	{
	  m.pid=GET_LISTENER(sending_list[i].addr,c);
	  msgsnd(msgq_id,&m,sizeof(struct msg_)-sizeof(long),0);
	  if(kill(GET_LISTENER(sending_list[i].addr,c),SIGUSR1)==-1)
	    printf("error:%d\t%s\n",errno,strerror(errno));
	}
      c++;
    }
  return 0;
}

int event_subscribe(int eventno)
{
  sigset_t newset;
  struct sigaction act;
  sigemptyset(&newset);
  act.sa_handler=SIG_IGN;
  act.sa_mask=newset;
  act.sa_flags=0;
  sigaction(SIGALRM,&act,NULL);
  if(listen_counter>=MAX_EVENT)
    return -1;
  if(initialization()==-1)
    return -1;
  if(setup_listener(eventno,NULL,SYNC)==-1)
    return -1;
  atexit(auto_subscribe_off);
  return 0;
}

int event_subscribe_off(int eventno)
{
 int i;
  //find the event
  for(i=0;i<MAX_EVENT;i++)
    if(listening_list[i].eventno==eventno)
      break;
    else if(i==MAX_EVENT-1) return -1;
  semop(shm_lock,lock,1);
  GET_NO_LISTENER(listening_list[i].addr)=GET_NO_LISTENER(listening_list[i].addr)-1;
  //mark the slot occupied by this preocess in the listener list in the shared memory free,
  //so that other processes can use it.
  GET_LISTENER_NODE(listening_list[i].addr)=~(listening_list[i].position_in_list)&GET_LISTENER_NODE(listening_list[i].addr);
  semop(shm_lock,unlock,1);
  listening_list[i].eventno=0;
  listen_counter--;
  return 0;
}



int event_receive(int eventno, void *event, int *sizeofevent,struct timeval *timeout)
{
  int i,status;
  pid_t pid=getpid();
  sigset_t set;
  sigemptyset(&set);
  struct msg_ m;
  for(i=0;i<MAX_EVENT;i++)
    if(listening_list[i].eventno==eventno)
      break;
    else if(i==MAX_EVENT-1) return -1;
  semop(shm_lock,lock,1);
  while(1)
    if(listening_list[i].private_q_start!=GET_MSGQUEUE_HEAD(listening_list[i].addr))
      {
	status=_read(i,event,*sizeofevent);
	break;
      }
    else 
      {
	alarm(timeout->tv_sec);
	sigprocmask(SIG_BLOCK,&sigsets,NULL);
	semop(shm_lock,unlock,1);
	//there is a time window here. If the signal arrives during the time window between  
	//"semop(shm_lock,unlock,1);" and "sigsuspend(&sigmask);" then the process will "miss" it.
	//To avoid this, I block the signal SIGUSR1 when the shared memory is still locked by this process.
	//Since the shared memory is locked, no signal will be sent.
	
	//unblock SIGUSR1 and put the process into sleep by using sigsuspend().
	sigsuspend(&set);
	semop(shm_lock,lock,1);
      }
  sigprocmask(SIG_UNBLOCK,&sigsets,NULL);
  semop(shm_lock,unlock,1);
  return status;
}
       
int a_event_subscribe(int eventno, event_handler * handler)
{
  if(listen_counter>=MAX_EVENT)
    return -1;
  if(initialization()==-1)
    return -1;
  if(setup_listener(eventno,handler,ASYNC)==-1)
    return -1;
  atexit(auto_subscribe_off);
  return 0;
}  


int get_producer(int event_no, int *PIDS)
{
  void *addr;
  int i,count=0,offset=0;
  unsigned int k;
  if(initialization()==-1)
    return -1;
  i=search_event(event_no,shm_addr);
  if(i==-1)
    return -1;
  addr=shm_addr+sizeof(int)+i*SIZE_OF_MSGQUEUE;
  semop(shm_lock,lock,1);
  for(k=1;k<=256;k=k*2)
    {
      if((k&GET_SENDER_NODE(addr))==k)
	PIDS[count++]=GET_SENDER_PID(addr,offset);
	offset++;
    }
  semop(shm_lock,unlock,1);
  return 0;
}

int get_subscribers(int event_no, int *PIDS)
{
  void *addr;
  int i,count=0,offset=0;
  unsigned int k;
  if(initialization()==-1)
    return -1;
  i=search_event(event_no,shm_addr);
  if(i==-1)
    return -1;
  addr=shm_addr+sizeof(int)+i*SIZE_OF_MSGQUEUE;
  semop(shm_lock,lock,1);
  for(k=1;k<=256;k=k*2)
    {
      if((k&GET_LISTENER_NODE(addr))==k)
	PIDS[count++]=GET_LISTENER(addr,offset);
	offset++;
    }
  semop(shm_lock,unlock,1);
  return 0;
}
