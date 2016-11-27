#include "c.h"


struct list {
  struct list *prev,*next;
  pid_t pid;
};

struct event_node {
  int eventno;
  void *queue_addr;
  int offset;
  int no_of_sender,no_of_listener;
  struct list *listener;
  struct event_node *next;
};

//the list of all registered events.
struct event_node *event_list=NULL;
//the address of the shared memory.
void *shm_addr=NULL;

struct event_node *search_event(int eventno,struct event_node *head)
{
  while(1)
    {
      if(head==NULL)
	return NULL;
      else if(head->eventno==eventno)
	return head;
      else head=head->next;
    }
}

struct event_node *add_event(int eventno,struct event_node *head)
{
  struct event_node *node=search_event(eventno,head);
  //no such a event has been registered.
  if(node==NULL)
    {
      node=(struct event_node*)malloc(sizeof(struct event_node));
      node->offset=GET_SHM_OFFSET(shm_addr);
      if(node->offset>=64)
	{
	  free(node);
	  return NULL; //can not add new type of event;
	}
      //update the shm offset.
      GET_SHM_OFFSET(shm_addr)=node->offset+1;
      //initialise the new queue.
      node->queue_addr=shm_addr+sizeof(int)+node->offset*SIZE_OF_MSGQUEUE;
      GET_MSGQUEUE_HEAD(node->queue_addr)=0;
      GET_MSGQUEUE_TAIL(node->queue_addr)=0;
      GET_NO_OF_LISTENER(node->queue_addr)=0;
      node->eventno=eventno;
      node->no_of_sender=0;
      node->no_of_listener=0;
      node->listener=NULL;
      node->next=head;
      event_list=node;
    }
  return node;
}

struct list* search_pid(pid_t pid,struct list *node)
{
  while(1)
    {  
      if(node==NULL)
	return NULL;
      if(node->pid==pid)
	return node;
      else node=node->next;
    }
}
  
int add_pid_to_event(pid_t pid,struct event_node *node)
{
  struct list *tmp=NULL;
  tmp=search_pid(pid,node->listener);
      if(tmp==NULL)
	{
	  tmp=(struct list*)malloc(sizeof(struct list));
	  tmp->pid=pid;
	  tmp->prev=NULL;
	  tmp->next=node->listener;
	  node->listener=tmp;
	  return 0;
	}
      else return -1; //the process has already registered.
}

int main(void)
{

  int shm_id,server_id,client_id,feedback_id,shm_lock;
  struct reg_request buf;
  struct reg_reply reply;
  struct list *tmp_listener=NULL;
  struct event_node *node=NULL;
  //set up the shared memory and the message queues.
  shm_id=shmget(IPC_PRIVATE,SHM_SIZE,IPC_CREAT|SHM_ALL_RW);
  server_id=msgget(SERVER_KEY,IPC_CREAT|IPC_EXCL|MSG_ALL_RW);
  client_id=msgget(CLIENT_KEY,IPC_CREAT|IPC_EXCL|MSG_ALL_RW);
  while(msgrcv(server_id,&buf,sizeof(struct reg_request),0,0)!=-1)
    {
      switch (buf.type)
	{
	case REG_SENDER:
	  node=add_event(buf.eventno,event_list);
	  if(node==NULL)      //error. can not add new type of event.
	    {
	      reply.pid=buf.pid;
	      reply.shm_id=-1;
	      reply.offset=-1;
	    }
	  else 
	    {
	      reply.pid=buf.pid;
	      reply.shm_id=shm_id;
	      reply.offset=node->offset;
	      node->no_of_sender=node->no_of_sender+1;
	    }
	  msgsnd(client_id,&reply,sizeof(struct reg_reply),0);
	  break;
	case REG_LISTENER:
	  node=search_event(buf.eventno,event_list);
	  reply.pid=buf.pid;
	  if(node==NULL)     //error. no producer.
	    {
	      reply.shm_id=-1;
	      reply.offset=-1;
	    }
	  else
	    {
	      add_pid_to_event(buf.pid,node);
	      node->no_of_listener=node->no_of_listener+1;
	      GET_NO_OF_LISTENER(node->queue_addr)=node->no_of_listener;
	      reply.shm_id=shm_id;
	      reply.offset=node->offset;
	    }
	  msgsnd(client_id,&reply,sizeof(struct reg_reply),0);
	  break;
	case DEREG_SENDER:
	  node=search_event(buf.eventno,event_list);
	  if(node==NULL)
	    break;
	  else node->no_of_sender=node->no_of_sender-1;
	  break;
	case DEREG_LISTENER:
	  node=search_event(buf.eventno,event_list);
	  if(node==NULL)
	    break;
	  else
	    {
	      node->no_of_listener=node->no_of_listener-1;
	      tmp_listener=node->listener;
	      while(tmp_listener!=NULL)
		{
		  if(tmp_listener->pid==buf.pid)
		    {
		      GET_NO_OF_LISTENER(node->queue_addr)=GET_NO_OF_LISTENER(shm_addr)-1;
		      tmp_listener->prev->next=tmp_listener->next;
		      tmp_listener->next->prev=tmp_listener->prev;
		      free(tmp_listener);
		      break;
		    }
		  else tmp_listener=tmp_listener->next;
		}
	    }
	  break;
	case SEND:
	    break;
	}
    }




	      
}
