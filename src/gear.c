#include "n57/gear.h"
#include <stdio.h>
#include <string.h>
/* What BMW's own files for GS19B and GS19D say, one byte each:
 *  21 17 lever     GS19D: 05 D, 06 N, 07 R, 1F gate for D/S and M, 20 M-, 21 M+; GS19B: 06 D, 07 N, 08 R, 09 P; 00 centre
 *  21 18 position  GS19D: 05 D, 06 N, 07 R, 08 P;   GS19B: 06 D, 07 N, 08 R, 09 P
 *  21 19 program   low half: 02 S, 03 XS, 08 by hand
 *  21 0A gear      1 to 6, 07 R          21 0B converter: 0 open, 1 regulating, 2 locked
 *  21 05 turbine speed, 21 06 engine speed: 32 rpm each
 *  21 01 oil       C + 40                21 16 buttons, 10 = Sport
 * F series (requests from the Gearbox Monitor of robfenlon, seen on an F10 and an F30): 22 DA27 lever 1 P, 2 R, 3 N, 4 D;
 * 22 DA2E gear 1 to 8, both in the second byte; 22 DA12 oil, C + 48 in two bytes; 22 DA2A turbine speed in two bytes. Nothing there tells D/S. */
enum { ASK_KWP, ASK_UDS, GS19D, GS19B, ZF8 };
enum { LEVER, POSITION, PROGRAM, GEAR, CONVERTER, OIL, BUTTONS, TURBINE, ENGINE };
static const unsigned char kwp[N57_GEAR_RAWS]={0x17,0x18,0x19,0x0a,0x0b,0x01,0x16,0x05,0x06};
static const unsigned short uds[N57_GEAR_RAWS]={0xda27,0,0,0xda2e,0,0xda12,0,0xda2a,0};
/* How often each is asked, in ms (0: not asked): on the Live tab, in the Sport layout, on the Gearbox page, on the other tabs. What begins
 * the Sport mode comes first: the lever with GS19D (first table), the program with GS19B; what they depend on is asked at once (hurry). */
static const unsigned short rest[2][4][N57_GEAR_RAWS]={
 {{200,2000,500,1000,10000,10000,2000,0,0},{300,2000,600,350,1500,5000,2000,0,0},{1000,2000,2000,500,1000,3000,5000,450,450},{500,3000,1500,1000,0,10000,3000,0,0}},
 {{1500,1000,200,1000,10000,10000,5000,0,0},{1500,1000,300,350,1500,5000,5000,0,0},{1000,2000,2000,500,1000,3000,5000,450,450},{3000,1500,500,1000,0,10000,5000,0,0}}};
#define NONE 0x100u

