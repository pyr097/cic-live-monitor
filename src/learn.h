/* What is learned about each engine while it runs (N57Engine). Included by core.c. */
#define SUSTAINED 3u /* samples in a row: one wrong value changes nothing */
/* The ECU in the identity, "DDE / D73N57B0 N57", without the engines behind it. */
static int ecu_name(const N57Model *m,char out[24])
{
 const char *s=strstr(m->identity," / ");size_t n;
 if(!s || m->demo)return 0;
 s+=3;n=strcspn(s," ");
 if(!n || n>=24u)return 0;
 memcpy(out,s,n);out[n]=0;return 1;
}
static const N57Engine *engine_of(const N57Model *m)
{
 char name[24];unsigned i;
 if(ecu_name(m,name))for(i=0;i<m->engines;i++)if(!strcmp(m->engine[i].ecu,name))return m->engine+i;
 return NULL;
}
/* The same, made if it is new; the one not used for longest goes. */
static N57Engine *engine_mine(N57Model *m)
{
 const N57Engine *old=engine_of(m);N57Engine e;unsigned at;
 if(old && old==m->engine)return m->engine;
 memset(&e,0,sizeof e);
 if(old){e=*old;at=(unsigned)(old-m->engine);}
 else {
  if(!ecu_name(m,e.ecu))return NULL;
  at=m->engines<N57_ENGINES?m->engines++:N57_ENGINES-1u;
 }
 memmove(m->engine+1,m->engine,at*sizeof e);m->engine[0]=e;
 memset(m->above,0,sizeof m->above);m->oil_waits=0; /* another engine than before */
 return m->engine;
}
/* The first top that holds the value. All of them can be divided by four for the numbers of the Sport dials. */
static int step(const int *top,unsigned count,double value)
{
 unsigned i=0;
 while(i+1u<count && value>top[i])i++;
 return top[i];
}
static int power_top(double kw,unsigned unit)
{
 static const int metric[]={240,320,400,480,600},horses[]={300,400,500,600,800,1000};
 return unit==N57_POWER_KW?step(metric,5,kw):step(horses,6,kw*(unit==N57_POWER_CV?1.3596216173:1.3410220896));
}
static int torque_top(double nm,int feet)
{
 static const int metric[]={600,800,1000},pounds[]={440,600,800};
 return feet?step(pounds,3,nm*0.7375621493):step(metric,3,nm);
}
int n57_top(const N57Model *m,unsigned id)
{
 const N57Engine *e=engine_of(m);
 return id==N57_TORQUE?torque_top(e?e->torque:0,!strcmp(n57_display_unit(m,id),"lb-ft")):power_top(e?e->power:0,m->power);
}
/* The lowest of the last samples in a row that were all above the limit, or 0. */
static double sustained(N57Model *m,unsigned which,unsigned id,double limit,uint32_t now)
{
 const N57Sample *s=&m->sample[id];unsigned i;double low;
 if(!n57_valid(m,id,now) || s->value<=limit){m->above[which].count=0;return 0;}
 if(m->above[which].count && m->above[which].stamp==s->stamp)return 0;
 for(i=SUSTAINED-1u;i;i--)m->above[which].value[i]=m->above[which].value[i-1u];
 m->above[which].value[0]=low=s->value;m->above[which].stamp=s->stamp;
 if(++m->above[which].count<SUSTAINED)return 0;
 m->above[which].count=SUSTAINED;
 for(i=1;i<SUSTAINED;i++)if(m->above[which].value[i]<low)low=m->above[which].value[i];
 return low;
}
int n57_learn(N57Model *m,uint32_t now)
{
 N57Engine *e;double v;int changed=0;unsigned unit;
 if(!m->available || !(e=engine_mine(m)))return 0;
 v=sustained(m,0,N57_POWER,e->power,now);
 if(v>0)for(unit=0;unit<N57_POWER_UNITS;unit++)if(power_top(v,unit)!=power_top(e->power,unit)){e->power=(float)v;changed=1;break;}
 v=sustained(m,1,N57_TORQUE,e->torque,now);
 if(v>0 && (torque_top(v,0)!=torque_top(e->torque,0) || torque_top(v,1)!=torque_top(e->torque,1))){e->torque=(float)v;changed=1;}
 if(!e->boost && sustained(m,2,N57_BOOST,0.2,now)>0)e->boost=changed=1;
 if(e->oil!=N57_OIL_SEEN && n57_valid(m,N57_OIL_BAR,now)){
  int runs=n57_valid(m,N57_RPM,now) && m->sample[N57_RPM].value>500;
  if(m->sample[N57_OIL_BAR].value>=0.3){e->oil=N57_OIL_SEEN;changed=1;}
  else if(!runs)m->oil_waits=0;
  else if(!m->oil_waits){m->oil_waits=1;m->oil_since=now;}
  else if(e->oil==N57_OIL_ASK && (uint32_t)(now-m->oil_since)>=N57_OIL_WAIT_MS)e->oil=N57_OIL_NONE;
 }else m->oil_waits=0;
 return changed;
}
N57Mask n57_known(const N57Model *m,N57Mask mask)
{
 static const char *const both[]={"MSD80 ",NULL}; /* the N53 has no turbo, and the N54 names itself the same */
 const N57Engine *e=engine_of(m);
 if(is_ecu(m,both) && !(e && e->boost))mask&=~(N57_BIT(N57_BOOST_TARGET)|N57_BIT(N57_WASTEGATE));
 if(e && e->oil==N57_OIL_NONE)mask&=~N57_BIT(N57_OIL_BAR);
 return mask;
}
int n57_engines_write(const N57Model *m,char *out,size_t cap)
{
 unsigned i;int at=snprintf(out,cap,"N57ENGINES 1\n"),n;
 for(i=0;i<m->engines && at>=0 && (size_t)at<cap;i++){
  const N57Engine *e=m->engine+i;
  n=snprintf(out+at,cap-(size_t)at,"%s %.0f %.0f %u %u\n",e->ecu,(double)e->power,(double)e->torque,e->boost,e->oil==N57_OIL_SEEN);
  if(n<0)return -1;
  at+=n;
 }
 return at<0 || (size_t)at>=cap?-1:at;
}
int n57_engines_read(N57Model *m,const char *text)
{
 N57Engine e;int used;
 m->engines=0;
 if(strncmp(text,"N57ENGINES 1\n",13))return -1;
 for(text+=13;m->engines<N57_ENGINES;text+=used){
  memset(&e,0,sizeof e);used=0;
  if(sscanf(text,"%23s %f %f %u %u %n",e.ecu,&e.power,&e.torque,&e.boost,&e.oil,&used)!=5 || !used)break;
  if(!(e.power>=0 && e.power<=600 && e.torque>=0 && e.torque<=1000) || e.boost>1u || e.oil>1u)break;
  m->engine[m->engines++]=e;
 }
 return 0;
}
