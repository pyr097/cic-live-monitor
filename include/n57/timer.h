#ifndef N57_TIMER_H
#define N57_TIMER_H
#include <stddef.h>
#include <stdint.h>
/* 0 to 100 km/h, or 0 to 60 mph, from the speed the CIC reports. It starts by itself from standstill. */
#define N57_BESTS 5u
enum { N57_TIMER_NO_SPEED, N57_TIMER_MOVING, N57_TIMER_READY, N57_TIMER_RUNNING };
typedef struct N57Timer {
 unsigned state,second;          /* second: the start is still to be worked out */
 unsigned mph;                   /* the run ends at 60 mph; best and last belong to that */
 float speed,most,last;          /* km/h; last: seconds of the last full run, 0 = none */
 uint32_t at,zero,start,first;   /* ms */
 float first_speed;
 uint32_t every;                 /* shortest time between two samples of a run, ms; 0 = unknown */
 float best[N57_BESTS];unsigned count; /* fastest first */
 unsigned serial;                /* changes with last and best */
} N57Timer;
void n57_timer_feed(N57Timer *t,double kmh,uint32_t now); /* 1 sample */
/* Seconds of the run in progress, or of the last one. */
float n57_timer_now(const N57Timer *t,uint32_t now);
/* Changes the end of the run. The times of the other one are dropped from memory, not from their file. */
void n57_timer_mode(N57Timer *t,unsigned mph);
int n57_timer_read(N57Timer *t,const char *text);
int n57_timer_write(const N57Timer *t,char *out,size_t cap);
void n57_timer_clear(N57Timer *t); /* the best times */
#endif
