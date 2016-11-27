#include "common.h"
#include "LGame.c"
char username[20];
struct sockaddr_in server;
struct reply reply_from_server;
char menu()
{
  char c;
  printf("\nPrint game list from the server.(press p)\n");
  printf("Create a new game.(press c)\n");
  printf("Join a game.(press j)\n");
  printf("Join a game randomly.(press r)\n"); 
  printf("quit.(press q)\n");
  printf("Enter your choice:");
  c=getchar();
  //This is silly!!!
  if(c=='\n')
    c=getchar();
  return c;
}

int send_to_server(struct sockaddr *server,void *content,int len,struct reply *reply_from_server)
{
  int to_server=socket(AF_INET,SOCK_STREAM,0);
  int nbytes;
  if(connect(to_server,server,sizeof(struct sockaddr_in))==-1)
    {
      printf("Error,Can't connect to the server: %s.\n",strerror(errno));
      return -1;
    }
  nbytes=send(to_server,content,len,0);
  if(nbytes==-1)
    {
      printf("Error: %d\t%s\n",errno,strerror(errno));
      close(to_server);
      return -1;
    }
  if(nbytes<len)
    printf("Requested:%d\tAcctual:%d\n",len,nbytes);
  if(reply_from_server!=NULL)
    if((nbytes=recv(to_server,reply_from_server,sizeof(struct reply),0))==-1)
      {
	printf("Error: %d\t%s\tsize error\n",errno,strerror(errno));
	close(to_server);
	return -1;
      }
  close(to_server);
  return 0;
}
void cleanup(int sig)
{
  struct request r;
  r.request_type=END;
  r.game_id=reply_from_server.game_id;
  send_to_server((struct sockaddr*)&server,&r,sizeof(r),NULL);
  signal(SIGINT,SIG_DFL);
  exit(0);
}
void printlist(struct sockaddr *server)
{
  int nbytes,to_server,status;
  struct request r;
  struct game_descriptor gd;
  time_t start,end;
  r.request_type=LIST;
  to_server=socket(AF_INET,SOCK_STREAM,0);
  if(connect(to_server,server,sizeof(struct sockaddr_in))==-1)
    {
      printf("Error,Can't connect to the server: %s.\n",strerror(errno));
      return;
    }
  if(write(to_server,&r,sizeof(struct request))==-1)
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
      if(gd.game_id==-1)
	{
	  printf("No game\n");
	  return;
	}
      start=ntohl(gd.start);
      end=ntohl(gd.end);
      printf("Game ID: %d\tStatus: %d\tPlayer1: %s\t Player2: %s\n",gd.game_id,gd.status,gd.player1,gd.player2);
      printf("Starting Time:%sEnding Time:%sWinner:%s\n",ctime(&start),ctime(&end),gd.winner);
    }    
}

int play(int player_no,struct sockaddr *server,struct reply *reply_from_server)
{
  int sockid,status,giveup=0;
  struct configuration tmp,*new=NULL;
  struct request r;
  struct sockaddr_in remote;
  bzero(&remote,sizeof(remote));
  remote.sin_family=AF_INET;
  remote.sin_port=reply_from_server->port;
  sockid=socket(AF_INET,SOCK_STREAM,0);
  r.request_type=END;
  r.game_id=reply_from_server->game_id;
  if(player_no==1)
    {
      int s;
      unsigned int size=sizeof(struct sockaddr_in);
      struct sockaddr_in client;
      s=socket(AF_INET,SOCK_STREAM,0);
      if(bind(s,(struct sockaddr*)&remote,sizeof(struct sockaddr))==-1)
	{
	  printf("Error when creating game. %s\n",strerror(errno));
	  return -1;
	}
      listen(s,1);
      printf("Listening on port:%d\n",reply_from_server->port);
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
		{
		  perror("sending error");
		  return -1;
		}
	    }
	  else giveup=1;
	}
      else 
	{
	  close(sockid);
	  return -1;
	}
    }
  else {
    remote.sin_addr.s_addr=reply_from_server->addr;
    if(connect(sockid,(struct sockaddr*)&remote,sizeof(struct sockaddr))==-1)
    {
      printf("Error when connecting to the game creator: %s\n",strerror(errno));
      close(sockid);
      return -1;
    }
  }
  while(giveup==0)
    {
      status=read(sockid,&tmp,sizeof(struct configuration));
      if(status==-1)
	{
	  close(sockid);
	  perror("Receiving Error");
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
  struct request r;
  char port_n[10],tmp;
  bzero(&reply_from_server,sizeof(struct reply));
  r.request_type=CREATE_GAME;
  printf("Enter the port number:");
  bzero(port_n,sizeof(char)*10);
  tmp=getchar();
  if(tmp!='\n')
    ungetc(tmp,stdin);
  fgets(port_n,10,stdin);
  if(port_n[0]=='\n')
    r.port=1134;
  else r.port=atoi(port_n);
  signal(SIGINT,cleanup);
  strncpy(r.username,username,20);
  if(send_to_server(server,&r,sizeof(struct request),&reply_from_server)==-1)
    return -1;
  play(1,server,&reply_from_server);
  return 0;
}

int join_game(struct sockaddr *server,int type)
{
  struct request r;
  int game_id;
  struct in_addr inaddr;
  char num[10];
  bzero(num,sizeof(char)*10);
  r.request_type=JOIN_GAME;
  strncpy(r.username,username,20);
  bzero(&reply_from_server,sizeof(struct reply));
  signal(SIGINT,cleanup);
  if(type==0)
    r.game_id=-1;
  else
    { char tmp;
      printf("Enter the game id that you want to join:");
      for(;tmp=='\n' || isalpha(tmp);tmp=getchar());
      ungetc(tmp,stdin); 
      fgets(num,10,stdin);
      r.game_id=atoi(num);
    }
  if(send_to_server(server,&r,sizeof(struct request),&reply_from_server)==-1)
    return -1;
  else if(reply_from_server.game_id==-1)
    {
      printf("No game available\n");
      return -1;
    }

  inaddr.s_addr=reply_from_server.addr;
  printf("Game:%d\tCreator port:%d\tIP:%s\n",reply_from_server.game_id,reply_from_server.port,inet_ntoa(inaddr));
  play(2,server,&reply_from_server);
  return 0;
}

int main(int argc,char** argv)
{
  char choice='\0';
  bzero(&server,sizeof(server));
  server.sin_family=AF_INET;
  //you either specify the server's ip address and port or enter nothing.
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
	  printlist((struct sockaddr*)&server);
	  break;
	case 'c':
	  create_game((struct sockaddr*)&server);
	  break;
	case 'r':
	  join_game((struct sockaddr*)&server,0);
	  break;
	case 'j':
	  join_game((struct sockaddr*)&server,1);
	default:
	  break;
	}
    }
  printf("Ended\n");
  return 0;
}
