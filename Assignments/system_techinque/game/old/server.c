#include "common.h"
#define WAITING 1
#define PLAYING 2
#define ENDED   3
#define MAX 100
struct game_descriptor gd[MAX];
int reply_to(int sockid,int game_id,struct sockaddr_in *addr)
{
  struct reply r;
  char n[4];
  //itoa(game_id,n,9);
  r.game_id=game_id;
  if(addr!=NULL)
    r.creator=*addr;
  if(write(sockid,&r,sizeof(r))==-1)
    {
      perror("Can not reply to clients\n");
      return -1;
    }
  return 0;
}

int main(int argc, char** argv)
{
  int game_id=0,sockid,sockid_new,i;
  unsigned int size,nbytes;
  struct request r;
  struct reply reply_to_client;
  struct game_descriptor useless;
  struct sockaddr_in myaddr,client_addr;
  size=sizeof(struct sockaddr_in);
  bzero(&myaddr,size);
  bzero(&client_addr,size);
  useless.game_id=-1;
  myaddr.sin_family=AF_INET;
  //myaddr.sin_addr.s_addr=inet_addr("127.0.0.1");
  if(argc!=1)
    myaddr.sin_port=htons(atoi(argv[1]));
  else 
    myaddr.sin_port=htons(1131);
  sockid=socket(AF_INET,SOCK_STREAM,0);
  if(sockid==-1)
    printf("Error, Can not open socket\n");
  if(bind(sockid,(struct sockaddr*)&myaddr,sizeof(myaddr))==-1)
    printf("Error:%d\t%s\n",errno,strerror(errno));
  listen(sockid,20);
  printf("My addr: %s\tPort:%d\n",inet_ntoa(myaddr.sin_addr),ntohs(myaddr.sin_port));
  while(1)
    {
      sockid_new=accept(sockid,(struct sockaddr*)&client_addr,&size);
      if(sockid_new==-1)
	printf("Accepting Error:%d\t%s\n",errno,strerror(errno));
      else
	{
	  printf("Connection Accepted\n");
	  printf("Client addr: %s\tPort:%d\n",inet_ntoa(client_addr.sin_addr),ntohs(client_addr.sin_port));
	  nbytes=read(sockid_new,&r,sizeof(struct request));
	  if(nbytes!=sizeof(struct request))
	    printf("Error\n");
	  else
	    {
	      switch(r.request_type)
		{
		case CREATE_GAME:
		  printf("creating\n"); //still buggy
		  if(game_id>=MAX)
		    reply_to(sockid_new,-1,NULL);
		  else
		    {
		      gd[game_id].creator=client_addr;
		      gd[game_id].status=WAITING;
		      strncpy(gd[game_id].player1,r.username,20);
		      gd[game_id].game_id=game_id++;
		      reply_to(sockid_new,game_id-1,&client_addr);
		    }
		  break;
		case LIST:
		  if(game_id==0)
		    write(sockid_new,&useless,sizeof(struct game_descriptor));
		  else
		    for(i=0;i<game_id;i++)
		      write(sockid_new,&(gd[i]),sizeof(struct game_descriptor));
		  break;
		case JOIN_GAME:
		  //if the game_id is -1 in the request, then we "randomly" choose one.
		  //else we try to find the specific game. if it doesn't exist, a error
		  //message is sent.
		  if(r.game_id==-1)
		    {
		      for(i=0;i<game_id;i++)
			if(gd[i].status==WAITING)
			  {
			    gd[i].status=PLAYING;
			    time(&(gd[i].start));
			    strncpy(gd[i].player2,r.username,20);
			    gd[i].p=r.creator;
			    reply_to(sockid_new,gd[i].game_id,&(gd[i].creator));
			    break;
			  }
		      reply_to(sockid_new,-1,NULL);
		    }
		  else if(gd[r.game_id].status==WAITING)
		    {   
		      gd[r.game_id].status=PLAYING;
		      time(&(gd[r.game_id].start));
		      strncpy(gd[r.game_id].player2,r.username,20);
		      gd[r.game_id].p=r.creator;
		      reply_to(sockid_new,gd[i].game_id,&(gd[i].creator));
		    }
		  else reply_to(sockid_new,-1,NULL);
		  break;
		case END:
		  // The loser will connect to the server and update the game status.
		  gd[r.game_id].status=ENDED;
		  if(bcmp(gd[r.game_id].player1,r.username,20*sizeof(char))==0)
		    gd[r.game_id].winner=gd[r.game_id].player2;
		  else gd[r.game_id].winner=gd[r.game_id].player1;
		  time(&(gd[r.game_id].end));
		  break;
		}
	    }
	}
      close(sockid_new);
    }
}
	
