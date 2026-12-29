#include "n57/timer.h"
#include <stdio.h>
#include <string.h>

#define STILL 0.5   /* km/h */
#define LOST_MS 3000u
#define LONG_MS 60000u
#define SIXTY_MPH 96.56064f /* km/h */

static void finished(N57Timer *t,float s)
{
 unsigned i,at=0;
 t->last=s;t->serial++;
 while(at<t->count && t->best[at]<=s)at++;
 if(at==N57_BESTS)return;
 if(t->count<N57_BESTS)t->count++;
 for(i=t->count-1u;i>at;i--)t->best[i]=t->best[i-1u];
 t->best[at]=s;
}
void n57_timer_feed(N57Timer *t,double kmh,uint32_t now)
{
 uint32_t gap=now-t->at;float v=(float)kmh,goal=t->mph?SIXTY_MPH:100.0f;
 if(v<=STILL){t->state=N57_TIMER_READY;t->zero=now;}
 else if(t->state==N57_TIMER_READY){
  t->state=N57_TIMER_RUNNING;t->start=t->first=now;t->first_speed=v;t->second=1;t->most=v;t->every=0;
 }else if(t->state==N57_TIMER_RUNNING){
  if(t->second && now!=t->first){ /* back from the first two samples to 0 km/h */
   if(v>t->first_speed){
    float back=t->first_speed*(float)(now-t->first)/(v-t->first_speed);
    uint32_t most=t->first-t->zero;
    t->start=t->first-(back>=(float)most?most:(uint32_t)back);
   }
   t->second=0;
  }
  if(!t->every || (gap && gap<t->every))t->every=gap;
  if(v>t->most)t->most=v;
  if(gap>LOST_MS || v<t->most-3 || (uint32_t)(now-t->start)>LONG_MS)t->state=N57_TIMER_MOVING; /* not a full run */
  else if(v>=goal && v>t->speed){
   uint32_t at=t->at+(uint32_t)((goal-t->speed)/(v-t->speed)*(float)gap);
   finished(t,(float)(at-t->start)/1000.0f);t->state=N57_TIMER_MOVING;
  }
 }else t->state=N57_TIMER_MOVING;
 t->speed=v;t->at=now;
}
void n57_timer_mode(N57Timer *t,unsigned mph)
{
 t->mph=mph;t->count=0;t->last=0;t->serial++;
 if(t->state!=N57_TIMER_NO_SPEED)t->state=N57_TIMER_MOVING;
}
float n57_timer_now(const N57Timer *t,uint32_t now)
{
 return t->state==N57_TIMER_RUNNING?(float)(uint32_t)(now-t->start)/1000.0f:t->last;
}
int n57_timer_read(N57Timer *t,const char *text)
{
 const char *p=text;
 t->count=0;t->serial++;
 if(strncmp(p,"N57TIMES 1\n",11))return -1;
 for(p+=11;t->count<N57_BESTS;){
  float s;int used=0;
  if(sscanf(p,"%f %n",&s,&used)!=1 || !used || !(s>0 && s<1000))break;
  t->best[t->count++]=s;p+=used;
 }
 return 0;
}
int n57_timer_write(const N57Timer *t,char *out,size_t cap)
{
 unsigned i;int at=snprintf(out,cap,"N57TIMES 1\n"),n;
 for(i=0;i<t->count;i++){
  if(at<0 || (size_t)at>=cap)return -1;
  n=snprintf(out+at,cap-(size_t)at,"%.2f\n",(double)t->best[i]);
  if(n<0)return -1;
  at+=n;
 }
 return at>=0 && (size_t)at<cap?at:-1;
}
void n57_timer_clear(N57Timer *t){t->count=0;t->last=0;t->serial++;}
