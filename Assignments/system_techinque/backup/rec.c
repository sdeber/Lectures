#include "events.c"
#define E 12
struct event_
{
int no;
char c;
};

int main(void)
{
struct event_ event1;
struct timeval t={60,100};
event_subscribe(E);
int size=sizeof(struct event_);
event_receive(E,&event1,&size,&t);
printf("%d\t%c\n",event1.no,event1.c);
}
