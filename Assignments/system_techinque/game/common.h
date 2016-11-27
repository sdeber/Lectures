#include <string.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>

#define CREATE_GAME 10
#define LIST 11
#define JOIN_GAME 12
#define END 13
//the struct used to send request to the server.
//since the byte orders may be different, I used the type char for
// members of the struct.   
struct request
{
  char request_type,game_id;
  unsigned short port;
  char username[20];
};

struct reply
{
  char game_id;
  unsigned short port;
  unsigned long addr;
  char username[20];
};

struct game_descriptor
{
  char game_id,status;
  char player1[20],player2[20];
  char winner[20];
  unsigned long creator_addr,creator_port;
  unsigned short p_addr,p_port;
  time_t start,end;
};

