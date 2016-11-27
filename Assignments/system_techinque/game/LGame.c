#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "LGame.h"


char Player1[4][2];
char Player2[4][2];
char Player1Orientation[3];
char Player2Orientation[3];
char Player1Pos[3];
char Player2Pos[3];
int temp[4][2];
char neutral1[2];
char neutral2[2];
char neutral1Pos[3];
char neutral2Pos[3];
char tempneutral1[2];
char tempneutral2[2];

int searchPlayer1(int x,int y)
{
    int i;
    for (i=0;i<4;i++)
	if ((Player1[i][0]==x) && (Player1[i][1]==y))
		return 1;
    return 0;
}

int searchPlayer2(int x,int y)
{
    int i;
    for (i=0;i<4;i++)
	if ((Player2[i][0]==x) && (Player2[i][1]==y))
		return 1;
    return 0;
}

int searchTemp(int x, int y)
{
    int i;
    for (i=0;i<4;i++)
	if ((temp[i][0]==x) && (temp[i][1]==y))
		return 1;
    return 0;
}

void drawBoard(int k)
{
   int y;
   for (y=0;y<23;y++) putchar('\n');
   printf("        1 2 3 4\n");
   printf("        _______\n");
   for (y=0;y<4;y++)
   {
     char c='A'+y;
     int x;
     printf("     %c |",c);
     for (x=0;x<4;x++)
     {
         if (searchTemp(x,y))
             printf("#");
         else if ((tempneutral1[0]==x) && (tempneutral1[1]==y)) 
	     printf("X");
         else if ((tempneutral2[0]==x) && (tempneutral2[1]==y)) 
	     printf("Y");
         else if ((neutral1[0]==x) && (neutral1[1]==y) && (tempneutral1[0]==50))
	     printf("O");
         else if ((neutral2[0]==x) && (neutral2[1]==y) && (tempneutral2[0]==50))
	     printf("O");
         else if ((searchPlayer1(x,y)) && (k!=1))
             printf("1");
         else if ((searchPlayer2(x,y)) && (k!=2))
             printf("2");
         else
             printf(" ");
         if (x!=3) putchar(' ');
     }
     printf("| %c\n",c);
     if (y!=3)
        printf("       |       |\n");
   }
   printf("        -------\n");
   printf("        1 2 3 4\n");
}


void init()
{
  temp[0][0]=50;temp[0][1]=50;
  temp[1][0]=50;temp[1][1]=50;
  temp[2][0]=50;temp[2][1]=50;
  temp[3][0]=50;temp[3][1]=50;
  tempneutral1[0]=50; tempneutral1[1]=50;
  tempneutral2[0]=50; tempneutral2[1]=50;
}

void copyTempToPlayer(int playerno)
{
   int i;
   int j;
   if (playerno==1)
   {
     for (i=0;i<4;i++)
        for (j=0;j<2;j++)
           Player1[i][j]=temp[i][j];
   } else if (playerno==2) {
     for (i=0;i<4;i++)
        for (j=0;j<2;j++)
           Player2[i][j]=temp[i][j];
   }
}

int rotate(char *orient)
{
      if (strcmp(orient,"NE")==0) {
		temp[0][0]=0; temp[0][1]=2;
		temp[1][0]=0; temp[1][1]=1;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=1; temp[3][1]=0;
                return 0;
      } else if (strcmp(orient,"NW")==0) {
		temp[0][0]=0; temp[0][1]=2;
		temp[1][0]=0; temp[1][1]=1;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=-1; temp[3][1]=0;
                return 0;
      } else if (strcmp(orient,"ES")==0) {
		temp[0][0]=-2; temp[0][1]=0;
		temp[1][0]=-1; temp[1][1]=0;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=0; temp[3][1]=1;
                return 0;
      } else if (strcmp(orient,"EN")==0) {
		temp[0][0]=-2; temp[0][1]=0;
		temp[1][0]=-1; temp[1][1]=0;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=0; temp[3][1]=-1;
                return 0;
      } else if (strcmp(orient,"SE")==0) {
		temp[0][0]=0; temp[0][1]=-2;
		temp[1][0]=0; temp[1][1]=-1;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=1; temp[3][1]=0;
                return 0;
      } else if (strcmp(orient,"SW")==0) {
		temp[0][0]=0; temp[0][1]=-2;
		temp[1][0]=0; temp[1][1]=-1;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=-1; temp[3][1]=0;
                return 0;
      } else if (strcmp(orient,"WS")==0) {
		temp[0][0]=2; temp[0][1]=0;
		temp[1][0]=1; temp[1][1]=0;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=0; temp[3][1]=1;
                return 0;
      } else if (strcmp(orient,"WN")==0) {
		temp[0][0]=2; temp[0][1]=0;
		temp[1][0]=1; temp[1][1]=0;
		temp[2][0]=0; temp[2][1]=0;
		temp[3][0]=0; temp[3][1]=-1;
                return 0;
      } else return -1;
}

