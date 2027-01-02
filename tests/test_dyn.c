/* The stability control: requests of each generation, and what is made of the answers. */
#include "n57/dyn.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static int near(float a,double b){return fabs((double)a-b)<0.006;}
static void known(N57DynScan *s,unsigned index)
{
 unsigned char id[16]={0x5a,0x80},q[3];unsigned unit;N57Dyn d;
 memset(s,0,sizeof *s);assert(n57_dyn_request(s,1000,&unit,q)==2 && unit==0x29 && q[0]==0x1a && q[1]==0x80);
 id[10]=(unsigned char)(index>>8);id[11]=(unsigned char)index;assert(!n57_dyn_reply(s,0,id,sizeof id,1000,&d));
}
int main(void)
{
 N57DynScan s;N57Dyn d;unsigned char q[3],r[40];unsigned unit,i,n;uint32_t t=1000;
 /* E9x with xDrive: 24 degrees left, 18 bar, 0.33 g in a left bend, braking with 0.42 g. */
 known(&s,0x0bc1);memset(&d,0,sizeof d);memset(r,0,sizeof r);assert(n57_dyn_request(&s,t,&unit,q)==2 && q[0]==0x21 && q[1]==2);
 r[0]=0x61;r[1]=2;r[2]=240;r[6]=0x98;r[7]=4;r[8]=119;r[21]=0x68;r[22]=0xff; /* 240, 1176, 119, -152 */
 assert(n57_dyn_reply(&s,0,r,36,t,&d)==1 && d.has==15 && near(d.steer,24) && near(d.brake,17.99) && near(d.lat,0.329) && near(d.lon,-0.4205));
 assert(n57_dyn_request(&s,t,&unit,q)==2 && q[1]==1); /* then the wheels */
 memset(r,0,sizeof r);r[0]=0x61;r[1]=1;for(i=0;i<4;i++){r[2+2*i]=(unsigned char)(0xfb+i);r[3+2*i]=5;} /* 1531/64 m/s */
 assert(!n57_dyn_reply(&s,0,r,24,t,&d) && near(d.wheel[0],86.12) && d.has==31);
 assert(!n57_dyn_request(&s,t+20,&unit,q) && n57_dyn_request(&s,t+80,&unit,q)==2 && q[1]==2);
 for(i=0;i<8;i++){n57_dyn_request(&s,t+=2000,&unit,q);n57_dyn_reply(&s,2,r,0,t,&d);}
 /* Eight lost answers: it begins again, and never ends by itself. */
 assert(!s.off && !s.kind && !n57_dyn_request(&s,t+1000,&unit,q) && n57_dyn_request(&s,t+2100,&unit,q)==2 && q[0]==0x1a);
 /* Two lost answers at the beginning do not make an F series car of an E90. */
 {unsigned char id[16]={0x5a,0x80};id[10]=0x0b;id[11]=0xc6;memset(&s,0,sizeof s);
  for(i=0;i<9;i++){t+=3000;n=n57_dyn_request(&s,t,&unit,q);assert(i%3==2?n==3 && unit==0x1c && q[0]==0x22:n==2 && unit==0x29 && q[0]==0x1a);assert(!n57_dyn_reply(&s,i&1?2:-1,r,0,t,&d) && !s.kind && !s.off);}
  t+=3000;assert(n57_dyn_request(&s,t,&unit,q)==2);n57_dyn_reply(&s,0,id,sizeof id,t,&d);assert(s.index==0x0bc6 && n57_dyn_request(&s,t,&unit,q)==2 && q[0]==0x21 && q[1]==2);}
 /* E70 counts the steering the other way. */
 known(&s,0x0bc5);n57_dyn_request(&s,t,&unit,q);memset(r,0,sizeof r);r[0]=0x61;r[1]=2;r[2]=240;n57_dyn_reply(&s,0,r,36,t,&d);assert(near(d.steer,-24));
 /* The first E60: no sensor along the car, so its speed tells. */
 known(&s,0x0620);memset(&d,0,sizeof d);n57_dyn_request(&s,t,&unit,q);n57_dyn_reply(&s,0,r,36,t,&d);assert(!(d.has&N57_DYN_LON));
 for(i=0;i<2;i++){
  t+=i?400u:0u;s.item=2;memset(r,0,sizeof r);r[0]=0x61;r[1]=1;for(n=0;n<4;n++){unsigned v=i?1280u-64u:1280u;r[2+2*n]=(unsigned char)v;r[3+2*n]=(unsigned char)(v>>8);}
  n57_dyn_reply(&s,0,r,24,t,&d);
 }
 assert((d.has&N57_DYN_LON) && near(d.lon,-0.255)); /* 1 m/s less in 0.4 s */
 /* E8x, E9x and Z4. */
 known(&s,0x05b5);memset(&d,0,sizeof d);assert(n57_dyn_request(&s,t,&unit,q)==2 && q[1]==6);
 memset(r,0,sizeof r);r[0]=0x61;r[1]=6;r[6]=7;r[7]=8;r[10]=2;r[11]=0x25;r[14]=0xfe;r[15]=0xb6;r[25]=0;r[26]=42; /* 1800, 549, -330, 42 */
 assert(n57_dyn_reply(&s,0,r,36,t,&d)==1 && near(d.brake,18) && near(d.steer,23.99) && near(d.lat,-0.33) && near(d.lon,0.42));
 s.item=2;r[1]=7;r[2]=0x21;r[3]=0xfc;assert(!n57_dyn_reply(&s,0,r,24,t,&d) && near(d.wheel[0],87));
 known(&s,0x0030);assert(n57_dyn_request(&s,t,&unit,q)==2 && q[1]==6);
 /* A unit that is in no list: one way of asking, then the other, then nothing. */
 known(&s,0x7777);assert(!s.off && n57_dyn_request(&s,t,&unit,q)==2 && q[1]==2);n57_dyn_reply(&s,1,r,0,t,&d);
 assert(!s.off && n57_dyn_request(&s,t,&unit,q)==2 && q[1]==6);n57_dyn_reply(&s,1,r,0,t,&d);assert(s.off);
 /* F series: two units, one value for each request. */
 memset(&s,0,sizeof s);memset(&d,0,sizeof d);assert(n57_dyn_request(&s,t,&unit,q)==2);n57_dyn_reply(&s,1,r,0,t,&d);
 assert(n57_dyn_request(&s,t,&unit,q)==3 && unit==0x1c && q[0]==0x22 && q[1]==0xdb && q[2]==0xda);
 {static const unsigned char lat[]={0x62,0xdb,0xda,0x40,0x4f,0x1e,0x1e,0,1},lon[]={0x62,0xdb,0xdb,0xc0,0x80,0,0,0,1},bar[]={0x62,0xdb,0xe5,0,180,0,178,0,0,0,0},
  wheel[]={0x62,0xdb,0xe4,0x21,0xfc,0x21,0xfc,0x21,0xfc,0x21,0xfc,0x21,0xfc},steer[]={0x62,0xdb,0xd4,0xc1,0xc0,0,0,0};
  assert(!n57_dyn_reply(&s,0,lat,sizeof lat,t,&d) && near(d.lat,0.33));
  n=n57_dyn_request(&s,t,&unit,q);assert(n==3 && unit==0x1c && q[2]==0xdb);assert(n57_dyn_reply(&s,0,lon,sizeof lon,t,&d)==1 && near(d.lon,-0.408));
  for(i=0;i<3;i++){
   assert(n57_dyn_request(&s,t,&unit,q)==3 && unit==(q[2]==0xd4?0x1cu:0x29u));
   if(q[2]==0xe5)n57_dyn_reply(&s,0,bar,sizeof bar,t,&d);else if(q[2]==0xe4)n57_dyn_reply(&s,0,wheel,sizeof wheel,t,&d);else {assert(q[2]==0xd4);n57_dyn_reply(&s,0,steer,sizeof steer,t,&d);}
  }
  assert(d.has==31 && near(d.brake,18) && near(d.wheel[3],87) && near(d.steer,-24));}
 /* No steering angle there: only that is missing. No acceleration: nothing to show. */
 s.item=4;n57_dyn_reply(&s,1,r,0,t,&d);assert(!s.off);s.item=0;n57_dyn_reply(&s,1,r,0,t,&d);assert(s.off);
 puts("dynamics: requests and answers OK");return 0;
}
