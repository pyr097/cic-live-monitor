#include "n57/tyres.h"
#include <string.h>
/* What BMW's own files for the control units say (RDC_E65, RDC_60, RDC_CAN, RDCKWP, RDC_01, RDC_03, RDCUDS): one block for
 * each wheel sensor, with the number of the sensor (4 bytes), its place, the pressure, the temperature and the pressure the
 * driver has confirmed. Which block belongs to which wheel varies, so the place decides. Pressures are absolute. The old
 * units, of the E60 and E65, have one byte of 25 mbar for each and one byte more in front; all others two bytes, in mbar.
 * F01, F07, F10, F12: 22 DC C1 to C4. Later ones: 22 DC D5 to D8. */
enum { KWP_NEW, KWP_OLD, UDS, UDS_F01, KINDS };
static const struct { unsigned char first,count; } block[KINDS]={{0x30,4},{0x10,5},{0xd5,4},{0xc1,4}};
#define ATMOSPHERE 1013
unsigned n57_tyre_request(const N57TyreScan *s,unsigned char out[3])
{
 unsigned id;
 if(s->off || s->kind>=KINDS)return 0;
 id=block[s->kind].first+s->at;
 if(s->kind>=UDS){out[0]=0x22;out[1]=0xdc;out[2]=(unsigned char)id;return 3;}
 out[0]=0x21;out[1]=(unsigned char)id;return 2;
}
/* A pressure in the reply, over that of the air. 0: not a sensible one, such as that of a sensor not heard yet. */
static float pressure(const unsigned char *b,int old)
{
 unsigned mbar=old?b[0]*25u:(unsigned)b[0]<<8|b[1];
 return mbar>=1500 && mbar<=6000?((float)mbar-ATMOSPHERE)/1000.0f:0.0f;
}
static int decode(const N57TyreScan *s,const unsigned char *b,unsigned n,unsigned *which,N57Tyre *out)
{
 unsigned char req[3];unsigned size=n57_tyre_request(s,req),old=s->kind==KWP_OLD;const unsigned char *place;int c;
 if(n<size+8u || b[0]!=req[0]+0x40 || memcmp(b+1,req+1,size-1u))return -1;
 memset(out,0,sizeof *out);
 b+=size;n-=size;place=b+(old?5:4);
 out->bar=pressure(place+1,(int)old);if(out->bar>0)out->has|=N57_TYRE_BAR;
 if(!old && n>=10u)out->target=pressure(place+4,0);else if(old && n>=9u)out->target=pressure(place+3,1);
 c=(signed char)place[old?2:3];
 if(*place>=N57_TYRES)return 0; /* the spare wheel, or a sensor not seen yet */
 /* A sensor that has not been heard since the car was started has zeroes. */
 if(c>=-40 && c<=120 && (c || out->has)){out->temp=(float)c;out->has|=N57_TYRE_TEMP;}
 *which=*place;return out->has!=0;
}
int n57_tyre_reply(N57TyreScan *s,int rc,const unsigned char *bytes,unsigned size,unsigned *which,N57Tyre *out)
{
 int got=rc==0?decode(s,bytes,size,which,out):-1;
 if(rc==0 && got>=0){s->found=1;s->silent=0;}
 else if(!s->found){
  if(rc==0 || rc==1){s->silent=0;s->at=0;if(++s->kind==KINDS)s->off=1;} /* it is there, but wants another request */
  else if(++s->silent>=2u){ /* perhaps it only knows the other protocol */
   s->silent=s->at=0;
   if(s->kind>=UDS)s->off=1;else s->kind=UDS;
  }
  return 0;
 }else if(rc!=0 && rc!=1 && ++s->silent>=2u*block[s->kind].count){s->off=1;return 0;}
 s->at=(s->at+1u)%block[s->kind].count;
 return got==1;
}