char place(char player_no)
{
   int k;
   for (k=0;k<4;k++) {
     if (((temp[k][0]==neutral1[0]) && 
         (temp[k][1]==neutral1[1])) ||
        ((temp[k][0]==neutral2[0]) && 
         (temp[k][1]==neutral2[1]))) 
          {
   	printf("ERROR: Cannot place piece on neutral point\n");
        sleep(1);
        return -1;
      }
   }
   if (player_no==1) {
     if ((searchPlayer1(temp[0][0],temp[0][1])) &&
       (searchPlayer1(temp[1][0],temp[1][1])) &&
       (searchPlayer1(temp[2][0],temp[2][1])) &&
       (searchPlayer1(temp[3][0],temp[3][1]))) { 
   	printf("ERROR: Cannot place piece on same position again\n");
        sleep(1);
        return -1;
     } 
   } else if (player_no==2) {
     if ((searchPlayer2(temp[0][0],temp[0][1])) &&
       (searchPlayer2(temp[1][0],temp[1][1])) &&
       (searchPlayer2(temp[2][0],temp[2][1])) &&
       (searchPlayer2(temp[3][0],temp[3][1]))) { 
   	printf("ERROR: Cannot place piece on same position again\n");
        sleep(1);
        return -1;
     } 
   }
   if (player_no==1) {
     if ((searchPlayer2(temp[0][0],temp[0][1])) ||
       (searchPlayer2(temp[1][0],temp[1][1])) ||
       (searchPlayer2(temp[2][0],temp[2][1])) ||
       (searchPlayer2(temp[3][0],temp[3][1]))) { 
   	printf("ERROR: Cannot place piece on other player\n");
        sleep(1);
        return -1;
     } 
   } else if (player_no==2) {
     if ((searchPlayer1(temp[0][0],temp[0][1]))|| 
       (searchPlayer1(temp[1][0],temp[1][1]))|| 
       (searchPlayer1(temp[2][0],temp[2][1]))|| 
       (searchPlayer1(temp[3][0],temp[3][1]))) { 
   	printf("ERROR: Cannot place piece on other player\n");
        sleep(1);
        return -1;
     } 
   }
   copyTempToPlayer(player_no);
   temp[0][0]=50; temp[0][0]=50;
   temp[1][0]=50; temp[1][1]=50;
   temp[2][0]=50; temp[2][1]=50;
   temp[3][0]=50; temp[3][1]=50;
   return 0;
}

void GameMenu3(int i)
{
    char c;
    char pos[10];
    tempneutral1[0]=neutral1[0]; tempneutral1[1]=neutral1[1];
    tempneutral2[0]=neutral2[0]; tempneutral2[1]=neutral2[1];
  while (1) {
    drawBoard(0);
    printf("\n---------\n");
    printf("Player %d\n",i);
    printf("---------\n\n");
    printf("X - Move Neutral Point X\n");
    printf("Y - Move Neutral Point Y\n");
    printf("N - Move no neutral point\n");
    printf("\nGive your choice:");
    getchar();
    c=getchar();
    getchar();
    switch (c) {
      case 'N':return;break;
      case 'X':case 'Y':
           printf("Enter new co-ordinate:");
	   scanf("%s",pos);
           if (strlen(pos)>2)
           {
             printf("Co-ordinate not correct\n");sleep(1);
             continue;
           }
	  if (c=='X') {
           tempneutral1[0]=atoi(pos+1)-1;
           tempneutral1[1]=pos[0]-'A';
           if ((tempneutral1[0]<0) || (tempneutral1[0]>3)
              || (tempneutral1[1]<0) || (tempneutral1[1]>3)) {
   	        printf("ERROR: Co-ordinates given not correct\n");
                sleep(1);
                tempneutral1[0]=neutral1[0]; tempneutral1[1]=neutral1[1];
                continue;
           }
           if ((searchPlayer1(tempneutral1[0],tempneutral1[1])) 
                  || (searchPlayer2(tempneutral1[0],tempneutral1[1]))) {
   	       printf("ERROR: Cannot place neutral piece on playing piece\n");
               sleep(1);
               tempneutral1[0]=neutral1[0]; tempneutral1[1]=neutral1[1];
               continue;
           }
           if ((tempneutral1[0]==tempneutral2[0]) &&
                (tempneutral1[1]==tempneutral2[1])) {
   	       printf("ERROR: Cannot place neutral piece on playing piece\n");
               sleep(1);
               tempneutral1[0]=neutral1[0]; tempneutral1[1]=neutral1[1];
               continue;
           }
           neutral1[0]=tempneutral1[0];
           neutral1[1]=tempneutral1[1];
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
	   strcpy(neutral1Pos,pos);
           return;
          } else if (c=='Y') {
           tempneutral2[0]=atoi(pos+1)-1;
           tempneutral2[1]=pos[0]-'A';
           if ((tempneutral2[0]<0) || (tempneutral2[0]>3)
              || (tempneutral2[1]<0) || (tempneutral2[1]>3)) {
   	        printf("ERROR: Co-ordinates given not correct\n");
                sleep(1);
                tempneutral2[0]=neutral2[0]; tempneutral2[1]=neutral2[1];
                continue;
           }
           if ((searchPlayer1(tempneutral2[0],tempneutral2[1])) 
                  || (searchPlayer2(tempneutral2[0],tempneutral2[1]))) {
   	       printf("ERROR: Cannot place neutral piece on playing piece\n");
               sleep(1);
               tempneutral2[0]=neutral2[0]; tempneutral2[1]=neutral2[1];
               continue;
           }
           if ((tempneutral1[0]==tempneutral2[0]) &&
                (tempneutral1[1]==tempneutral2[1])) {
   	       printf("ERROR: Cannot place neutral piece on playing piece\n");
               sleep(1);
               tempneutral1[0]=neutral1[0]; tempneutral1[1]=neutral1[1];
               continue;
           }
           neutral2[0]=tempneutral2[0];
           neutral2[1]=tempneutral2[1];
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
	   strcpy(neutral2Pos,pos);
           return;
          }
          break;
     }
   }
}

