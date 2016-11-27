#include "events.c"
#define E 13
struct event_
{
int no;
char c;
};
void h(int eventno,void *event, int *sizeofevent)
{
printf("%d\t%c\n",((struct event_ *)event)->no,((struct event_ *)event)->c);
}
int main(void)
{
int i=0;
struct event_ event1;
struct timeval t={60,100};
a_event_subscribe(E,h);
while(i<3)
{
i++;
pause();
}
}
