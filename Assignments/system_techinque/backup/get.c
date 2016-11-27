#include "events.c"
#define E 12
struct event_
{
int no;
char c;
};
int p[32];
int main(void)
{
int i;
/*struct event_ event1;
event1.no=100;
event1.c='a';
event_producer(E);
send_event(E,&event1,sizeof(struct event_));
*/
get_producer(E,p);
for(i=0;i<32;i++)
printf("pid:%d\n",p[i]);
printf("%d\n",2&7);
}
