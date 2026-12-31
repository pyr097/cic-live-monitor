/* The tyre unit: requests of each generation, and what is made of the answers. */
#include "n57/tyres.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
 N57TyreScan s;unsigned char q[3];unsigned which=9,i;N57Tyre t;
 static const unsigned char kwp[]={0x61,0x30,1,2,3,4,2,0x0d,0x55,24,0x0e,0x1d},old[]={0x61,0x10,1,2,3,4,0x66,1,0x86,0xfa,0x88},spare[]={0x61,0x11,1,2,3,4,0x66,4,0x55,20};
 static const unsigned char asleep[]={0x61,0x32,1,2,3,4,1,0,0,0,0x0e,0x1d},f01[]={0x62,0xdc,0xc1,1,2,3,4,0,0x0c,0xb0,18,0x0c,0xe4};
 static const unsigned char uds[]={0x62,0xdc,0xd5,1,2,3,4,3,0x0d,0x48,21},low[]={0x62,0xdc,0xd6,1,2,3,4,0,0,0,0x7f};
 /* Nobody there: a car with the flat tyre monitor. */
 memset(&s,0,sizeof s);
 for(i=0;i<4;i++){assert(n57_tyre_request(&s,q)==(i<2?2u:3u));assert(!n57_tyre_reply(&s,2,q,0,&which,&t));}
 assert(s.off && !n57_tyre_request(&s,q));
 /* E-series, the newest unit: 2.40 bar absolute at the wheel, 2.60 wanted. */
 memset(&s,0,sizeof s);assert(n57_tyre_request(&s,q)==2 && q[0]==0x21 && q[1]==0x30);
 assert(n57_tyre_reply(&s,0,kwp,sizeof kwp,&which,&t)==1 && which==2 && t.has==3 && t.temp==24 && s.found);
 assert(fabsf(t.bar-2.4f)<0.001f && fabsf(t.target-2.6f)<0.001f);
 assert(n57_tyre_request(&s,q)==2 && q[1]==0x31);assert(!n57_tyre_reply(&s,2,kwp,0,&which,&t) && !s.off); /* one answer lost */
 assert(n57_tyre_request(&s,q)==2 && q[1]==0x32);assert(!n57_tyre_reply(&s,0,kwp,sizeof kwp,&which,&t)); /* another block */
 assert(!n57_tyre_reply(&s,1,kwp,0,&which,&t) && s.at==0);
 for(i=0;i<8;i++)n57_tyre_reply(&s,2,kwp,0,&which,&t);
 assert(s.off);
 /* The one before it refuses those blocks and has its own, one of them for the spare wheel. */
 memset(&s,0,sizeof s);assert(!n57_tyre_reply(&s,1,kwp,0,&which,&t) && n57_tyre_request(&s,q)==2 && q[1]==0x10);
 assert(n57_tyre_reply(&s,0,old,sizeof old,&which,&t)==1 && which==1 && t.temp==-6);
 assert(fabsf(t.bar-2.337f)<0.001f && fabsf(t.target-2.387f)<0.001f);
 assert(!n57_tyre_reply(&s,0,spare,sizeof spare,&which,&t) && s.found);
 /* F-series. */
 memset(&s,0,sizeof s);n57_tyre_reply(&s,1,kwp,0,&which,&t);n57_tyre_reply(&s,1,kwp,0,&which,&t);
 assert(n57_tyre_request(&s,q)==3 && q[0]==0x22 && q[1]==0xdc && q[2]==0xd5);
 assert(n57_tyre_reply(&s,0,uds,sizeof uds,&which,&t)==1 && which==3 && t.has==3 && fabsf(t.bar-2.387f)<0.001f && t.temp==21);
 assert(!n57_tyre_reply(&s,0,low,sizeof low,&which,&t) && s.at==2); /* no value yet */
 /* F01, F10: the same data under other numbers. */
 memset(&s,0,sizeof s);for(i=0;i<3;i++)n57_tyre_reply(&s,1,kwp,0,&which,&t);
 assert(n57_tyre_request(&s,q)==3 && q[1]==0xdc && q[2]==0xc1);
 assert(n57_tyre_reply(&s,0,f01,sizeof f01,&which,&t)==1 && which==0 && t.has==3 && fabsf(t.bar-2.235f)<0.001f && t.temp==18);
 /* A sensor that has not been heard yet. */
 memset(&s,0,sizeof s);s.at=2;assert(!n57_tyre_reply(&s,0,asleep,sizeof asleep,&which,&t) && s.found);
 puts("tyres: requests and answers OK");return 0;
}
