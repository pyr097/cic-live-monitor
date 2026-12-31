#include "n57/timer.h"
#include <stdio.h>
#include <string.h>

#define STILL 0.5f  /* km/h */
#define LOST_MS 3000u
#define MPH 1.609344f

unsigned n57_timer_mark(unsigned mph,unsigned run,unsigned k)
{
 static const unsigned char mark[2][N57_RUNS][N57_SPLITS+1u]={
  {{0,20,40,60,80,100},{100,120,140,160,180,200}},{{0,20,30,40,50,60},{60,70,85,100,115,130}}};
 return mark[mph!=0][run][k];
}
static float mark_kmh(const N57Timer *t,unsigned run,unsigned k)
{
 return (float)n57_timer_mark(t->mph,run,k)*(t->mph?MPH:1.0f);
}
static void finished(N57Timer *t,N57Run *r)
{
 float s=r->split[N57_SPLITS-1u];unsigned i,at=0;
 r->last=s;r->running=0;t->done++;
 while(at<r->count && r->best[at]<=s)at++;
 if(at==N57_BESTS)return;
 if(r->count<N57_BESTS)r->count++;
 for(i=r->count-1u;i>at;i--)r->best[i]=r->best[i-1u];
 r->best[at]=s;
 if(!at)memcpy(r->best_split,r->split,sizeof r->split);
}
/* ms since the last sample when the speed went through kmh; negative: before it. */
static int32_t crossed(const N57Timer *t,float kmh,float v,uint32_t gap)
{
 return (int32_t)((kmh-t->speed)/(v-t->speed)*(float)gap);
}
static void advance(N57Timer *t,unsigned id,float v,uint32_t now,uint32_t gap)
{
 N57Run *r=&t->run[id];
 if(!r->running)return;
 if(v>r->most)r->most=v;
 if(gap>LOST_MS || v<r->most-3 || (uint32_t)(now-r->start)>(id==N57_RUN_START?60000u:120000u)){
  r->running=0;t->serial++;return; /* not a full run */
 }
 while(r->running && v>t->speed && v>=mark_kmh(t,id,r->passed+1u)){
  uint32_t at=t->at+(uint32_t)crossed(t,mark_kmh(t,id,r->passed+1u),v,gap);
  r->split[r->passed++]=(float)(at-r->start)/1000.0f;t->serial++;
  if(r->passed==N57_SPLITS)finished(t,r);
 }
}
void n57_timer_feed(N57Timer *t,double kmh,uint32_t now)
{
 N57Run *a=&t->run[N57_RUN_START],*b=&t->run[N57_RUN_ROLLING];
 uint32_t gap=now-t->at;float v=(float)kmh,rolling=mark_kmh(t,N57_RUN_ROLLING,0);
 int known=t->state!=N57_TIMER_NO_SPEED && gap<=LOST_MS;
 if(v<=STILL){
  if(a->running || b->running)t->serial++;
  a->running=b->running=0;t->second=0;t->state=N57_TIMER_READY;t->zero=now;
 }else if(t->state==N57_TIMER_READY){
  a->running=1;a->passed=0;a->most=v;a->start=t->first=now;t->first_speed=v;t->second=1;t->every=0;
  t->state=N57_TIMER_RUNNING;t->serial++;
 }else{
  if(a->running && t->second && now!=t->first){ /* back from the first two samples to 0 km/h */
   if(v>t->first_speed){
    float back=t->first_speed*(float)(now-t->first)/(v-t->first_speed);
    uint32_t most=t->first-t->zero;
    a->start=t->first-(back>=(float)most?most:(uint32_t)back);
   }
   t->second=0;
  }
  if((a->running || b->running) && gap && (!t->every || gap<t->every))t->every=gap;
  advance(t,N57_RUN_START,v,now,gap);
  if(!b->running && known && t->speed<rolling && v>=rolling){
   b->running=1;b->passed=0;b->most=v;b->start=t->at+(uint32_t)crossed(t,rolling,v,gap);t->serial++;
   if(!t->every)t->every=gap;
  }
  advance(t,N57_RUN_ROLLING,v,now,gap);
  t->state=a->running || b->running?N57_TIMER_RUNNING:N57_TIMER_MOVING;
 }
 t->speed=v;t->at=now;
}
void n57_timer_tick(N57Timer *t,uint32_t now)
{
 if(n57_timer_running(t)<0 || (uint32_t)(now-t->at)<=LOST_MS)return;
 t->run[N57_RUN_START].running=t->run[N57_RUN_ROLLING].running=t->second=0;t->state=N57_TIMER_MOVING;t->serial++;
}
int n57_timer_running(const N57Timer *t)
{
 return t->run[N57_RUN_START].running?N57_RUN_START:t->run[N57_RUN_ROLLING].running?N57_RUN_ROLLING:-1;
}
void n57_timer_pause(N57Timer *t)
{
 t->run[0].running=t->run[1].running=t->second=0;t->state=N57_TIMER_NO_SPEED;t->serial++;
}
void n57_timer_mode(N57Timer *t,unsigned mph)
{
 t->mph=mph;n57_timer_clear(t);
 if(t->state!=N57_TIMER_NO_SPEED)t->state=N57_TIMER_MOVING;
}
float n57_timer_now(const N57Timer *t,unsigned run,uint32_t now)
{
 const N57Run *r=&t->run[run];
 return r->running?(float)(uint32_t)(now-r->start)/1000.0f:r->last;
}
int n57_timer_ahead(const N57Run *r,float *seconds)
{
 if(!r->running || !r->passed || !r->count || !(r->best_split[r->passed-1u]>0))return 0;
 *seconds=r->best_split[r->passed-1u]-r->split[r->passed-1u];return 1;
}
static int next(const char **p,float *s)
{
 int used=0;
 if(sscanf(*p,"%f %n",s,&used)!=1 || !used || !(*s>=0 && *s<1000))return 0;
 *p+=used;return 1;
}
/* Version 1 has the best times from standstill only. */
int n57_timer_read(N57Timer *t,const char *text)
{
 const char *p=text+11;unsigned i,k;float s;
 n57_timer_clear(t);
 if(!strncmp(text,"N57TIMES 1\n",11)){
  while(t->run[0].count<N57_BESTS && next(&p,&s) && s>0)t->run[0].best[t->run[0].count++]=s;
  return 0;
 }
 if(strncmp(text,"N57TIMES 2\n",11))return -1;
 for(i=0;i<N57_RUNS;i++){
  N57Run *r=&t->run[i];
  for(k=0;k<N57_BESTS+N57_SPLITS;k++){
   if(!next(&p,&s)){n57_timer_clear(t);return -1;}
   if(k>=N57_BESTS)r->best_split[k-N57_BESTS]=s;
   else if(s>0 && r->count==k){r->best[k]=s;r->count++;}
  }
 }
 return 0;
}
int n57_timer_write(const N57Timer *t,char *out,size_t cap)
{
 unsigned i,k;int at=snprintf(out,cap,"N57TIMES 2\n"),n;
 for(i=0;i<N57_RUNS;i++)for(k=0;k<N57_BESTS+N57_SPLITS;k++){
  const N57Run *r=&t->run[i];
  double s=k>=N57_BESTS?(double)r->best_split[k-N57_BESTS]:k<r->count?(double)r->best[k]:0.0;
  if(at<0 || (size_t)at>=cap)return -1;
  n=snprintf(out+at,cap-(size_t)at,"%.2f%c",s,k+1u==N57_BESTS+N57_SPLITS?'\n':' ');
  if(n<0)return -1;
  at+=n;
 }
 return at>=0 && (size_t)at<cap?at:-1;
}
void n57_timer_clear(N57Timer *t){memset(t->run,0,sizeof t->run);t->serial++;}
