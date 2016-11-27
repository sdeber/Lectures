#include "common.h"
#include "LGame.c"
char username[20];

char menu()
{
  char c;
  printf("Print game list from the server.(press p)\n");
  printf("Create a new game.(press c)\n");
  printf("Join a game.(press j)\n"); 
  printf("quit.(press q)\n");
  printf("Enter your choice:");
  c=getchar();
  return c;
}

int send_to_server(struct sockaddr *server,void *content,int len,struct reply *reply_from_server)
{
  int to_server=socket(AF_INET,SOCK_STREAM,0);
  if(connect(to_server,server,sizeof(struct sockaddr_in))==-1)
    {
      printf("Error,Can't connect to the server: %s.\n",strerror(errno));
      return -1;
    }
  if(send(to_server,content,len,0)==-1)
    {
      printf("Error: %d\t%s\n",errno,strerror(errno));
      return -1;
    }
  if(reply_from_server!=NULL)
    if(read(to_server,reply_from_server,sizeof(struct reply))==-1)
      {
	printf("Error: %d\t%s\n",errno,strerror(errno));
	return -1;
      }
  close(to_server);
  return 0;
}

void printlist(struct sockaddr *server,struct game_descriptor *list)
{
  int nbytes,to_server,status;
  struct request r;
  struct game_descriptor gd;
  r.request_type=LIST;
  to_server=socket(AF_INET,SOCK_STREAM,0);
  if(connect(to_server,server,sizeof(struct sockaddr_in))==-1)
    {
      printf("Error,Can't connect to the server: %s.\n",strerror(errno));
      return;
    }
  if(send(to_server,&r,sizeof(struct request),0)==-1)
    {
      printf("Error: %d\t%s\n",errno,strerror(errno));
      return;
    }
  while(1)
    {
      status=read(to_server,&gd,sizeof(struct game_descriptor));
      if(status==-1)
	{
	  printf("Error: %d\t%s\n",errno,strerror(errno));
	  return;
	}
      if(status==0)
	break;
      printf("Game ID: %d\tStatus: %d\tPlayer1: %s\t Player2: %s\n",gd.game_id,gd.player1,gd.player2);
    }    
}
int play(int player_no,struct sockaddr *server,struct reply *reply_from_server)
{
  int sockid,status,giveup=0;
  struct configuration tmp,*new=NULL;
  struct request r;
  sockid=socket(AF_INET,SOCK_STREAM,0);
  r.request_type=END;
  r.game_id=reply_from_server->game_id;
  if(player_no==1)
    {
      int s;
      unsigned int size=sizeof(struct sockaddr_in);
      struct sockaddr_in client;
      s=socket(AF_INET,SOCK_STREAM,0);
      if(bind(s,(struct sockaddr*)&reply_from_server->creator,sizeof(struct sockaddr))==-1)
	{
	  printf("Error when creating game. %s\n",strerror(errno));
	  return -1;
	}
      listen(s,1);
      sockid=accept(s,(struct sockaddr*)&client,&size);
      close(s);
      new=newGameConfiguration();
      //user may give up here.
      if(setConfiguration(new)==0)
	{
	  if(GameMenu(player_no)!=-1)
	    {
	      new=getConfiguration();
	      if(send(sockid,new,sizeof(struct configuration),0)==-1)
		perror("sending error\n");
	    }
	  else giveup=1;
	}
      else 
	{
	  close(sockid);
	  return -1;
	}
    }
  else if(connect(sockid,(struct sockaddr*)&(reply_from_server->creator),sizeof(struct sockaddr))==-1)
    {
      printf("Error when connecting to the game creator: %s\n",strerror(errno));
      close(sockid);
      return -1;
    }
  while(giveup==0)
    {
      status=read(sockid,&tmp,sizeof(struct configuration));
      if(status==-1)
	{
	  close(sockid);
	  perror("Receiving Error\n");
	  return -1;
	}
      else if(status==0)
	//the other guy gave up.
	{
	  close(sockid);
	  return 0;
	}
      if(setConfiguration(&tmp)==0)
	{
	  if(GameMenu(player_no)!=-1)
	    {
	      new=getConfiguration();
	      if(write(sockid,new,sizeof(struct configuration))==-1)
		{
		  close(sockid);
		  perror("Sending Error\n");
		  return -1;
		}      
	    }
	  else giveup=1;
	}
    }
  if(giveup==1)
    {
      close(sockid);
      strncpy(r.username,username,20);
      send_to_server(server,&r,sizeof(struct request),NULL);
      printf("Finished\n");
    }
  return 0;
}

