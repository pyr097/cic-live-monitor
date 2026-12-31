#include "n57/tyres.h"
#include <string.h>
/* E-series, KWP: a block for each wheel, 61 <block> <4 bytes: number of the sensor> <3 bytes> <temperature>. The place of
 * the wheel is one of the three; where the pressure is has not been confirmed, so only the temperature is taken.
 * Requests from mr-perfekt/bmw-cic-tpms. F-series, UDS: 62 DC <D5..D8>, place, absolute pressure in mbar, temperature.
 * Request and layout from kvachakhia/bmw-cic-suite. */
enum { KWP_NEW, KWP_OLD, UDS, KINDS };
static const struct { unsigned char first,count,place; } block[KINDS]={{0x30,4,6},{0x10,5,7},{0xd5,4,7}};
unsigned n57_tyre_request(const N57TyreScan *s,unsigned char out[3])
{
 unsigned id;
 if(s->off || s->kind>=KINDS)return 0;
 id=block[s->kind].first+s->at;
 if(s->kind==UDS){out[0]=0x22;out[1]=0xdc;out[2]=(unsigned char)id;return 3;}
 out[0]=0x21;out[1]=(unsigned char)id;return 2;
}
static int decode(const N57TyreScan *s,const unsigned char *b,unsigned n,unsigned *which,N57Tyre *out)
{
 unsigned char req[3];int c;unsigned place=block[s->kind].place,size=n57_tyre_request(s,req);
 if(n<=size || b[0]!=req[0]+0x40 || memcmp(b+1,req+1,size-1u))return -1;
 memset(out,0,sizeof *out);
 if(s->kind==UDS){
  unsigned mbar;
  if(n<11)return -1;
  mbar=(unsigned)b[8]<<8|b[9];c=(signed char)b[10];
  if(mbar>=1500 && mbar<=6000){out->bar=((float)mbar-1013.0f)/1000.0f;out->has|=N57_TYRE_BAR;}
 }else{
  if(n<10)return -1;
  c=(signed char)b[9];
 }
 if(b[place]>=N57_TYRES)return 0; /* the spare wheel, or a sensor not seen yet */
 if(c>=-40 && c<=120){out->temp=(float)c;out->has|=N57_TYRE_TEMP;}
 *which=b[place];return out->has!=0;
}
int n57_tyre_reply(N57TyreScan *s,int rc,const unsigned char *bytes,unsigned size,unsigned *which,N57Tyre *out)
{
 int got=rc==0?decode(s,bytes,size,which,out):-1;
 if(rc==0 && got>=0){s->found=1;s->silent=0;}
 else if(!s->found){
  if(rc==0 || rc==1){s->silent=0;s->at=0;if(++s->kind==KINDS)s->off=1;} /* it is there, but wants another request */
  else if(++s->silent>=2u){ /* perhaps it only knows the other protocol */
   s->silent=s->at=0;
   if(s->kind==UDS)s->off=1;else s->kind=UDS;
  }
  return 0;
 }else if(rc!=0 && rc!=1 && ++s->silent>=2u*block[s->kind].count){s->off=1;return 0;}
 s->at=(s->at+1u)%block[s->kind].count;
 return got==1;
}
