#include "common.h"
#include "LGame.h"
#define WAITING 1
#define PLAYING 2
#define ENDED   3
#define MAX 100
 
int game_id=0;
struct game_descriptor gd[MAX];
int reply_to(int sockid,int game_id,unsigned long creator_addr,unsigned short creator_port)
{
  struct reply r;
  r.game_id=game_id;
  r.addr=creator_addr;
  r.port=creator_port;
  if(write(sockid,&r,sizeof(r))==-1)
    {
      perror("Can not reply to clients\n");
      return -1;
    }
  return 0;
}

int main(int argc, char** argv)
{
  int sockid,sockid_new,i;
  unsigned int size,nbytes;
  struct request r;
  struct reply reply_to_client;
  struct game_descriptor useless;
  struct sockaddr_in myaddr,client_addr;
  size=sizeof(struct sockaddr_in);
  bzero(&myaddr,size);
  useless.game_id=-1;
  myaddr.sin_family=AF_INET;
  //you can specify a particular port to use, or specify both ip address and port.
  //syntax: a.out 1134 or a.out 127.0.0.1 1145
  if(argc==2)
    myaddr.sin_port=htons(atoi(argv[1]));
  else if(argc==3)
    {
      myaddr.sin_addr.s_addr=inet_addr(argv[1]);
      myaddr.sin_port=htons(atoi(argv[2]));
    }
  else myaddr.sin_port=htons(1131);
  sockid=socket(AF_INET,SOCK_STREAM,0);
  if(sockid==-1)
    printf("Error, Can not open socket\n");
  if(bind(sockid,(struct sockaddr*)&myaddr,sizeof(myaddr))==-1)
    printf("Error:%d\t%s\n",errno,strerror(errno));
  listen(sockid,20);
  printf("My addr: %s\tPort:%d\n",inet_ntoa(myaddr.sin_addr),ntohs(myaddr.sin_port));
  while(1)
    {
      bzero(&client_addr,size);
      sockid_new=accept(sockid,(struct sockaddr*)&client_addr,&size);
      if(sockid_new==-1)
	printf("Accepting Error:%d\t%s\n",errno,strerror(errno));
      else
	{
	  printf("Connection Accepted\n");
	  printf("Client addr: %s\tPort:%d\n",inet_ntoa(client_addr.sin_addr),ntohs(client_addr.sin_port));
	  nbytes=read(sockid_new,&r,sizeof(struct request));
	  printf("Request:%d\n",r.request_type);
	  if(nbytes!=sizeof(struct request))
	    printf("Error\n");
	  else
	    {
	      switch(r.request_type)
		{
		case CREATE_GAME:
		  printf("creating\n"); 
		  if(game_id>=MAX)
		    reply_to(sockid_new,-1,0,0);
		  else
		    {
		      gd[game_id].creator_addr=client_addr.sin_addr.s_addr;
		      gd[game_id].creator_port=r.port; //in network byte order.
		      gd[game_id].status=WAITING;
		      strncpy(gd[game_id].player1,r.username,20);
		      gd[game_id].game_id=game_id++;
		      reply_to(sockid_new,game_id-1,gd[game_id-1].creator_addr,gd[game_id-1].creator_port);
		    }
		  break;
		case LIST:
		  if(game_id==0)
		    write(sockid_new,&useless,sizeof(struct game_descriptor));
		  else
		    {
		      struct game_descriptor ntmp;
		      for(i=0;i<game_id;i++)
			{
			  ntmp=gd[i];
			  ntmp.start=htonl(gd[i].start);
			  ntmp.end=htonl(gd[i].end);
			  write(sockid_new,&ntmp,sizeof(struct game_descriptor));
			}
		    }
		  break;
		case JOIN_GAME:
		  //if the game_id is -1 in the request, then we "randomly" choose one.
		  //else we try to find the specific game. if it doesn't exist, a error
		  //message is sent.
		  if(r.game_id<0)
		    {
		      for(i=0;i<game_id;i++)
			if(gd[i].status==WAITING)
			  {
			    gd[i].status=PLAYING;
			    time(&(gd[i].start));
			    strncpy(gd[i].player2,r.username,20);
			    gd[i].p_addr=client_addr.sin_addr.s_addr;
			    gd[i].p_port=client_addr.sin_port;
			    reply_to(sockid_new,gd[i].game_id,gd[i].creator_addr,gd[i].creator_port);
			    break;
			  }
		      reply_to(sockid_new,-1,0,0);
		    }
		  else if(r.game_id<game_id)
		    {
		      if(gd[r.game_id].status==WAITING)
			{   
			  gd[r.game_id].status=PLAYING;
			  time(&(gd[r.game_id].start));
			  strncpy(gd[r.game_id].player2,r.username,20);
			  gd[r.game_id].p_addr=client_addr.sin_addr.s_addr;
			  gd[r.game_id].p_port=r.port; //already in netwrok byte order
			  reply_to(sockid_new,gd[r.game_id].game_id,gd[r.game_id].creator_addr,gd[r.game_id].creator_port);
			  break;
			}
		    }
		  else reply_to(sockid_new,-1,0,0);
		  break;
		case END:
		  // The loser will connect to the server and update the game status.
		  if(gd[r.game_id].status==ENDED)
		    break;
		  gd[r.game_id].status=ENDED;
		  if(bcmp(gd[r.game_id].player1,r.username,20*sizeof(char))==0)
		    strncpy(gd[r.game_id].winner,gd[r.game_id].player2,20);
		  else strncpy(gd[r.game_id].winner,gd[r.game_id].player1,20);
		  gd[r.game_id].end=time(NULL);
		  break;
		default:
		  printf("Error, default.\n");
		}
	    }
	}
      close(sockid_new);
    }
}
	
