/* The gearbox unit: which requests go out, and what is made of the answers of BMW's own files. */
#include "n57/gear.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static N57GearScan s;static N57Gear g;static uint32_t now;
static unsigned raw[256]; /* answers of the unit by request */
static int answer(int rc,const unsigned char *b,unsigned n){return n57_gear_reply(&s,rc,b,n,now,&g);}
/* Lets the time run, with a unit that answers from raw[]. Returns the requests. */
static unsigned drive(unsigned ms,int fast)
{
 unsigned char q[3],r[3];unsigned n,asked=0;uint32_t end=now+ms;
 for(;now<end;now+=20)if((n=n57_gear_request(&s,now,fast,q))){
  assert(n==2 && q[0]==0x21);r[0]=0x61;r[1]=q[1];r[2]=(unsigned char)raw[q[1]];asked++;assert(answer(0,r,3)==1);}
 return asked;
}
static void begin(unsigned index)
{
 unsigned char q[3],id[14]={0x5a,0x80};memset(&s,0,sizeof s);memset(&g,0,sizeof g);now+=1000;
 id[10]=(unsigned char)(index>>8);id[11]=(unsigned char)index;
 assert(n57_gear_request(&s,now,0,q)==2 && q[0]==0x1a && q[1]==0x80);assert(!answer(0,id,sizeof id));
}
int main(void)
{
 unsigned char q[3];unsigned i;char text[120];static N57Model m;
 /* A manual gearbox: nobody answers, and after four requests nobody is asked. */
 for(i=0;i<4;i++){now+=2000;assert(n57_gear_request(&s,now,1,q)==(i<2?2u:3u));answer(2,q,0);}
 now+=2000;assert(s.off && !n57_gear_request(&s,now,1,q));
 begin(0x0203);assert(s.off); /* a gearbox with other answers */
 /* GS19D, with a lever that has a gate for D/S and M. */
 begin(0x0204);raw[0x17]=8;raw[0x18]=8;raw[0x19]=1;raw[0x0a]=1;raw[0x0b]=0;raw[1]=128;
 drive(12000,0);assert(g.known && g.place=='P' && !g.gear && !g.sport && g.mode==N57_GEAR_NONE && g.has_oil && g.oil==88);
 raw[0x17]=raw[0x18]=5;raw[0x0a]=3;drive(6000,1);assert(g.place=='D' && g.gear==3 && g.mode==N57_GEAR_D && !g.sport && g.converter==0);
 raw[0x19]=3;drive(6000,1);assert(!g.sport); /* a sport program in D is the gearbox's own idea */
 raw[0x16]=16;drive(6000,1);assert(g.sport && g.mode==N57_GEAR_S);raw[0x16]=0; /* unless the Sport button is on */
 drive(6000,1);assert(!g.sport);raw[0x17]=0x1f;drive(700,1);assert(g.sport && g.mode==N57_GEAR_S);
 raw[0x19]=8;raw[0x0a]=4;raw[0x0b]=2;drive(3000,1);assert(g.sport && g.mode==N57_GEAR_M && g.gear==4 && g.converter==2);
 n57_gear_text(&s,text,sizeof text);assert(!strcmp(text,"lever=1F position=05 program=08 gear=04 converter=02 oil+40=80 buttons=00"));
 raw[0x17]=5;raw[0x19]=1;drive(1200,1);assert(!g.sport && g.mode==N57_GEAR_D);
 raw[0x18]=7;raw[0x17]=7;raw[0x0a]=7;drive(3000,1);assert(g.place=='R' && !g.gear);
 i=drive(10000,0);assert(i>=30 && i<=55);i=drive(10000,1);assert(i>=70 && i<=90); /* requests in 10 s */
 raw[5]=90;raw[6]=92;drive(2000,2);assert(g.turbine==2880 && g.engine==2944);drive(3000,1);assert(!g.turbine);
 /* One answer lost changes nothing; a refused request is not repeated. */
 now+=5000;assert(n57_gear_request(&s,now,1,q)==2);assert(!answer(2,q,0) && !s.off);
 now+=1000;assert(n57_gear_request(&s,now,1,q)==2);i=q[1];assert(!answer(1,q,0));
 for(i|=(now+=100)<<8;now<(i>>8)+2000;now+=20)if(n57_gear_request(&s,now,1,q)){unsigned char r[3]={0x61,q[1],0};assert(q[1]!=(i&255u));answer(0,r,3);}
 for(i=0;i<6;i++){now+=6000;assert(n57_gear_request(&s,now,1,q));answer(2,q,0);}
 assert(s.off);
 /* GS19B: other numbers, and the program tells D/S, once it was seen twice. */
 begin(0x0202);raw[0x17]=raw[0x18]=6;raw[0x19]=1;raw[0x0a]=2;raw[0x16]=0;drive(4000,1);assert(g.place=='D' && !g.sport);
 raw[0x19]=8;drive(4000,1);assert(!g.sport && g.mode==N57_GEAR_M);raw[0x19]=2;drive(3000,1);assert(g.sport);
 raw[0x19]=8;drive(4000,1);assert(g.sport && g.mode==N57_GEAR_M);raw[0x17]=raw[0x18]=9;drive(2000,1);assert(g.place=='P' && !g.sport);
 /* F series. */
 {static const unsigned char id[]={0x62,0xf1,0x50,0x0f,0x14,0xb0},lever[]={0x62,0xda,0x27,0,4},gear[]={0x62,0xda,0x2e,0,8},oil[]={0x62,0xda,0x12,0,136};
  memset(&s,0,sizeof s);now+=1000;n57_gear_request(&s,now,1,q);answer(1,q,0);assert(n57_gear_request(&s,now,1,q)==3 && q[1]==0xf1);answer(0,id,sizeof id);
  for(i=0;i<3;i++){now+=100;assert(n57_gear_request(&s,now,1,q)==3 && q[0]==0x22 && q[1]==0xda);
   assert(answer(0,q[2]==0x27?lever:q[2]==0x2e?gear:oil,5)==1);}
  assert(g.place=='D' && g.gear==8 && g.oil==88 && !g.sport);}
 /* The layout follows the lever, and a gearbox that went to sleep is no longer at D/S. */
 n57_init(&m,0);m.layout=1;m.gear=g;m.gear.stamp=100;m.gear.sport=1;n57_follow_gear(&m,100);assert(m.layout==N57_SPORT && n57_chosen_layout(&m)==1);
 n57_follow_gear(&m,100+2*N57_GEAR_MS);assert(m.layout==N57_SPORT);n57_follow_gear(&m,100+5*N57_GEAR_MS);assert(m.layout==1 && !m.layout_back);
 m.by_lever=0;m.gear.stamp=90000;n57_follow_gear(&m,90000);assert(m.layout==1);
 m.by_lever=1;n57_follow_gear(&m,90000);assert(m.layout==N57_SPORT);m.by_lever=0;n57_follow_gear(&m,90000);assert(m.layout==1);
 /* What a drive in D/S reached, the times in the gears and the warning. */
 n57_init(&m,0);m.gear.known=m.gear.has_oil=1;m.gear.place='D';m.gear.mode=N57_GEAR_S;
 for(i=0;i<300;i++){uint32_t t=1000+i*100;m.gear.stamp=t;m.gear.gear=i<100?2:3;m.gear.sport=i>=50 && i<280;m.gear.oil=i==200?126:90;
  n57_sample(&m,N57_RPM,3000,t,N57_DIAG);n57_sample(&m,N57_TORQUE,i==150?500:100,t,N57_DIAG);n57_derive(&m,t);n57_follow_gear(&m,t);n57_gear_keep(&m,t);
  assert((n57_warnings(&m,t,0)==N57_WARN_GEARBOX)==(i==200));assert(m.run.show==(i>=280));}
 assert(m.run.torque==500 && m.run.power>150 && m.run.oil==126 && m.run.ended-m.run.since==23000);
 assert(m.book.changes==1 && m.book.ms[2]==9900 && m.book.ms[3]==19900 && m.book.oil==126);
 n57_gear_keep(&m,m.run.ended+N57_RUN_SHOW_MS);assert(!m.run.show);
 assert(n57_first_warning(N57_WARN_GEARBOX|N57_WARN_TYRE)==N57_WARN_GEARBOX && n57_first_warning(N57_WARN_GEARBOX|N57_WARN_OIL)==N57_WARN_OIL);
 {double slip;assert(!n57_slip(&m,30900,&slip));m.gear.turbine=2880;assert(n57_slip(&m,30900,&slip) && slip==120);}
 puts("gearbox: GS19B, GS19D, F series, D/S, lost answers and the layout OK");return 0;
}
