#include "n57/check.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static N57Model m;static uint32_t now=1000;
static void put(unsigned id,double v){assert(!n57_sample(&m,id,v,now,N57_DIAG));}
/* A warm engine at idle. */
static void idle(void)
{
 unsigned i;
 put(N57_RPM,750);put(N57_COOLANT,88);put(N57_PEDAL,0);put(N57_REGEN,0);
 put(N57_RAIL,300);put(N57_RAIL_TARGET,305);put(N57_MAP,1010);put(N57_BOOST_TARGET,1000);
 put(N57_DPF_DIFF,6);put(N57_ASH,33);
 for(i=0;i<6;i++)put(N57_CORR1+i,0.1*i-0.2);
}
static int run(N57Check *c,unsigned ms,double speed)
{
 unsigned t;int done=0;
 for(t=0;t<ms;t+=200){now+=200;idle();done|=n57_check_feed(c,&m,speed,now,1798300000u);}
 return done;
}
int main(void)
{
 static N57Check c,read;static N57Pull p;char text[N57_CHECK_FILE_BYTES];unsigned i;
 n57_init(&m,0);m.available=~(N57Mask)0&N57_READ_MASK;
 assert(n57_has_check(&m) && n57_has_pull(&m));
 n57_check_start(&c);assert(c.state==N57_CHECK_WAIT);
 assert(!run(&c,3000,30) && c.state==N57_CHECK_WAIT && c.why==N57_WHY_IDLE); /* moving */
 now+=200;idle();put(N57_COOLANT,60);n57_check_feed(&c,&m,0,now,0);assert(c.why==N57_WHY_COLD);
 now+=200;idle();put(N57_REGEN,1);n57_check_feed(&c,&m,0,now,0);assert(c.why==N57_WHY_REGEN);
 now+=200;idle();put(N57_RPM,0);n57_check_feed(&c,&m,0,now,0);assert(c.why==N57_WHY_ENGINE);
 assert(run(&c,N57_CHECK_MS+600,-1) && c.done && !c.state);
 assert(c.verdict[N57_ITEM_INJECTORS]==N57_GOOD && c.verdict[N57_ITEM_RAIL]==N57_GOOD &&
        c.verdict[N57_ITEM_BOOST]==N57_GOOD && c.verdict[N57_ITEM_DPF]==N57_GOOD && c.count==1 && !c.record[0].look);
 /* A bad injector and a blocked filter. */
 n57_check_start(&c);
 for(i=0;i<120 && c.state;i++){now+=200;idle();put(N57_CORR3,2.4);put(N57_DPF_DIFF,34);put(N57_RAIL,240);n57_check_feed(&c,&m,0,now,1798400000u);}
 assert(c.done && c.verdict[N57_ITEM_INJECTORS]==N57_LOOK && c.verdict[N57_ITEM_DPF]==N57_LOOK &&
        c.verdict[N57_ITEM_RAIL]==N57_LOOK && c.verdict[N57_ITEM_BOOST]==N57_GOOD && c.count==2);
 /* Leaving the screen stops it, and the history survives a restart. */
 n57_check_start(&c);run(&c,2000,0);assert(c.state==N57_CHECK_MEASURE);n57_check_cancel(&c);assert(!c.state && c.count==2);
 assert(n57_check_write(&c,text,sizeof text)>0 && !n57_check_read(&read,text) && read.count==2 &&
        read.record[0].look==c.record[0].look && read.record[1].time==1798300000u);
 assert(n57_check_read(&read,"junk")<0 && !read.count);
 /* The coolant over a drive. */
 memset(&c,0,sizeof c);
 assert(n57_check_coolant_verdict(&c,now)==N57_UNKNOWN);
 now+=100000;put(N57_COOLANT,20);n57_check_coolant(&c,&m,now);
 for(i=0;i<9*60;i+=10){now+=10000;put(N57_COOLANT,40);n57_check_coolant(&c,&m,now);}
 now+=10000;put(N57_COOLANT,88);n57_check_coolant(&c,&m,now);
 assert(c.warm && c.cold && n57_check_coolant_verdict(&c,now)==N57_GOOD);
 now+=10000;put(N57_COOLANT,65);n57_check_coolant(&c,&m,now);assert(n57_check_coolant_verdict(&c,now)==N57_LOOK);
 now+=120000;put(N57_COOLANT,65);n57_check_coolant(&c,&m,now);assert(n57_check_coolant_verdict(&c,now)==N57_UNKNOWN); /* another drive */
 /* The pull: starts with the pedal, lasts ten seconds. */
 n57_pull_arm(&p);put(N57_PEDAL,30);n57_pull_feed(&p,&m,now);assert(p.state==N57_PULL_ARMED);
 for(i=0;i<=100;i++){
  now+=100;put(N57_PEDAL,100);put(N57_MAP,1100+15.0*i);put(N57_BOOST_TARGET,1200+15.0*i);put(N57_RAIL,500+10.0*i);
  put(N57_RAIL_TARGET,520+10.0*i);put(N57_RPM,1500+27.0*i);put(N57_EGT,400+2.0*i);n57_pull_feed(&p,&m,now);
 }
 assert(p.state==N57_PULL_DONE && p.n[0]>90 && p.n[0]<=N57_PULL_POINTS && p.peak[N57_TRACE_BOOST]==2600 &&
        p.peak[N57_TRACE_RAIL]==1500 && p.exhaust==600 && p.rpm_from==1500 && p.rpm_to==4200);
 /* Lifting the foot ends it early. */
 n57_pull_arm(&p);for(i=0;i<40;i++){now+=100;put(N57_PEDAL,i<20?100:0);n57_pull_feed(&p,&m,now);}
 assert(p.state==N57_PULL_DONE);
 n57_pull_arm(&p);n57_pull_cancel(&p);assert(p.state==N57_PULL_OFF);
 puts("check: engine check, coolant, pull recorder OK");return 0;
}
