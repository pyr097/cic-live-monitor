/* Pop-ups, the history of the filter and the 0-100 times, without the app around them. */
#include "n57/core.h"
#include "n57/i18n.h"
#include "n57/timer.h"
#include "n57/watch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static N57Model m;static N57Watch w;static N57Dpf d;static uint32_t now;
static void put(unsigned id,double v){assert(!n57_sample(&m,id,v,now,N57_DIAG));}
static int step(uint32_t ms){now+=ms;return n57_watch(&w,&d,&m,now,1798500000u+now/1000u);}
static void drive(double soot,double regen,double km){put(N57_SOOT,soot);put(N57_REGEN,regen);put(N57_REGEN_DISTANCE,km);step(1000);}

static void filter(void)
{
 static char text[N57_DPF_FILE_BYTES];static N57Dpf again;unsigned i;
 n57_init(&m,0);memset(&w,0,sizeof w);n57_dpf_clear(&d);now=1000;
 drive(20,0,400);assert(d.soots==1 && d.km==400 && !d.count && n57_watch_take(&w)<0);
 drive(30,1,420);assert(d.open && n57_watch_take(&w)==N57_SAY_REGEN);
 for(i=0;i<600;i++)drive(10,1,420);
 assert(d.current.minutes==10 && d.current.soot_from==30);
 drive(4,0,0);assert(d.count==1 && !d.open && d.regen[0].kind==N57_REGEN_DONE && d.regen[0].km==420 && d.regen[0].soot_to==4);
 assert(n57_watch_take(&w)==N57_SAY_REGEN_DONE);
 /* Broken off: the distance goes on counting; known after the settling time. */
 drive(25,1,300);assert(n57_watch_take(&w)==N57_SAY_REGEN);
 drive(22,0,301);assert(d.open);
 for(i=0;i<20;i++)drive(22,0,302);
 assert(!d.open && d.count==2 && d.regen[0].kind==N57_REGEN_STOPPED && n57_watch_take(&w)==N57_SAY_REGEN_STOPPED);
 /* One that happened without the app: only the distance tells. */
 drive(15,0,450);memset(&w,0,sizeof w);drive(3,0,40);assert(d.count==3 && d.regen[0].kind==N57_REGEN_UNSEEN && d.regen[0].km==450);
 /* Switched off in the middle: it stays open, and the next drive closes it. */
 drive(28,1,200);assert(d.open && n57_dpf_write(&d,text,sizeof text)>0 && !n57_dpf_read(&again,text) && again.open);
 d=again;memset(&w,0,sizeof w);drive(5,0,1);assert(!d.open && d.count==4 && d.regen[0].kind==N57_REGEN_DONE);
 /* The file holds a full history. */
 for(i=0;i<40;i++){memset(&w,0,sizeof w);drive(30,1,500);drive(3,0,0);}
 assert(d.count==N57_REGENS && d.soots==N57_SOOTS && n57_dpf_write(&d,text,sizeof text)>0);
 assert(!n57_dpf_read(&again,text) && again.count==N57_REGENS && again.soots==N57_SOOTS && again.regen[0].km==d.regen[0].km);
 assert(n57_dpf_read(&again,"rubbish") && !again.count);
}
static void warnings(void)
{
 n57_init(&m,0);memset(&w,0,sizeof w);n57_dpf_clear(&d);now=1000;m.limits[0]=110;m.limits[1]=130;
 put(N57_OIL,40);put(N57_COOLANT,80);step(100);assert(n57_watch_take(&w)<0);
 put(N57_COOLANT,111);step(100);assert(n57_watch_take(&w)==N57_SAY_COOLANT);
 put(N57_COOLANT,109);step(100);put(N57_COOLANT,112);step(100);assert(n57_watch_take(&w)<0); /* not until 3 below */
 put(N57_COOLANT,100);step(100);put(N57_COOLANT,112);step(100);assert(n57_watch_take(&w)==N57_SAY_COOLANT);
 put(N57_OIL,74);step(100);assert(n57_watch_take(&w)==N57_SAY_WARM);
 put(N57_OIL,60);step(100);put(N57_OIL,80);step(100);assert(n57_watch_take(&w)<0); /* once */
 put(N57_COOLANT,80);step(100);memset(&w,0,sizeof w);put(N57_OIL,90);step(100);assert(n57_watch_take(&w)<0); /* a warm engine says nothing */
 m.popups=0;put(N57_COOLANT,120);step(100);assert(n57_watch_take(&w)<0 && !n57_watch_mask(&m));
 m.popups=N57_POP_ALL;m.limits[0]=m.limits[1]=0;assert(n57_watch_mask(&m)&N57_BIT(N57_COOLANT) && n57_watch_mask(&m)&N57_BIT(N57_OIL)); /* coolant: for the engine check */
 assert(strlen(n57_watch_text(N57_SAY_REGEN,0)) && strlen(n57_watch_text(N57_SAY_WARM,5)));
 {int say;unsigned l;const char *t;
  for(say=0;say<N57_SAYS;say++)for(l=N57_LANG_EN;l<N57_LANGS;l++){t=n57_watch_text(say,l);assert(t && *t && strlen(t)<64);}}
 assert(n57_language_bmw(N57_LANG_RU,17)==N57_LANG_RU && n57_language_bmw(N57_LANG_RU,2)==N57_LANG_EN && n57_language_bmw(N57_LANG_NL,2)==N57_LANG_NL);
}
/* 0 to 120 km/h at a steady rate, sampled every `every` ms: 100 is reached after `seconds`. */
static void run(N57Timer *t,uint32_t *at,double seconds,unsigned every)
{
 unsigned ms;double rate=100/seconds;
 n57_timer_feed(t,0,*at);
 for(ms=every;rate*(ms/1000.0)<120;ms+=every)n57_timer_feed(t,rate*(ms/1000.0),*at+ms);
 *at+=ms+10000;
}
static void times(void)
{
 N57Timer t,u;uint32_t at=1000;char text[N57_TIMES_BYTES];unsigned i;const N57Run *a=&t.run[N57_RUN_START],*b=&t.run[N57_RUN_ROLLING];float ahead;
 memset(&t,0,sizeof t);
 n57_timer_feed(&t,50,500);assert(t.state==N57_TIMER_MOVING);
 run(&t,&at,7.3,500);assert(a->count==1 && fabsf(a->best[0]-7.3f)<0.05f && t.every==500 && fabsf(a->best_split[2]-4.38f)<0.05f && !b->count);
 run(&t,&at,6.1,200);run(&t,&at,9.0,1000);assert(a->count==3 && fabsf(a->best[0]-6.1f)<0.05f && fabsf(a->best[2]-9.0f)<0.05f && fabsf(a->best_split[4]-6.1f)<0.05f);
 /* Lifting off, or too slow: no time. */
 n57_timer_feed(&t,0,at);n57_timer_feed(&t,30,at+500);n57_timer_feed(&t,60,at+1000);n57_timer_feed(&t,50,at+1500);n57_timer_feed(&t,110,at+2000);assert(a->count==3);
 at+=10000;run(&t,&at,70,1000);assert(a->count==3);
 for(i=0;i<6;i++)run(&t,&at,5.0+i*0.1,100);
 assert(a->count==N57_BESTS && fabsf(a->best[0]-5.0f)<0.05f);
 /* 100 to 200: rolling, 5 km/h a second, 20 s. It needs neither a standstill nor a sample at exactly 100. */
 n57_timer_feed(&t,93,at);
 for(i=1;i<=22;i++){n57_timer_feed(&t,93+5.0*i,at+i*1000u);if(i==1)assert(n57_timer_running(&t)==-1);if(i==2)assert(n57_timer_running(&t)==N57_RUN_ROLLING);}
 assert(b->count==1 && fabsf(b->best[0]-20.0f)<0.05f && b->passed==N57_SPLITS && fabsf(b->split[1]-8.0f)<0.05f && a->count==N57_BESTS);
 /* The next one is quicker, and is told so on the way. */
 at+=60000;n57_timer_feed(&t,95,at);
 for(i=1;i<=6;i++)n57_timer_feed(&t,95+8.0*i,at+i*1000u);
 assert(b->running && b->passed==2 && n57_timer_ahead(b,&ahead) && ahead>2.9f && ahead<3.1f);
 n57_timer_feed(&t,120,at+7000);assert(n57_timer_running(&t)==-1 && b->count==1 && !n57_timer_ahead(b,&ahead)); /* braked */
 /* No sample for a while: the start is not known, nothing begins. */
 n57_timer_feed(&t,80,at+8000);n57_timer_feed(&t,130,at+20000);assert(n57_timer_running(&t)==-1);
 n57_timer_feed(&t,0,at+30000);n57_timer_feed(&t,10,at+31000);assert(n57_timer_running(&t)==N57_RUN_START);
 n57_timer_tick(&t,at+33000);assert(n57_timer_running(&t)==N57_RUN_START);n57_timer_tick(&t,at+35000);assert(n57_timer_running(&t)==-1 && t.state==N57_TIMER_MOVING); /* the speed is gone */
 n57_timer_pause(&t);assert(n57_timer_running(&t)==-1 && t.state==N57_TIMER_NO_SPEED && a->count==N57_BESTS);
 i=(unsigned)n57_timer_write(&t,text,sizeof text);assert(i>0 && i<sizeof text);memset(&u,0,sizeof u);
 assert(!n57_timer_read(&u,text) && u.run[0].count==N57_BESTS && u.run[1].count==1 && fabsf(u.run[1].best_split[1]-8.0f)<0.05f);
 assert(!n57_timer_read(&u,"N57TIMES 1\n6.10\n7.30\n") && u.run[0].count==2 && !u.run[1].count); /* the file of earlier versions */
 assert(n57_timer_read(&u,"N57TIMES 2\n6.10 7.30\n")<0 && !u.run[0].count && n57_timer_read(&u,"junk")<0);
 n57_timer_mode(&u,1);n57_timer_feed(&u,0,1000);
 for(i=1;i<=30;i++)n57_timer_feed(&u,8.0*i,1000+i*500u);
 assert(u.run[0].count==1 && fabsf(u.run[0].best[0]-6.03f)<0.05f && u.run[1].count==1 && fabsf(u.run[1].best[0]-7.04f)<0.05f);
 n57_timer_clear(&u);assert(!u.run[0].count && !u.run[1].count);
}
int main(void)
{
 filter();warnings();times();
 puts("watch: pop-ups, filter history, acceleration times OK");return 0;
}