int translate(char *pos)
{
   int i;
   for (i=0;i<4;i++) {
     temp[i][0]+=atoi(pos+1)-1;
     temp[i][1]+=pos[0]-'A';
   }
   for (i=0;i<4;i++) {
     if ((temp[i][0]<0) || (temp[i][0]>3) 
        || (temp[i][1]<0) || (temp[i][1]>3)) 
        return -1;
   }
   return 0;
}

int NewGameMenu2(int i)
{
    char orient[10];
    char pos[10];
    //copyPlayerToTemp(i);
  while (1) {
    drawBoard(0);
    printf("\n---------\n");
    printf("Player %d\n",i);
    printf("---------\n\n");
    printf("Orientations:  NW**   NE**  SW *  SE*   WN*    WS***\n");
    printf("            :     *     *      *    *     ***    *  \n");
    printf("            :     *     *      *    *   EN  *  ES***\n");
    printf("            :     *     *     **    **    ***      *\n");
    printf("\nGive your orientation (q to give up):");
    scanf("%s",orient);
    if (strlen(orient)>2) {
       printf("Enter new orientation\n");sleep(1);
    } else {
      if (strcmp(orient,"q")==0) {
  	  return -1; 
      }

      if (rotate(orient)==-1) {
         printf("ERROR: Orientation not from selection\n");sleep(1);
      } else {
        printf("Give position of corner (q to give up):");
        scanf("%s",pos);
        if (strlen(pos)>2) {
          printf("ERROR: Enter proper position\n");sleep(1);
          temp[0][0]=50; temp[1][0]=50; temp[2][0]=50; temp[3][0]=50;
          temp[0][1]=50; temp[1][1]=50; temp[2][1]=50; temp[3][1]=50;
        }
        if (strcmp(pos,"q")==0) {
	  return -1; 
        } 
        if (translate(pos)==-1) {
          printf("ERROR: Position given is outside board bounds\n");sleep(1);
          temp[0][0]=50; temp[1][0]=50; temp[2][0]=50; temp[3][0]=50;
          temp[0][1]=50; temp[1][1]=50; temp[2][1]=50; temp[3][1]=50;
        } else {
            if (place(i)==-1) {
              temp[0][0]=50; temp[1][0]=50; temp[2][0]=50; temp[3][0]=50;
              temp[0][1]=50; temp[1][1]=50; temp[2][1]=50; temp[3][1]=50;
            } else {
                if (i==1) {
		  strcpy(Player1Orientation,orient);
		  strcpy(Player1Pos,pos);
                } else if (i==2) {
		  strcpy(Player2Orientation,orient);
		  strcpy(Player2Pos,pos);
                }        
                GameMenu3(i);
		return 0;
            }
        }
      }
    }
  }
}

int GameMenu(int i)
{
  char str[10];
  static int first=1;
  if (first) {
    init();
    first=0;
  }
  while (1) {
    drawBoard(0);
    printf("\n---------\n");
    printf("Player %d\n",i);
    printf("---------\n\n");
    printf("1. Move Piece\n");
    printf("2. Give Up\n");
    printf("\nGive your choice:");
    scanf("%s",str);
    switch (str[0]) {
      case '1':return NewGameMenu2(i);break;
      case '2':return -1;break;
    }
  }
}

