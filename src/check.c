/* The engine check at idle and the recorder of a hard acceleration. */
#include "n57/check.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define LOST_MS 3000u       /* values missing for longer: the check starts again */
#define GAP_MS 60000u       /* coolant not read for longer: another drive */
#define SLOW_WARM_MS 900000u
#define START_PEDAL 80.0
#define LIFT_PEDAL 50.0
#define LIFT_MS 1000u

static const unsigned averaged[N57_AT]={N57_CORR1,N57_CORR2,N57_CORR3,N57_CORR4,N57_CORR5,N57_CORR6,
 N57_RAIL,N57_RAIL_TARGET,N57_MAP,N57_BOOST_TARGET,N57_DPF_DIFF,N57_ASH};

int n57_has_check(const N57Model *m)
{
 N57Mask need=N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT)|N57_BIT(N57_RAIL)|N57_BIT(N57_CORR1);
 return (m->available&need)==need;
}
int n57_has_pull(const N57Model *m)
{
 N57Mask need=N57_BIT(N57_RPM)|N57_BIT(N57_PEDAL)|N57_BIT(N57_MAP)|N57_BIT(N57_BOOST_TARGET);
 return (m->available&need)==need;
}
N57Mask n57_check_mask(void)
{
 N57Mask mask=N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT)|N57_BIT(N57_PEDAL)|N57_BIT(N57_REGEN);
 unsigned i;
 for(i=0;i<N57_AT;i++)mask|=N57_BIT(averaged[i]);
 return mask;
}
N57Mask n57_pull_mask(void)
{
 return N57_BIT(N57_RPM)|N57_BIT(N57_PEDAL)|N57_BIT(N57_MAP)|N57_BIT(N57_BOOST_TARGET)|
        N57_BIT(N57_RAIL)|N57_BIT(N57_RAIL_TARGET)|N57_BIT(N57_EGT);
}

static void restart(N57Check *c)
{
 memset(c->sum,0,sizeof c->sum);memset(c->n,0,sizeof c->n);memset(c->stamp,0,sizeof c->stamp);
}
void n57_check_start(N57Check *c)
{
 restart(c);c->state=N57_CHECK_WAIT;c->why=N57_WHY_DATA;c->lost=0;c->left=N57_CHECK_MS/1000u;c->serial++;
}
void n57_check_cancel(N57Check *c){if(c->state){c->state=N57_CHECK_NONE;c->serial++;}}

