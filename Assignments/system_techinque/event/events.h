/* Name of header file: events.h */
#include "common.h"
/*Register as an event producer*/
int event_producer(int eventno);
// returns 0 or -1 depending on success

/* Send an event of type eventno */
int send_event(int eventno, void *event, int sizeofevent);
// Returns 0 or -1 depending on success

/*De-Register as an event producer*/
int event_producer_off(int eventno);
// returns 0 or -1 depending on success

/* Register to start receiving events */
/* Synchronously */
int event_subscribe(int eventno);
// Returns 0 or -1 depending on success
/*struct timeval {
   long tv_sec;
   long tv_usec;
   };*/
int event_receive(int eventno, void *event, int *sizeofevent,struct timeval *timeout);
// Blocking; returns 0 or -1 depending on success. Also includes a timeout value with behaviour similar to select().

/* Asynchronously */
typedef void event_handler(int eventno,void *event, int *sizeofevent);
int a_event_subscribe(int eventno, event_handler *);
// Returns 0 or -1 depending on success

/* De-Register to listen to events */
int event_subscribe_off(int eventno);
// Returns 0 or -1 depending on success

/*Get PIDs of processes generating some event number */
int get_producer(int event_no, int *PIDS);
// returns -1 on error otherwise number of processes generating an event

/*Get PIDs of processes listening for some event number */
int get_subscribers(int event_no, int *PIDS);
// returns -1 on error otherwise number of processes listening for an event