int setConfiguration(struct configuration *c)
{
    int i;
    if (rotate(c->player1.orientation)==-1) {
       temp[0][0]=50;temp[0][1]=50;
       temp[1][0]=50;temp[1][1]=50;
       temp[2][0]=50;temp[2][1]=50;
       temp[3][0]=50;temp[3][1]=50;
       return -1;
    }

    if (translate(c->player1.pos)==-1) {
       temp[0][0]=50;temp[0][1]=50;
       temp[1][0]=50;temp[1][1]=50;
       temp[2][0]=50;temp[2][1]=50;
       temp[3][0]=50;temp[3][1]=50;
       return -1;
    } 

    for (i=0;i<4;i++) {
       Player1[i][0]=temp[i][0];
       Player1[i][1]=temp[i][1];
    }

    if (rotate(c->player2.orientation)==-1) {
       temp[0][0]=50;temp[0][1]=50;
       temp[1][0]=50;temp[1][1]=50;
       temp[2][0]=50;temp[2][1]=50;
       temp[3][0]=50;temp[3][1]=50;
       return -1;
    }
    if (translate(c->player2.pos)==-1) {
       temp[0][0]=50;temp[0][1]=50;
       temp[1][0]=50;temp[1][1]=50;
       temp[2][0]=50;temp[2][1]=50;
       temp[3][0]=50;temp[3][1]=50;
       return -1;
    } 
    for (i=0;i<4;i++) {
       Player2[i][0]=temp[i][0];
       Player2[i][1]=temp[i][1];
    }
    temp[0][0]=50;temp[0][1]=50;
    temp[1][0]=50;temp[1][1]=50;
    temp[2][0]=50;temp[2][1]=50;
    temp[3][0]=50;temp[3][1]=50;

    tempneutral1[0]=atoi(c->neutral1.pos+1)-1;
    tempneutral1[1]=c->neutral1.pos[0]-'A';
    if ((tempneutral1[0]<0) || (tempneutral1[0]>3)
         || (tempneutral1[1]<0) || (tempneutral1[1]>3)) {
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
           return -1;
    }
    if ((searchPlayer1(tempneutral1[0],tempneutral1[1])) 
                  || (searchPlayer2(tempneutral1[0],tempneutral1[1]))) {
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
           return -1;
    }
    neutral1[0]=tempneutral1[0];
    neutral1[1]=tempneutral1[1];

    tempneutral2[0]=atoi(c->neutral2.pos+1)-1;
    tempneutral2[1]=c->neutral2.pos[0]-'A';
    if ((tempneutral2[0]<0) || (tempneutral2[0]>3)
         || (tempneutral2[1]<0) || (tempneutral2[1]>3)) {
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
           return -1;
    }
    if ((searchPlayer1(tempneutral2[0],tempneutral2[1])) 
                  || (searchPlayer2(tempneutral2[0],tempneutral2[1]))) {
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
           return -1;
    }

    if ((tempneutral2[0]==neutral1[0]) &&
                (tempneutral2[1]==neutral1[1])) {
           tempneutral1[0]=50; tempneutral1[1]=50;
           tempneutral2[0]=50; tempneutral2[1]=50;
           return -1;
    }
    neutral2[0]=tempneutral2[0];
    neutral2[1]=tempneutral2[1];

    tempneutral1[0]=50; tempneutral1[1]=50;
    tempneutral2[0]=50; tempneutral2[1]=50;
    
    strcpy(Player1Pos,c->player1.pos);
    strcpy(Player1Orientation,c->player1.orientation);
    strcpy(Player2Pos,c->player2.pos);
    strcpy(Player2Orientation,c->player2.orientation);
    strcpy(neutral1Pos,c->neutral1.pos);
    strcpy(neutral2Pos,c->neutral2.pos);
    return 0;
}

struct configuration *getConfiguration()
{
   static struct configuration c;
   strcpy(c.player1.pos,Player1Pos);
   strcpy(c.player1.orientation,Player1Orientation);
   strcpy(c.player2.pos,Player2Pos);
   strcpy(c.player2.orientation,Player2Orientation);
   strcpy(c.neutral1.pos,neutral1Pos);
   strcpy(c.neutral2.pos,neutral2Pos);
   
   return &c;
}

struct configuration *newGameConfiguration()
{
   static struct configuration c;
   strcpy(c.player1.orientation,"NW");
   strcpy(c.player1.pos,"A3");
   strcpy(c.player2.orientation,"SE");
   strcpy(c.player2.pos,"D2");
   strcpy(c.neutral1.pos,"A1");
   strcpy(c.neutral2.pos,"D4");
   return &c;

}