static void waiting(N57Check *c,unsigned why)
{
 if(c->state!=N57_CHECK_WAIT || c->why!=why)c->serial++;
 c->state=N57_CHECK_WAIT;c->why=why;restart(c);
}
static unsigned away(double value,double target)
{
 return target>0 && fabs(value-target)/target>N57_LIMIT_PRESSURE?N57_LOOK:N57_GOOD;
}
static void finish(N57Check *c,uint32_t now,uint32_t unix_time)
{
 unsigned i,mask_good=0,mask_look=0;
 c->has=0;
 for(i=0;i<N57_AT;i++)if(c->n[i]){c->value[i]=(float)(c->sum[i]/c->n[i]);c->has|=1u<<i;}
 memset(c->verdict,0,sizeof c->verdict);
 for(i=0;i<6;i++)if(c->has>>(N57_AT_CORR+i)&1u){
  if(fabs((double)c->value[i])>N57_LIMIT_CORRECTION)c->verdict[N57_ITEM_INJECTORS]=N57_LOOK;
  else if(!c->verdict[N57_ITEM_INJECTORS])c->verdict[N57_ITEM_INJECTORS]=N57_GOOD;
 }
 if((c->has>>N57_AT_RAIL&3u)==3u)c->verdict[N57_ITEM_RAIL]=away(c->value[N57_AT_RAIL],c->value[N57_AT_RAIL_TARGET]);
 if((c->has>>N57_AT_BOOST&3u)==3u)c->verdict[N57_ITEM_BOOST]=away(c->value[N57_AT_BOOST],c->value[N57_AT_BOOST_TARGET]);
 if(c->has>>N57_AT_DPF&1u)c->verdict[N57_ITEM_DPF]=c->value[N57_AT_DPF]>N57_LIMIT_DPF?N57_LOOK:N57_GOOD;
 c->verdict[N57_ITEM_COOLANT]=n57_check_coolant_verdict(c,now);
 for(i=0;i<N57_ITEMS;i++){
  if(c->verdict[i]==N57_GOOD)mask_good|=1u<<i;
  if(c->verdict[i]==N57_LOOK)mask_look|=1u<<i;
 }
 memmove(c->record+1,c->record,(N57_CHECKS-1u)*sizeof c->record[0]);
 c->record[0].time=unix_time;c->record[0].good=mask_good;c->record[0].look=mask_look;
 if(c->count<N57_CHECKS)c->count++;
 c->done=1;c->state=N57_CHECK_NONE;c->serial++;
}
int n57_check_feed(N57Check *c,const N57Model *m,double speed,uint32_t now,uint32_t unix_time)
{
 unsigned i,left;int missing;
 if(c->state==N57_CHECK_NONE)return 0;
 missing=!n57_valid(m,N57_RPM,now) || !n57_valid(m,N57_COOLANT,now) || !n57_valid(m,N57_RAIL,now) ||
         !n57_valid(m,N57_CORR1,now);
 if(n57_valid(m,N57_RPM,now) && m->sample[N57_RPM].value<400){waiting(c,N57_WHY_ENGINE);return 0;}
 if(missing){
  /* A late reply now and then does not spoil the check. */
  if(!c->lost)c->lost=now?now:1u;
  if(c->state==N57_CHECK_WAIT || (uint32_t)(now-c->lost)>=LOST_MS)waiting(c,N57_WHY_DATA);
  return 0;
 }
 c->lost=0;
 if(m->sample[N57_COOLANT].value<N57_LIMIT_WARM){waiting(c,N57_WHY_COLD);return 0;}
 if(m->sample[N57_RPM].value>1000 || speed>1.0 ||
    (n57_valid(m,N57_PEDAL,now) && m->sample[N57_PEDAL].value>2)){waiting(c,N57_WHY_IDLE);return 0;}
 if(n57_valid(m,N57_REGEN,now) && m->sample[N57_REGEN].value>=0.5){waiting(c,N57_WHY_REGEN);return 0;}
 if(c->state==N57_CHECK_WAIT){c->state=N57_CHECK_MEASURE;c->began=now;c->left=N57_CHECK_MS/1000u;restart(c);c->serial++;}
 for(i=0;i<N57_AT;i++){
  unsigned id=averaged[i];
  if(!n57_valid(m,id,now) || (c->n[i] && c->stamp[i]==m->sample[id].stamp))continue;
  c->stamp[i]=m->sample[id].stamp;c->sum[i]+=m->sample[id].value;c->n[i]++;
 }
 if((uint32_t)(now-c->began)>=N57_CHECK_MS){finish(c,now,unix_time);return 1;}
 left=(N57_CHECK_MS-(uint32_t)(now-c->began)+999u)/1000u;
 if(left!=c->left){c->left=left;c->serial++;}
 return 0;
}

void n57_check_coolant(N57Check *c,const N57Model *m,uint32_t now)
{
 double v;unsigned was;
 if(!n57_valid(m,N57_COOLANT,now))return;
 v=m->sample[N57_COOLANT].value;
 if(c->seen && (uint32_t)(now-c->coolant_at)>=GAP_MS)c->seen=c->cold=c->warm=c->dropped=0;
 was=c->cold|c->warm<<1|c->dropped<<2;
 c->seen=1;c->coolant_at=now;c->coolant=(float)v;
 if(v<50){ /* cold: seen from the start of this drive */
  if(!c->cold || c->warm){c->cold=1;c->cold_at=now;}
  c->warm=c->dropped=0;
 }
 if(v>=N57_LIMIT_WARM && !c->warm){c->warm=1;c->warm_at=now;}
 if(c->warm && v<N57_LIMIT_WARM-5)c->dropped=1;
 if(was!=(c->cold|c->warm<<1|c->dropped<<2))c->serial++;
}
unsigned n57_check_coolant_verdict(const N57Check *c,uint32_t now)
{
 if(!c->seen)return N57_UNKNOWN;
 if(c->dropped)return N57_LOOK;
 if(c->warm)return N57_GOOD;
 if(c->cold && (uint32_t)(now-c->cold_at)>=SLOW_WARM_MS)return N57_LOOK;
 return N57_UNKNOWN;
}

