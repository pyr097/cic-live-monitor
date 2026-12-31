#ifndef N57_TIMER_H
#define N57_TIMER_H
#include <stddef.h>
#include <stdint.h>
/* Acceleration from the speed the CIC reports: 0 to 100 and 100 to 200 km/h, or 0 to 60 and 60 to 130 mph.
 * The first starts by itself from standstill, the second when its first speed is passed. */
#define N57_BESTS 5u
#define N57_SPLITS 5u      /* times on the way, the last one is the whole run */
#define N57_TIMES_BYTES 256u
enum { N57_TIMER_NO_SPEED, N57_TIMER_MOVING, N57_TIMER_READY, N57_TIMER_RUNNING };
enum { N57_RUN_START, N57_RUN_ROLLING, N57_RUNS };
typedef struct {
 unsigned running,passed;        /* passed: how many of split belong to this run */
 uint32_t start;                 /* ms */
 float most,last;                /* km/h; seconds of the last full run, 0 = none */
 float split[N57_SPLITS];
 float best[N57_BESTS];unsigned count; /* fastest first */
 float best_split[N57_SPLITS];   /* on the way of best[0]; 0 = not known */
} N57Run;
typedef struct N57Timer {
 unsigned state,second;          /* second: the start is still to be worked out */
 unsigned mph;                   /* the runs are in mph; best and last belong to that */
 float speed;                    /* km/h */
 uint32_t at,zero,first;         /* ms */
 float first_speed;
 uint32_t every;                 /* shortest time between two samples of a run, ms; 0 = unknown */
 N57Run run[N57_RUNS];
 unsigned serial;                /* changes with the times */
 unsigned done;                  /* full runs so far */
} N57Timer;
/* Speed k (0 = the start, N57_SPLITS = the end) of a run, in km/h or mph. */
unsigned n57_timer_mark(unsigned mph,unsigned run,unsigned k);
void n57_timer_feed(N57Timer *t,double kmh,uint32_t now); /* 1 sample */
/* A run without a sample for some seconds ends without a time. */
void n57_timer_tick(N57Timer *t,uint32_t now);
/* The run in progress, or -1. */
int n57_timer_running(const N57Timer *t);
/* Seconds of a run in progress, or of the last one. */
float n57_timer_now(const N57Timer *t,unsigned run,uint32_t now);
/* Seconds ahead of the best run at the last speed passed (negative: behind). 0 = nothing to compare. */
int n57_timer_ahead(const N57Run *r,float *seconds);
/* Nobody looks any more: a run in progress ends without a time. */
void n57_timer_pause(N57Timer *t);
/* Changes the units of the runs. The times of the other ones are dropped from memory, not from their file. */
void n57_timer_mode(N57Timer *t,unsigned mph);
int n57_timer_read(N57Timer *t,const char *text);
int n57_timer_write(const N57Timer *t,char *out,size_t cap);
void n57_timer_clear(N57Timer *t); /* all times */
#endif
