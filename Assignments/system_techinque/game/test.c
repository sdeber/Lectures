#include "LGame.c"
int main()
{
    struct configuration *c;
    int player_no=1;

    c=newGameConfiguration();
    if (setConfiguration(c)==0) {

       while (GameMenu(player_no)!=-1) {
printf("turing around\n");
          player_no%=2;player_no++;
       }

    }
    return 0;
}