int n57_check_read(N57Check *c,const char *text)
{
 unsigned long time;unsigned good,look;int used=0;
 c->count=0;
 if(strncmp(text,"N57CHECK 1\n",11))return -1;
 text+=11;
 while(c->count<N57_CHECKS && sscanf(text,"%lu %u %u\n%n",&time,&good,&look,&used)==3 && used){
  if(good>>N57_ITEMS || look>>N57_ITEMS)break;
  c->record[c->count].time=(uint32_t)time;c->record[c->count].good=good;c->record[c->count].look=look;c->count++;
  text+=used;used=0;
 }
 c->serial++;
 return 0;
}
int n57_check_write(const N57Check *c,char *out,size_t cap)
{
 unsigned i;int n=snprintf(out,cap,"N57CHECK 1\n");
 for(i=0;i<c->count && n>0 && (size_t)n<cap;i++)
  n+=snprintf(out+n,cap-(size_t)n,"%lu %u %u\n",(unsigned long)c->record[i].time,c->record[i].good,c->record[i].look);
 return n>0 && (size_t)n<cap?n:-1;
}

void n57_pull_arm(N57Pull *p)
{
 unsigned serial=p->serial;
 memset(p,0,sizeof *p);p->state=N57_PULL_ARMED;p->serial=serial+1u;
}
void n57_pull_cancel(N57Pull *p)
{
 if(p->state==N57_PULL_ARMED || p->state==N57_PULL_RUNNING){p->state=N57_PULL_OFF;p->serial++;}
}
void n57_pull_feed(N57Pull *p,const N57Model *m,uint32_t now)
{
 static const unsigned traced[N57_TRACES]={N57_MAP,N57_BOOST_TARGET,N57_RAIL,N57_RAIL_TARGET};
 unsigned i,left;uint32_t gone;int pedal=n57_valid(m,N57_PEDAL,now);
 if(p->state==N57_PULL_ARMED){
  if(!pedal || m->sample[N57_PEDAL].value<START_PEDAL)return;
  p->state=N57_PULL_RUNNING;p->began=now;p->released=0;p->left=N57_PULL_MS/1000u;p->serial++;
  p->exhaust=p->rpm_from=p->rpm_to=-1;
  for(i=0;i<N57_TRACES;i++){p->n[i]=0;p->peak[i]=-1;}
 }
 if(p->state!=N57_PULL_RUNNING)return;
 gone=now-p->began;
 for(i=0;i<N57_TRACES;i++){
  unsigned id=traced[i];const N57Sample *s=&m->sample[id];uint32_t at;
  if(!n57_valid(m,id,now) || (p->n[i] && p->stamp[i]==s->stamp) || p->n[i]>=N57_PULL_POINTS)continue;
  p->stamp[i]=s->stamp;
  at=(int32_t)(s->stamp-p->began)>0?s->stamp-p->began:0; /* the value before the start stands at zero */
  if(at>N57_PULL_MS)continue;
  p->point[i][p->n[i]].ms=(uint16_t)at;p->point[i][p->n[i]].value=(float)s->value;p->n[i]++;
  if((float)s->value>p->peak[i])p->peak[i]=(float)s->value;
 }
 if(n57_valid(m,N57_EGT,now) && (float)m->sample[N57_EGT].value>p->exhaust)p->exhaust=(float)m->sample[N57_EGT].value;
 if(n57_valid(m,N57_RPM,now)){
  float rpm=(float)m->sample[N57_RPM].value;
  if(p->rpm_from<0 || rpm<p->rpm_from)p->rpm_from=rpm;
  if(rpm>p->rpm_to)p->rpm_to=rpm;
 }
 if(!pedal || m->sample[N57_PEDAL].value<LIFT_PEDAL){if(!p->released)p->released=now?now:1u;}
 else p->released=0;
 if(gone>=N57_PULL_MS || (p->released && (uint32_t)(now-p->released)>=LIFT_MS)){p->state=N57_PULL_DONE;p->serial++;return;}
 left=(N57_PULL_MS-gone+999u)/1000u;
 if(left!=p->left){p->left=left;p->serial++;}
}
