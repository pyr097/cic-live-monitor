#include "n57/dyn.h"
#include <string.h>
/* What BMW's own files for the control units say. Positive is a left bend, steering to the left and accelerating.
 *  DSC of Bosch, E60 from 2005, E70, E83, E89, E9x with xDrive (DSC_60, DSC_60PP, DXC8, DXC8_P, DXC_70, DXC_83, DXC_90),
 *  low byte first:  21 02 steering 0.1 degrees, yaw, pressure 0.0153 bar, lateral 0.02713 m/s2 at 0, 2, 4, 6; along the car at 19
 *                   21 01 four wheels, 1/64 m/s
 *  DSC of E8x and E9x (DSC_87) and the Z4 E85 (DSC_85), high byte first:
 *                   21 06 pressure 0.01 bar at 4, steering 0.0437 degrees at 8, lateral 0.001 g at 12, along the car 0.01 g at 23
 *                   21 07 four wheels, 0.01 km/h
 *  F series: ICM    22 DBDA lateral, 22 DBDB along the car, in m/s2, 22 DBD4 steering in degrees: each a float
 *            DSC    22 DBE4 four wheels, 0.01 km/h; 22 DBE5 pressure of both circuits, 0.1 bar */
enum { ASK, BOSCH, DSC87, F_SERIES };
enum { LAT, LON, WHEELS, BRAKE, STEER };
enum { NO_LON=1u, TURNED=2u }; /* no sensor along the car: from the wheel speeds; steering counted the other way */
#define GRAVITY 9.80665f
static const unsigned short rest[2][N57_DYN_ITEMS]={{70,0,400,0,0},{90,90,500,250,300}};
static const unsigned short did[N57_DYN_ITEMS]={0xdbda,0xdbdb,0xdbe4,0xdbe5,0xdbd4};
unsigned n57_dyn_request(N57DynScan *s,uint32_t now,unsigned *unit,unsigned char out[3])
{
 unsigned i,best=N57_DYN_ITEMS,f=s->kind==F_SERIES;uint32_t most=0;
 if(s->off || (int32_t)(now-s->next)<0)return 0;
 *unit=N57_DSC_UNIT;
 if(s->kind==ASK){
  /* Every third time as on the F series, where the DSC may stay silent to the question of the E series. */
  if(s->tries%3u==2u){*unit=N57_ICM_UNIT;out[0]=0x22;out[1]=(unsigned char)(did[LAT]>>8);out[2]=(unsigned char)did[LAT];return 3;}
  out[0]=0x1a;out[1]=0x80;return 2;
 }
 for(i=0;i<N57_DYN_ITEMS;i++){
  uint32_t gone=now-s->at[i],late;
  if(!rest[f][i] || (s->refused>>i&1u))continue;
  if(!s->at[i])gone=60000u;
  if(gone<rest[f][i])continue;
  late=gone*100u/rest[f][i];
  if(best==N57_DYN_ITEMS || late>most){best=i;most=late;}
 }
 if(best==N57_DYN_ITEMS)return 0;
 s->item=best;
 if(!f){out[0]=0x21;out[1]=(unsigned char)(s->kind==BOSCH?(best==WHEELS?0x01:0x02):best==WHEELS?0x07:0x06);return 2;}
 if(best==LAT || best==LON || best==STEER)*unit=N57_ICM_UNIT;
 out[0]=0x22;out[1]=(unsigned char)(did[best]>>8);out[2]=(unsigned char)did[best];return 3;
}
static int low(const unsigned char *b){return (int)(short)(b[0]|b[1]<<8);}
static int high(const unsigned char *b){return (int)(short)(b[0]<<8|b[1]);}
static float real(const unsigned char *b)
{
 uint32_t v=(uint32_t)b[0]<<24|(uint32_t)b[1]<<16|(uint32_t)b[2]<<8|b[3];float f;memcpy(&f,&v,sizeof f);return f==f?f:1e9f;
}
/* A value that makes no sense is not shown. */
static void put(N57Dyn *d,unsigned what,float *to,float v,float most)
{
 if(v>=-most && v<=most){*to=v;d->has|=what;}else d->has&=~what;
}
static void wheels(N57Dyn *d,const unsigned char *b,int bosch)
{
 unsigned i;float v[4];
 for(i=0;i<4;i++){v[i]=bosch?(float)(b[2*i]|b[2*i+1]<<8)*0.05625f:(float)high(b+2*i)*0.01f;if(v[i]<0)v[i]=-v[i];}
 d->has&=~N57_DYN_WHEELS;
 for(i=0;i<4;i++)if(v[i]>320.0f)return;
 memcpy(d->wheel,v,sizeof v);d->has|=N57_DYN_WHEELS;
}
/* The change of the speed of the car. */
static void from_wheels(N57DynScan *s,N57Dyn *d,uint32_t now)
{
 float v=(d->wheel[0]+d->wheel[1]+d->wheel[2]+d->wheel[3])/4.0f/3.6f;uint32_t gone=now-s->speed_at;
 if(!(d->has&N57_DYN_WHEELS))return;
 if(s->speed_at && gone>=100u && gone<1500u)put(d,N57_DYN_LON,&d->lon,(v-s->speed)*1000.0f/(float)gone/GRAVITY,3);
 s->speed=v;s->speed_at=now?now:1u;
}
static void pressure(N57Dyn *d,float v){put(d,N57_DYN_BRAKE,&d->brake,v>-5.0f && v<0?0:v<0?1e9f:v,350);}
int n57_dyn_reply(N57DynScan *s,int rc,const unsigned char *b,unsigned size,uint32_t now,N57Dyn *d)
{
 unsigned f=s->kind==F_SERIES;
 if(s->kind==ASK){
  if(s->tries%3u==2u){
   s->tries++;
   if(rc==0 && size>=7u && b[0]==0x62 && ((unsigned)b[1]<<8|b[2])==did[LAT]){s->kind=F_SERIES;s->tries=0;s->next=now;}
   else s->next=now+2000u;
   return 0;
  }
  s->next=now+300u;
  if(rc==0 && size>=14u && b[0]==0x5a && b[1]==0x80){
   unsigned index=(unsigned)b[10]<<8|b[11];
   if((index&0xfff0u)==0x05b0u || index==0x0030u)s->kind=DSC87;
   else if((index&0xfff0u)==0x0bc0u || (index&0xfff0u)==0x0d10u || (index&0xfff0u)==0x0620u || (index&0xfff0u)==0x0020u)s->kind=BOSCH;
   else s->kind=BOSCH; /* not in the lists: see what it answers */
   s->index=index;s->tries=0;
   if(index==0x0620u || index==0x0621u || index==0x0020u || index==0x0021u)s->flags|=NO_LON;
   if(index==0x0bc5u || index==0x0bc8u || index==0x0d10u || index==0x0d11u)s->flags|=TURNED;
   s->next=now;return 0;
  }
  if(rc==1){s->kind=F_SERIES;s->next=now;s->tries=0;}else s->tries++;
  return 0;
 }
 s->at[s->item]=now?now:1u;
 if(rc==1){ /* it does not know this one */
  s->refused|=1u<<s->item;
  if(!f && s->item==LAT && !s->other && !s->heard){s->other=1;s->refused=0;s->flags=0;memset(s->at,0,sizeof s->at);s->kind=s->kind==BOSCH?DSC87:BOSCH;return 0;}
  if(s->item==LAT || (!f && s->item==LON))s->off=1;
  return 0;
 }
 if(rc!=0){
  s->next=now+(s->silent++>1u?500u:0u);
  if(s->silent>=8u){unsigned heard=s->heard;memset(s,0,sizeof *s);s->heard=heard;s->next=now+2000u;} /* from the beginning */
  return 0;
 }
 s->silent=0;s->heard=1;d->stamp=now;
 if(f){
  if(size<7u || b[0]!=0x62 || ((unsigned)b[1]<<8|b[2])!=did[s->item])return 0;
  b+=3;size-=3u;
  switch(s->item){
  case LAT:put(d,N57_DYN_LAT,&d->lat,real(b)/GRAVITY,3);return s->refused>>LON&1u;
  case LON:put(d,N57_DYN_LON,&d->lon,real(b)/GRAVITY,3);return 1;
  case STEER:put(d,N57_DYN_STEER,&d->steer,real(b),1000);return 0;
  case BRAKE:pressure(d,(float)(high(b)>high(b+2)?high(b):high(b+2))*0.1f);return 0;
  default:if(size>=8u)wheels(d,b,0);
  }
  return 0;
 }
 if(size<10u || b[0]!=0x61)return 0;
 b+=2;size-=2u;
 if(s->item==WHEELS){wheels(d,b,s->kind==BOSCH);if(s->flags&NO_LON)from_wheels(s,d,now);return 0;}
 if(s->kind==BOSCH){
  put(d,N57_DYN_STEER,&d->steer,(float)low(b)*(s->flags&TURNED?-0.1f:0.1f),1000);
  pressure(d,(float)low(b+4)*0.0153f);
  put(d,N57_DYN_LAT,&d->lat,(float)low(b+6)*0.02713f/GRAVITY,3);
  if(size>=21u && !(s->flags&NO_LON))put(d,N57_DYN_LON,&d->lon,(float)low(b+19)*0.02713f/GRAVITY,3);
  return 1;
 }
 pressure(d,(float)high(b+4)*0.01f);
 put(d,N57_DYN_STEER,&d->steer,(float)high(b+8)*0.0437f,1000);
 if(size>=14u)put(d,N57_DYN_LAT,&d->lat,(float)high(b+12)*0.001f,3);
 if(size>=25u)put(d,N57_DYN_LON,&d->lon,(float)high(b+23)*0.01f,3);
 return 1;
}
