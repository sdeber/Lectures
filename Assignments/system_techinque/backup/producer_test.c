#include "events.c"
#define E 13
struct event_
{
int no;
char c;
};
int p[32];
int main(void)
{ 
int i=0;
struct event_ event1;	
event1.no=1;
event1.c='a';
event_producer(E);
while(i<10)
{
i++;
event1.no=event1.no+1;
send_event(E,&event1,sizeof(struct event_));
}
event_producer_off(E);
}

