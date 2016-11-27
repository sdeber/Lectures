#include <string.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>


#define CREATE_GAME 10
#define LIST 11
#define JOIN_GAME 12
#define END 13
//the struct used to send request to the server.  
struct request
{
  int request_type;
  struct sockaddr_in creator;
  char username[20];
  int game_id;
};

struct reply
{
  int game_id;
  struct sockaddr_in creator;
  char username[20];
};

struct game_descriptor
{
  int game_id;
  char player1[20],player2[20];
  char *winner;
  struct sockaddr_in creator,p;
  int status;
  time_t start,end;
};