unsigned n57_gear_request(N57GearScan *s,uint32_t now,int mode,unsigned char out[3])
{
 unsigned i,best=N57_GEAR_RAWS;uint32_t most=0;
 if(s->off || (int32_t)(now-s->next)<0)return 0;
 if(s->kind==ASK_KWP){out[0]=0x1a;out[1]=0x80;return 2;}
 if(s->kind==ASK_UDS){out[0]=0x22;out[1]=0xf1;out[2]=0x50;return 3;}
 for(i=0;i<N57_GEAR_RAWS;i++){ /* the one that is late the most, measured by how often it is wanted */
  uint32_t gone=now-s->at[i],late,every=s->kind==ZF8 && i==LEVER?500u:rest[s->kind!=GS19D][mode<0 || mode>3?0:mode][i];
  if((s->refused>>i&1u) || (s->kind==ZF8 && !uds[i]))continue;
  if(s->hurry>>i&1u)late=0xffffffffu;
  else if(!every || (s->at[i] && gone<every))continue;
  else late=!s->at[i]?0xfffffffeu-i:gone>1000000u?100000000u:gone*100u/every;
  if(late>most){most=late;best=i;}
 }
 if(best==N57_GEAR_RAWS)return 0;
 s->item=best;s->hurry&=~(1u<<best);
 if(s->kind==ZF8){out[0]=0x22;out[1]=(unsigned char)(uds[best]>>8);out[2]=(unsigned char)uds[best];return 3;}
 out[0]=0x21;out[1]=kwp[best];return 2;
}
static int sporty(unsigned program){program&=15u;return program==2u || program==3u;}
/* All answers together. */
static void decode(const N57GearScan *s,N57Gear *g)
{
 unsigned lever=s->raw[LEVER],base=s->kind==GS19B?6u:5u,place=s->raw[POSITION],gear=s->raw[GEAR],by_hand;
 g->place=0;g->gear=0;
 if(s->kind==ZF8){
  g->place=lever>=1u && lever<=4u?"PRND"[lever-1u]:0;
  g->gear=g->place=='D' && gear>=1u && gear<=8u?gear:0;g->mode=g->place=='D'?N57_GEAR_D:N57_GEAR_NONE;
  g->sport=0;g->converter=3u;return;
 }
 if(place>=base && place<base+4u)g->place="DNRP"[place-base];
 if(gear>=1u && gear<=6u && g->place=='D')g->gear=gear;
 by_hand=s->raw[PROGRAM]!=NONE && (s->raw[PROGRAM]&15u)==8u;
 if(g->place!='D')g->sport=0;
 else if(s->kind==GS19D && lever>=0x1fu && lever<=0x21u)g->sport=1;
 /* In D the gearbox may take a sport program by itself: only with the Sport button of the car. */
 else if(s->kind==GS19D && lever==5u)g->sport=s->raw[BUTTONS]!=NONE && (s->raw[BUTTONS]&16u) && s->raw[PROGRAM]!=NONE && sporty(s->raw[PROGRAM]);
 /* A lever that springs back, or a unit that has no code for the gate: the program tells, once it said so twice.
  * Shifting by hand changes nothing: it is also possible in D. */
 else if(s->raw[PROGRAM]!=NONE && !by_hand && sporty(s->raw[PROGRAM])==sporty(s->program))g->sport=(unsigned)sporty(s->raw[PROGRAM]);
 g->mode=g->place!='D'?N57_GEAR_NONE:by_hand?N57_GEAR_M:g->sport?N57_GEAR_S:N57_GEAR_D;
 g->converter=s->raw[CONVERTER]<=2u?s->raw[CONVERTER]:3u;
}
/* An answer changed: what else decides if it is D/S is asked at once. */
static void hurry(N57GearScan *s,unsigned was)
{
 unsigned v=s->raw[s->item];
 if(s->kind==ZF8 || v==was || was==NONE)return;
 if(s->item==LEVER)s->hurry|=s->kind==GS19D && v>=0x1fu && v<=0x21u && s->raw[POSITION]==5u?0:1u<<POSITION|1u<<PROGRAM;
 else if(s->item==BUTTONS && ((v^was)&16u))s->hurry|=1u<<PROGRAM;
 else if(s->item==PROGRAM && sporty(v)!=sporty(was)){
  if(s->kind==GS19D && s->raw[LEVER]==5u)s->hurry|=1u<<BUTTONS;
  else if(s->kind==GS19D)s->at[PROGRAM]-=1000u; /* it has to say so twice */
 }
}
static void found(N57GearScan *s,unsigned kind)
{
 unsigned i;
 s->kind=kind;s->silent=s->tries=0;s->program=NONE;
 for(i=0;i<N57_GEAR_RAWS;i++){s->raw[i]=NONE;s->at[i]=0;}
}
int n57_gear_reply(N57GearScan *s,int rc,const unsigned char *b,unsigned size,uint32_t now,N57Gear *g)
{
 unsigned value;
 s->changed=0;s->next=now+30u;
 if(s->kind==ASK_KWP){
  if(rc==0 && size>=14u && b[0]==0x5a && b[1]==0x80){
   unsigned index=(unsigned)b[10]<<8|b[11];
   if(index==0x0204u)found(s,GS19D);
   else if(index==0x0202u)found(s,GS19B);
   else s->off=1; /* a gearbox of which nothing is known */
   return 0;
  }
  s->next=now+1000u;
  if(rc==1 || ++s->tries>=2u){s->kind=ASK_UDS;s->tries=0;s->next=now;}
  return 0;
 }
 if(s->kind==ASK_UDS){
  if(rc==0 && size>=6u && b[0]==0x62 && b[1]==0xf1 && b[2]==0x50){
   if(b[3]==0x0f && b[4]==0x14)found(s,ZF8);else s->off=1;
   return 0;
  }
  s->next=now+1000u;
  if(rc==1 || ++s->tries>=2u)s->off=1;
  return 0;
 }
 s->at[s->item]=now?now:1u;
 if(rc==1){s->refused|=1u<<s->item;return 0;}
 if(rc!=0){if(++s->silent>=6u)s->off=1;s->next=now+500u;return 0;}
 s->silent=0;
 if(s->kind==ZF8){
  if(size<5u || b[0]!=0x62 || ((unsigned)b[1]<<8|b[2])!=uds[s->item])return 0;
  if(s->item==OIL){unsigned t=(unsigned)b[3]<<8|b[4];value=t>=8u && t<=255u?t-8u:NONE;} /* as the others: C + 40 */
  else if(s->item==TURBINE)value=((unsigned)b[3]<<8|b[4])/32u&0xffu;
  else value=b[4];
 }else {
  if(size<3u || b[0]!=0x61 || b[1]!=kwp[s->item])return 0;
  value=b[2];
 }
 s->changed=s->raw[s->item]!=value;
 {unsigned was=s->raw[s->item];
  if(s->item==PROGRAM)s->program=was;
  s->raw[s->item]=value;hurry(s,was);}
 decode(s,g);
 if(s->item==OIL && value!=NONE && value>0 && value<=220u){
  g->oil=(float)value-40.0f;g->has_oil=1;
 }
 g->turbine=s->raw[TURBINE]!=NONE && now-s->at[TURBINE]<2000u?s->raw[TURBINE]*32u:0;
 g->engine=s->raw[ENGINE]!=NONE && now-s->at[ENGINE]<2000u?s->raw[ENGINE]*32u:0;
 if(s->item==TURBINE || s->item==ENGINE)s->changed=0; /* not for the log */
 g->known=1;g->stamp=now;return 1;
}
void n57_gear_text(const N57GearScan *s,char *out,size_t cap)
{
 static const char *const name[]={"lever","position","program","gear","converter","oil+40","buttons","turbine/32","engine/32"};unsigned i,n=0;
 if(!cap)return;
 out[0]=0;
 for(i=0;i<N57_GEAR_RAWS && n<cap;i++)if(s->raw[i]!=NONE && s->kind>ASK_UDS)n+=(unsigned)snprintf(out+n,cap-n,"%s%s=%02X",n?" ":"",name[i],s->raw[i]);
}