int create_game(struct sockaddr *server)
{
  int s,local;
  struct request r;
  struct sockaddr_in myaddr,client;
  struct configuration *initial,*new,tmp;
  struct reply reply_from_server,tmp_reply;
  int player_no=1;
  unsigned int size=sizeof(struct sockaddr_in);
  bzero(&myaddr,size);
  bzero(&client,size);
  myaddr.sin_family=AF_INET;
  s=socket(AF_INET,SOCK_STREAM,0);
  r.request_type=CREATE_GAME;
  r.creator=myaddr;
  strncpy(r.username,username,20);
  if(send_to_server(server,&r,sizeof(struct request),&tmp_reply)==-1)
    return -1;
  /*
  if(bind(s,(struct sockaddr*)&tmp_reply.creator,sizeof(struct sockaddr))==-1)
    {
      printf("Error when creating game. %s\n",strerror(errno));
      return -1;
    }
  listen(s,5);
  local=accept(s,(struct sockaddr*)&client,&size);
  if(local==-1)
    {
      printf("Error: %d\t%s\n",errno,strerror(errno));
      return -1;
    }
  initial=newGameConfiguration();
  if(setConfiguration(initial)==0)
    {
      int read_status;
      while(1)
	if(GameMenu(player_no)!=-1)
	  {
	    new=getConfiguration();
	    if(send(local,new,sizeof(struct configuration),0)==-1)
	      perror("sending error\n");
	    printf("sent\n");
	    read_status=read(local,&tmp,sizeof(struct configuration));
	    if(read_status==-1)
	      perror("Reading error\n");
	    else if(read_status==0)
	      break;
	    printf("received\n");
	    if(setConfiguration(&tmp)!=0)
	      return 0;
	  }
	else 
	  {
	    //send the result.
	    r.request_type=END;
	    r.game_id=tmp_reply.game_id;
	    strncpy(r.username,username,20);
	    send_to_server(server,&r,sizeof(struct request),NULL);
	    break;
	  }
    }
    close(local);*/
  play(1,server,&tmp_reply);
  return 0;
}

int join_game(struct sockaddr *server)
{
  struct request r;
  struct reply reply_from_server;
  int game_id;
  r.request_type=JOIN_GAME;
  r.game_id=-1;
  if(send_to_server(server,&r,sizeof(struct request),&reply_from_server)==-1)
    return -1;
  else if(reply_from_server.game_id==-1)
    {
      printf("No game available\n");
      return -1;
    }
  play(2,server,&reply_from_server);
  return 0;
}
/*
int join_game_random(struct sockaddr *server)
{
  struct request r;
  struct game_descriptor g;
  int creator_sock,status,player_no=2;
  struct sockaddr_in local;
  struct configuration tmp,*new;
  struct reply reply_from_server;
  r.request_type=JOIN_GAME;
  r.game_id=-1;
  creator_sock=socket(AF_INET,SOCK_STREAM,0);
  if(send_to_server(server,&r,sizeof(struct request),&reply_from_server)==-1)
    return -1;
  else if(reply_from_server.game_id==-1)
    {
      printf("No game available\n");
      return -1;
    }
  if(connect(creator_sock,(struct sockaddr*)&(reply_from_server.creator),sizeof(struct sockaddr))==-1)
    {
      printf("Error when connecting to the game creator: %s\n",strerror(errno));
      return -1;
    }
  while(1)
    {printf("in loop\n");
      read(creator_sock,&tmp,sizeof(struct configuration));
      if(setConfiguration(&tmp)==0)
	{
	  if(GameMenu(player_no)!=-1)
	    {
	      new=getConfiguration();
	      if(write(creator_sock,new,sizeof(struct configuration))==-1)
		{
		  perror("Sending Error\n");
		  return -1;
		}
	      status=read(creator_sock,&tmp,sizeof(struct configuration));
	      if(status==-1)
		{
		  perror("Receiving Error\n");
		  return -1;
		}
	      else if(status==0)
		//the other guy gave up.
		break;
	      if(setConfiguration(&tmp)!=0)
		return -1;
	    }
	  else 
	    {
	      //tell the other player, I quit.
	      close(creator_sock);
	      r.request_type=END;
	      r.game_id=reply_from_server.game_id;
	      bcopy(reply_from_server.username,r.username,20*sizeof(char));
	      send_to_server(server,&r,sizeof(struct request),NULL);
	      printf("Finished\n");
	      return 0;
	    }
	}
      else
	{
	  printf("Error when playing\n");
	  return -1;
	}
    }
}
*/ 
int join_game_random(struct sockaddr *server)
{
  struct request r;
  struct reply reply_from_server;
  int game_id;
  r.request_type=JOIN_GAME;
  r.game_id=-1;
  if(send_to_server(server,&r,sizeof(struct request),&reply_from_server)==-1)
    return -1;
  else if(reply_from_server.game_id==-1)
    {
      printf("No game available\n");
      return -1;
    }
  play(2,server,&reply_from_server);
  return 0;
}
int main(int argc,char** argv)
{
  char choice='\0';
  struct sockaddr_in server;
  bzero(&server,sizeof(server));
  server.sin_family=AF_INET;
  if(argc==3)
    {
      server.sin_addr.s_addr=inet_addr(argv[1]);
      server.sin_port=htons(atoi(argv[2]));
    }
  else if(argc==1)
    {
      server.sin_port=htons(1131);
      server.sin_addr.s_addr=inet_addr("127.0.0.1");
    }
  else {
    printf("Wrong number of arguments\n");
    return 0;
  }
  printf("Enter a username(less than 19 characters):");
  fgets(username,19,stdin);
  while(choice!='q')
    {
      choice=menu();
      switch(choice)
	{
	case 'p':
	  //printlist();
	  break;
	case 'c':
	  create_game((struct sockaddr*)&server);
	  break;
	case 'r':
	  join_game_random((struct sockaddr*)&server);
	  break;
	case 'j':
	  join_game((struct sockaddr*)&server);
	default:
	  break;
	}
    }
  printf("Ended\n");
  return 0;
}
