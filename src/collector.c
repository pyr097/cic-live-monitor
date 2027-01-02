/* Reads the engine: a CFW job that runs while a view needs it. */
#include "n57/diag.h"
#include "n57/link.h"
#include "n57/place.h"
#include "n57/storage.h"
#include "n57/control.h"
#include "n57/dyn.h"
#include "n57/gear.h"
#include "n57/tyres.h"
#include <cicfw/app.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
static void diag_result(const char *operation,int rc,const N57Response *r)
{
 cfw_log("%s rc=%d nrc=%02X bytes=%u",operation,rc,r->nrc,r->size);
 if(rc<0 && r->size && r->size<=16u){ /* answered, but the value was not accepted: keep it */
  char raw[36];unsigned i;
  for(i=0;i<r->size;i++)sprintf(raw+i*2,"%02X",r->bytes[i]);
  cfw_log("%s rejected value, reply=%s",operation,raw);
 }
}
/* The last failure of each job, for the CSV log. Kept after a success: the log may be turned on later. */
typedef struct {char result[12],request[24];} ReadFault;
static void note_fault(ReadFault *f,N57Log *log,const N57Job *j,int rc,const N57Response *r)
{
 ReadFault now;const N57Step *a=j->step_count==2?&j->steps[1]:&j->read;unsigned i;
 if(rc==1)snprintf(now.result,sizeof now.result,"NRC %02X",r->nrc&255u);
 else strcpy(now.result,rc==2?"no reply":rc<0 && r->size?"bad reply":"failed");
 for(i=0;i<a->size && i<(sizeof now.request-1u)/2u;i++)sprintf(now.request+i*2,"%02X",a->request[i]);
 now.request[i*2]=0;
 if(!strcmp(f->result,now.result) && !strcmp(f->request,now.request))return;
 *f=now;
 if(log->open)n57_log_error(log,cfw_time_ms(),f->result,f->request);
}
/* Log which ECU answered: the diagnosis index only (KWP: with the variant), not the whole reply. */
static void log_identity(const N57Response *r,const char *profile)
{
 unsigned from=r->bytes[0]==0x5a?10u:3u,to=r->bytes[0]==0x5a?16u:6u,i;char hex[16]="";
 for(i=from;i<to && i<r->size;i++)sprintf(hex+(i-from)*2,"%02X",r->bytes[i]);
 cfw_log("ECU index=%s profile=%s",hex,profile);
}
/* Ask for the KWP (1A 80) and UDS (22 F1 50) identification in one session, which stays open on
   success. The shared service finds the route to the ECU. Result as n57_session_query. */
static int identify(N57Session *s,const N57Profile *p,int automatic,N57Response *r,int *kwp)
{
 static const unsigned char req[2][3]={{0x1a,0x80,0},{0x22,0xf1,0x50}},pre[2][3]={{0x5a,0x80,0},{0x62,0xf1,0x50}};
 unsigned protocols=automatic?3u:(p->version==3?1u:2u),k,nrc=0,usual=s->response_ms;int rc=-1,result=2;
 memset(r,0,sizeof *r);
 if(!n57_session_open_car(s,p->target)){
  s->response_ms=1000;
  for(k=0;k<2;k++){
   if(!(protocols&(1u<<k)))continue;
   rc=n57_session_query(s,req[k],k?3u:2u,pre[k],k?3u:2u,r);
   if(rc<=0)break;
   if(rc==1){result=1;nrc=r->nrc;}
  }
  s->response_ms=usual;*kwp=k==0;
  if(rc>0){rc=result;r->nrc=nrc;}
  if(rc)n57_session_close(s);
 }
 cfw_log("identify ECU=%02X rc=%d nrc=%02X %s bytes=%u",p->target,rc,r->nrc,rc?"-":(*kwp?"KWP":"UDS"),r->size);
 return rc;
}
#define SLOTS_SENT (N57_BOOST+3u+(N57_SIGNALS-N57_BATTERY))
/* A job that only gives battery current, temperature or charging target: not every engine ECU has them. */
static int optional_job(const N57Profile *p,unsigned job)
{
 unsigned i;
 for(i=0;i<p->count;i++)if(p->reads[i].job==job && p->reads[i].signal>=N57_BATT_A)return 1;
 return 0;
}
/* A job of a petrol engine for what only some have. An ECU that says nothing to it still gives the others. */
static int extra_job(const N57Profile *p,unsigned job)
{
 N57Mask extra=N57_BIT(N57_BOOST_TARGET)|N57_BIT(N57_RAIL)|N57_BIT(N57_RAIL_TARGET)|N57_BIT(N57_PEDAL)|N57_BIT(N57_WASTEGATE)|N57_BIT(N57_FUEL_LOW);
 unsigned i;
 for(i=0;i<p->count;i++)if(p->reads[i].signal>=N57_IGNITION && p->reads[i].signal<=N57_THROTTLE)break;
 if(i==p->count)return 0; /* a diesel */
 for(i=0;i<p->count;i++)if(p->reads[i].job==job && !(extra>>p->reads[i].signal&1u))return 0;
 return 1;
}
static N57Mask job_signals(const N57Profile *p,unsigned job)
{
 unsigned i;N57Mask mask=0;
 for(i=0;i<p->count;i++)if(p->reads[i].job==job)mask|=N57_BIT(p->reads[i].signal);
 return mask;
}
/* The number of cylinders is asked until it is known; then the corrections of those the engine does not have go. */
static void count_cylinders(N57Model *m)
{
 unsigned n=(unsigned)m->sample[N57_CYLINDERS].value;
 if(m->sample[N57_CYLINDERS].quality!=N57_VALID || n<3u || n>6u)return;
 m->available&=~(N57_RANGE(N57_CORR1+n,N57_IGNITION)|N57_BIT(N57_CYLINDERS));
}
/* The torque of some petrol ECUs still holds the friction of the engine. BMW counts it as a negative torque; whatever
 * the sign, it makes the torque smaller. */
static double without_friction(const N57Model *m,unsigned id,double value,uint32_t now)
{
 double loss=m->sample[N57_TORQUE_LOSS].value;
 return id==N57_TORQUE && n57_valid(m,N57_TORQUE_LOSS,now)?value-(loss<0?-loss:loss):value;
}
/* What was last sent of each slot. */
typedef struct {double value;uint32_t stamp,at;unsigned quality,once;} Sent;
/* A value goes out when it is new, and everything again once a second: a packet may have been lost, or the view has begun
 * anew. Goes on where the queue was full. */
static void publish(const N57Model *m,const char *status,const char *identity,unsigned *cursor,Sent sent[SLOTS_SENT],uint32_t now)
{
 unsigned burst=0,seen;
 for(seen=0;seen<SLOTS_SENT && burst<8u;seen++){
  char b[N57_WIRE_MAX];unsigned slot=*cursor,id=slot<N57_BOOST?slot:N57_BATTERY+slot-(N57_BOOST+3u);Sent *last=&sent[slot];
  int is_value=slot<N57_BOOST || slot>=N57_BOOST+3u;
  const N57Sample *rpm=&m->sample[N57_RPM],*torque=&m->sample[N57_TORQUE],*s=is_value?&m->sample[id]:NULL;
  int pair=rpm->quality==N57_VALID && torque->quality==N57_VALID &&
           rpm->stamp==torque->stamp && rpm->source==torque->source;
  *cursor=(slot+1u)%SLOTS_SENT;
  if((slot==N57_TORQUE && pair) || (is_value && !N57_LIVE(id)))continue; /* goes with the RPM; never shown */
  if(last->once && (uint32_t)(now-last->at)<1000u && (!s || (s->stamp==last->stamp && s->quality==last->quality && s->value==last->value)))continue;
  if(slot==N57_RPM && pair)snprintf(b,sizeof b,"N57/1 P %.9g %.9g %lu %u",rpm->value,torque->value,(unsigned long)rpm->stamp,rpm->source);
  else if(is_value)n57_wire_sample(b,sizeof b,id,s);
  else if(slot==N57_BOOST)snprintf(b,sizeof b,"N57/1 T %.95s",status);
  else if(slot==N57_BOOST+1 && !m->available)snprintf(b,sizeof b,"N57/1 I %.95s",identity);
  else if(slot==N57_BOOST+1)snprintf(b,sizeof b,"N57/1 CAP %llx %u %.95s",(unsigned long long)m->available,m->secondary,identity);
  else snprintf(b,sizeof b,"N57/1 LOGSTATE %u %u",m->logging,m->log_error);
  if(n57_link_send(N57_TO_VIEW,b)){*cursor=slot;break;}
  burst++;last->once=1;last->at=now;
  if(s){last->value=s->value;last->stamp=s->stamp;last->quality=s->quality;}
 }
}
/* The tyre unit, asked only while the Overview layout is in front: one request, then the engine goes on. */
typedef struct {N57TyreScan scan;uint32_t wanted,next;unsigned on,told;} Tyres;
static void read_tyres(Tyres *t,uint32_t now)
{
 unsigned char req[3];unsigned which=0,n,kind=t->scan.kind,at=t->scan.at;CfwCarStep step;static CfwCarReply r;N57Tyre v;int rc;
 if(!t->on || (uint32_t)(now-t->wanted)>1500u || (int32_t)(now-t->next)<0 || !(n=n57_tyre_request(&t->scan,req)))return;
 step.bytes=req;step.size=n;r.size=0;r.nrc=0;
 rc=cfw_car_query(N57_TYRE_UNIT,&step,1,0,600u,&r);
 now=cfw_time_ms();
 if(t->told<8u){ /* without the number of the sensor */
  char hex[40]="";unsigned i,from=rc==0?6u:0u;
  for(i=from;i<r.size && i<from+12u;i++)sprintf(hex+(i-from)*2u,"%02X",r.bytes[i]);
  cfw_log("tyres: request %02X%02X rc=%d nrc=%02X %s",req[0],n==3?req[2]:req[1],rc,r.nrc,rc>=0?hex:"");t->told++;
 }
 if(n57_tyre_reply(&t->scan,rc,r.bytes,r.size,&which,&v)){
  char b[N57_WIRE_MAX];
  snprintf(b,sizeof b,"N57/1 TYRE %u %u %.3f %.1f %lu %.3f",which,v.has,(double)v.bar,(double)v.temp,(unsigned long)now,(double)v.target);
  n57_link_send(N57_TO_VIEW,b);
 }
 if(t->scan.off)cfw_log("tyres: no tyre pressure monitor to read");
 t->next=now+(t->scan.found && !t->scan.at && t->scan.kind==kind && at?N57_TYRE_REST_MS:200u);
}
/* The gearbox, asked only while the Live tab or the Gearbox page is in front, and for no more than about a third of the time. */
typedef struct {N57GearScan scan;N57Gear gear;uint32_t wanted,next;unsigned on,fast,told;} Gearbox;
static void read_gearbox(Gearbox *t,uint32_t now)
{
 unsigned char req[3];unsigned n,kind=t->scan.kind;CfwCarStep step;static CfwCarReply r;int rc,fresh;uint32_t took;char b[N57_WIRE_MAX];
 if(!t->on || (uint32_t)(now-t->wanted)>1500u || (int32_t)(now-t->next)<0 || !(n=n57_gear_request(&t->scan,now,(int)t->fast,req)))return;
 step.bytes=req;step.size=n;r.size=0;r.nrc=0;
 rc=cfw_car_query(N57_GEAR_UNIT,&step,1,0,kind<2u?600u:300u,&r);
 took=cfw_time_ms()-now;now+=took;
 fresh=n57_gear_reply(&t->scan,rc,r.bytes,r.size,now,&t->gear);
 t->next=t->scan.hurry?now:now+2u*took;
 if(fresh){
  const N57Gear *g=&t->gear;
  snprintf(b,sizeof b,"N57/1 GEAR %u %u %u %u %u %u %.1f %lu %u %u",g->place,g->gear,g->mode,g->sport,g->converter,g->has_oil,(double)g->oil,(unsigned long)now,g->turbine,g->engine);
  n57_link_send(N57_TO_VIEW,b);
 }
 /* What the gearbox answers in P, R, N, D, D/S and M has not been seen in every car: the log shows it. */
 if(kind!=t->scan.kind || t->scan.off || (rc && t->told<20u) || (t->scan.changed && t->told<400u)){
  char hex[40]="";unsigned i;
  n57_gear_text(&t->scan,b,sizeof b);
  for(i=0;i<r.size && i<16u && rc==0;i++)sprintf(hex+i*2u,"%02X",r.bytes[i]);
  cfw_log("gearbox: request %02X%02X rc=%d nrc=%02X %lu ms %s",req[0],n==3?req[2]:req[1],rc,r.nrc,(unsigned long)took,hex);
  if(b[0])cfw_log("gearbox: %s -> %c gear %u mode %u sport %u",b,t->gear.place?(char)t->gear.place:'-',t->gear.gear,t->gear.mode,t->gear.sport);
  t->told++;
 }
 if(t->scan.off)cfw_log("gearbox: nothing to read");
}
/* The stability control, asked only while the G-force layout is in front: one request, then the engine goes on. */
typedef struct {N57DynScan scan;N57Dyn dyn;uint32_t wanted;unsigned on,told;} Dynamics;
static void read_dynamics(Dynamics *t,uint32_t now)
{
 unsigned char req[3];unsigned n,unit,kind=t->scan.kind,index=t->scan.index,turn;int fresh;CfwCarStep step;static CfwCarReply r;int rc;char b[N57_WIRE_MAX];
 if(!t->on || (uint32_t)(now-t->wanted)>1500u)return;
 for(turn=0;turn<2u;turn++){ /* both accelerations together, also where each has its own request */
  if(!(n=n57_dyn_request(&t->scan,now,&unit,req)))return;
  step.bytes=req;step.size=n;r.size=0;r.nrc=0;
  rc=cfw_car_query((uint8_t)unit,&step,1,0,kind?300u:600u,&r);now=cfw_time_ms();
  if(t->told<14u || t->scan.kind!=kind){
   char hex[68]="";unsigned i;
   for(i=0;i<r.size && i<33u && rc==0;i++)sprintf(hex+i*2u,"%02X",r.bytes[i]);
   cfw_log("dynamics: %02X request %02X%02X%02X rc=%d nrc=%02X %s",unit,req[0],req[1],n==3?req[2]:0u,rc,r.nrc,hex);t->told++;
  }
  fresh=n57_dyn_reply(&t->scan,rc,r.bytes,r.size,now,&t->dyn);
  /* What brought nothing is written on the screen, so that a photo is enough to see why. */
  if(rc){
   char why[12];
   if(rc==1)snprintf(why,sizeof why,"7F %02X",r.nrc&255u);else if(rc==2)strcpy(why,"--");else snprintf(why,sizeof why,"E%02X",r.nrc&255u);
   snprintf(b,sizeof b,"N57/1 DYNOTE %04X %02X %02X%02X: %s",index,unit,n==3?req[1]:req[0],n==3?req[2]:req[1],why);
   n57_link_send(N57_TO_VIEW,b);
  }
  if(fresh || t->scan.off){
   const N57Dyn *d=&t->dyn;t->dyn.has=t->scan.off?N57_DYN_NONE:t->dyn.has&~N57_DYN_NONE;
   snprintf(b,sizeof b,"N57/1 DYN %u %.3f %.3f %.1f %.1f %.1f %.1f %.1f %.1f %lu",d->has,(double)d->lat,(double)d->lon,(double)d->steer,(double)d->brake,
            (double)d->wheel[0],(double)d->wheel[1],(double)d->wheel[2],(double)d->wheel[3],(unsigned long)now);
   n57_link_send(N57_TO_VIEW,b);
   if(t->scan.off)cfw_log("dynamics: this car does not give them");
   return;
  }
  if(rc)return;
 }
}
/* CFW_DATA has a profile the user installed; CFW_ASSET the ones of the app. */
void n57_collect(void *unused)
{
 static N57Model m;static N57Profile profile;static N57Log log;static N57Response response;N57Control control;
 N57Session diag;
 char packet[N57_WIRE_MAX],status[96],identity[96],shown[96]="";
 uint32_t now,last_log=0,last_id=0,due[N57_PROFILE_READS];
 /* Per job: times the ECU answered that it does not have it. Kept while the same ECU answers. */
 unsigned char refused[N57_PROFILE_READS],known[64];unsigned known_size=0;
 /* switched: read the other way (direct or F303) since the profile's own way failed. silent: blocks
    in a row without a usable answer, on an ECU that never gave one. */
 unsigned char switched[N57_PROFILE_READS];unsigned silent=0;static ReadFault fault[N57_PROFILE_READS];
 unsigned char missed[N57_PROFILE_READS]; /* battery jobs: answers without a value, in a row */
 unsigned block_ok=0,block_mute=0; /* F303 worked once; F303 left without answer */
 /* length: data bytes of each job's own reply, known after its first read. */
 unsigned char length[N57_PROFILE_READS];N57Group group;unsigned group_limit=N57_GROUP_JOBS,group_failures=0;
 N57Mask need=~(N57Mask)0,known_mask=0;unsigned silence=0;unsigned page=0,ready=0,valid_profile,next=0,cursor=0,failures=0,retry_ms=0;
 int automatic,loaded;Tyres tyres;Gearbox gearbox;static Dynamics dynamics;static Sent sent[SLOTS_SENT];unsigned told_state=0;
 (void)unused;memset(&tyres,0,sizeof tyres);memset(&gearbox,0,sizeof gearbox);memset(&dynamics,0,sizeof dynamics);memset(sent,0,sizeof sent);
 n57_init(&m,0);m.available=0;memset(&log,0,sizeof log);memset(due,0,sizeof due);memset(refused,0,sizeof refused);
 memset(switched,0,sizeof switched);memset(fault,0,sizeof fault);memset(length,0,sizeof length);
 memset(missed,0,sizeof missed);
 memset(&group,0,sizeof group);memset(&control,0,sizeof control);
 n57_session_init(&diag);
 strcpy(status,"Falta perfil ECU verificado");strcpy(identity,"Sin identificacion verificada");
 /* A private profile in the data folder, or shipped with the app. */
 loaded=!load_profile(CFW_DATA,"dde.profile",&profile,status,sizeof status) ||
        !load_profile(CFW_ASSET,"dde.profile",&profile,status,sizeof status);
 valid_profile=loaded && profile.verified;
 automatic=valid_profile && profile.target==0x12;
 m.secondary=profile.target==0x13;
 if(!loaded){
  engine_ident_profile(&profile,0x12,1);
  automatic=valid_profile=1;
  strcpy(status,"Identificando ECU");
 }
 cfw_log("profile gate: %s",!loaded?status:(valid_profile?"accepted":"loaded but unverified"));
 if(!valid_profile)strcpy(status,"Falta perfil ECU verificado / no se consulta el motor");
 while(n57_collect_wanted()){
  int n,worked=0;now=cfw_time_ms();
  while(n57_link_recv(N57_TO_COLLECTOR,packet)>0 && n57_collect_wanted()){
   unsigned v,op,arg;unsigned long long wide;int used=0;uint32_t id;
   unsigned bank;
   if(sscanf(packet,"N57/1 PAGE %u %llx %u %n",&v,&wide,&bank,&used)==3 &&
      used && !packet[used] && v<N57_PAGES && bank<=1){
    if(v!=N57_SETTINGS && retry_ms>2000u)retry_ms=0;
    page=v;need=wide;
    if(bank!=m.secondary){
     unsigned kwp=profile.version==3;retry_ms=0;
     n57_session_close(&diag);
     memset(sent,0,sizeof sent);
     m.secondary=bank;m.available=0;ready=0;valid_profile=1;automatic=1;
     next=failures=cursor=0;last_id=now-5000u;
     memset(m.sample,0,sizeof m.sample);memset(due,0,sizeof due);
     known_size=0;
     strcpy(identity,"ECU");strcpy(status,"Identificando ECU");
     engine_ident_profile(&profile,0x12u+bank,kwp);
    }
    continue;
   }
   if(sscanf(packet,"N57/1 PAGE %u %llx %n",&v,&wide,&used)==2 && used && !packet[used] && v<N57_PAGES){page=v;need=wide;continue;}
   if(n57_place_read(&m,packet,now))continue;
   if(!strcmp(packet,"N57/1 TYRES")){tyres.wanted=now;tyres.on=1;continue;}
   if(!strcmp(packet,"N57/1 DYNAMICS")){dynamics.wanted=now;dynamics.on=1;continue;}
   if(!strncmp(packet,"N57/1 GEARBOX ",14)){gearbox.wanted=now;gearbox.on=1;gearbox.fast=packet[14]>='0' && packet[14]<='3'?(unsigned)(packet[14]-'0'):0;continue;}
  n=n57_command_accept(&control,packet,&id,&op,&arg);if(n<0)continue;
   if(n==1){
    if(op==N57_OP_LOG){
     if(!arg){n57_log_close(&log);m.logging=0;}
     else if(!log.open && !n57_log_open(&log,10000000u,100000000u)){
      unsigned j;m.logging=1;
      for(j=0;j<N57_PROFILE_READS;j++)if(fault[j].result[0])n57_log_error(&log,cfw_time_ms(),fault[j].result,fault[j].request);
     }
     else if(!log.open){m.log_error=1;strcpy(status,"Registro desactivado: error de escritura");}
    }else {
     if(log.open)n57_log_flush(&log);
     strcpy(status,n57_log_export()?"No se pudieron exportar registros":"Registros exportados a USB / CFW_DATA");
    }
   }
   snprintf(packet,sizeof packet,"N57/1 A %lu",(unsigned long)id);n57_link_send(N57_TO_VIEW,packet);
  }
  if(!n57_collect_wanted())break;
  if(ready && !diag.opened){
   ready=0;failures=0;last_id=cfw_time_ms();
   /* The last values stay until they expire: a quick reconnection does not blank the screen. */
   strcpy(status,"Conexion ECU perdida / reintentando identificacion");
  }
  if(valid_profile && !ready && (uint32_t)(now-last_id)>=retry_ms){
   int kwp=0;
   int r=identify(&diag,&profile,automatic,&response,&kwp);last_id=cfw_time_ms();
   /* In the background a car that does not answer is asked less often, to let it sleep. */
   silence=r?silence+1u:0u;
   retry_ms=page==N57_SETTINGS && silence>=5u?30000u:2000u;
   /* The answer decides the protocol; a matching installed profile is kept. */
   if(!r && automatic && (profile.version==3)!=kwp){engine_ident_profile(&profile,profile.target,kwp);known_size=0;}
   if(r)strcpy(status,r<0?"Servicio de diagnosis no disponible":"Sin respuesta de la ECU / poner contacto");
   else {
    const EngineDef *engine=engine_lookup(&response,profile.target);
    int same=known_size && known_size==response.size && !memcmp(known,response.bytes,known_size);
    if(!same)log_identity(&response,engine?engine->name:"-");
    strcpy(identity,"ECU");
    if(engine)snprintf(identity,sizeof identity,"%s / %s %s",engine->diesel?"DDE":"DME",engine->name,engine->family);
    if(same || engine_select(&profile,&response,engine)){
     if(!same){
      memset(refused,0,sizeof refused);memset(switched,0,sizeof switched);silent=0;memset(missed,0,sizeof missed);
      memset(fault,0,sizeof fault);block_ok=block_mute=0;memset(m.sample,0,sizeof m.sample);
      memset(length,0,sizeof length);memset(&group,0,sizeof group);group_limit=N57_GROUP_JOBS;group_failures=0;
      known_size=response.size<=sizeof known?response.size:0u;memcpy(known,response.bytes,known_size);
     }
     if(!engine)snprintf(identity,sizeof identity,"ECU / %.63s",profile.name);
     m.available=engine_signals(&profile,engine);
     {unsigned j;for(j=0;j<profile.job_count;j++)if(refused[j]>=2u && optional_job(&profile,j))m.available&=~job_signals(&profile,j);}
     group.defined=0;
     if(tyres.scan.off)memset(&tyres.scan,0,sizeof tyres.scan); /* perhaps it was only asleep */
     if(gearbox.scan.off)memset(&gearbox.scan,0,sizeof gearbox.scan);
     if(dynamics.scan.off){memset(&dynamics.scan,0,sizeof dynamics.scan);memset(&dynamics.dyn,0,sizeof dynamics.dyn);}
     automatic=0;ready=1;strcpy(status,"ECU identificada / valores de solo lectura");
    }else {m.available=0;valid_profile=0;n57_session_close(&diag);strcpy(status,"ECU sin perfil de lectura compatible");}
   }
  }else if(ready){
   unsigned checked,wanted[N57_PROFILE_READS],j,i;
   /* Export-only channels are read just while the CSV log runs. */
   N57Mask readable=m.available|(m.logging?N57_EXPORT_MASK:0),want=need;
   if(want&N57_BIT(N57_TORQUE))want|=N57_BIT(N57_TORQUE_LOSS);
   if(want&N57_RANGE(N57_CORR1,N57_IGNITION))want|=N57_BIT(N57_CYLINDERS);
   /* Read only what is on screen; with the CSV log on every signal is recorded. */
   for(j=0;j<profile.job_count;j++)wanted[j]=0xffffffffu;
   for(i=0;i<profile.count;i++){
    unsigned ms;j=profile.reads[i].job;
    if(refused[j]>=2u || !(readable & N57_BIT(profile.reads[i].signal)) ||
       !(m.logging || (want & N57_BIT(profile.reads[i].signal))))continue;
    ms=n57_interval(profile.reads[i].signal,page);if(ms<wanted[j])wanted[j]=ms;
   }
   for(checked=0;checked<profile.job_count;checked++){
    unsigned at=(next+checked)%profile.job_count,interval=wanted[at];
    if(interval!=0xffffffffu && (uint32_t)(now-due[at])>=interval &&
       n57_group_plan(&profile,at,wanted,length,group_limit,&group)>=2u){
     double values[N57_PROFILE_READS];unsigned char valid[N57_PROFILE_READS];int r;unsigned fresh=!group.defined;uint32_t stamp;
     memset(&response,0,sizeof response);
     r=n57_group_read(&diag,&profile,&group,values,valid,&response);stamp=cfw_time_ms();
     for(i=0;i<group.count;i++)due[group.job[i]]=stamp;
     next=(at+1u)%profile.job_count;worked=1;
     if(!r){
      failures=group_failures=0;
      for(i=0;i<profile.count;i++)if(valid[i] && (readable>>profile.reads[i].signal&1u))
       n57_sample(&m,profile.reads[i].signal,without_friction(&m,profile.reads[i].signal,values[i],stamp),stamp,N57_DIAG);
      count_cylinders(&m);
      break;
     }
     {char operation[40];snprintf(operation,sizeof operation,"group of %u values",group.count);diag_result(operation,r,&response);}
     group.defined=0;
     if(r!=1)failures++;
     /* The ECU may have lost the block or a reply may be missed: once is not a reason to change. */
     if((r==1 && response.nrc!=0x21 && fresh) || (r<0 && diag.opened) || ++group_failures>=2u){
      group_limit/=2u;group_failures=0;
      cfw_log("values per request limited to %u",group_limit<2u?1u:group_limit);
     }
     if(failures>=3u){n57_session_close(&diag);failures=0;} /* identified again in the next turn */
     break;
    }
    if(interval!=0xffffffffu && (uint32_t)(now-due[at])>=interval){
     double values[N57_PROFILE_READS];int r;
     memset(&response,0,sizeof response);
     r=n57_job_read(&diag,&profile,at,values,&response);
     if(profile.jobs[at].step_count)group.defined=0;
     /* Also when the value was out of range: the reply still tells its size. */
     if(diag.opened && (!r || r<0) && response.size>profile.jobs[at].read.prefix_size && response.size<=3u+255u &&
        !memcmp(response.bytes,profile.jobs[at].read.prefix,profile.jobs[at].read.prefix_size))
      length[at]=(unsigned char)(response.size-profile.jobs[at].read.prefix_size);
     due[at]=cfw_time_ms();next=(at+1u)%profile.job_count;
     for(i=0;i<profile.count;i++)if(profile.reads[i].job==at && !r && (readable>>profile.reads[i].signal&1u))
      n57_sample(&m,profile.reads[i].signal,without_friction(&m,profile.reads[i].signal,values[i],due[at]),due[at],N57_DIAG);
     count_cylinders(&m);
     if(r && optional_job(&profile,at)){
      /* Left alone: no reconnection. After three the value is hidden. */
      note_fault(&fault[at],&log,&profile.jobs[at],r,&response);
      /* Some ECUs refuse the dynamic block and give the same value directly. */
      if((r==1?response.nrc!=0x21:r==2 && !block_ok) && !switched[at] && profile.jobs[at].step_count &&
         profile.jobs[at].read.request[0]==0x22 && !n57_job_direct(&profile,at)){
       switched[at]=1;missed[at]=0;due[at]-=interval;next=at;
       cfw_log("diagnostic job %u refused rc=%d nrc=%02X: trying direct read",at,r,response.nrc);worked=1;break;
      }
      /* And others the other way round (F10 diesel). */
      if(r==1 && response.nrc!=0x21 && !switched[at] && !profile.jobs[at].step_count &&
         profile.jobs[at].read.request[0]==0x22 && !n57_job_dynamic(&profile,at)){
       switched[at]=1;missed[at]=0;due[at]-=interval;next=at;
       cfw_log("diagnostic job %u refused rc=%d nrc=%02X: trying dynamic block F303",at,r,response.nrc);worked=1;break;
      }
      if((r==1?response.nrc!=0x21:(r==2 || diag.opened)) && ++missed[at]>=3u){
       refused[at]=2;m.available&=~job_signals(&profile,at);
       cfw_log("diagnostic job %u: the engine ECU does not give this value, hidden",at);
      }
      worked=1;break;
     }
     if(!r)missed[at]=0;
     if(r)note_fault(&fault[at],&log,&profile.jobs[at],r,&response);
     else {
      /* This ECU gives the value outside F303 only: a group would fail too. */
      if(switched[at] && !profile.jobs[at].step_count){
       group_limit=1;
       /* F303 got no answer at all: do not wait for the timeouts of the other values. */
       if(block_mute && !block_ok)for(i=0;i<profile.job_count;i++)
        if(!switched[i] && profile.jobs[i].read.request[0]==0x22 && !n57_job_direct(&profile,i))switched[i]=1;
      }else if(profile.jobs[at].step_count && profile.jobs[at].read.request[0]==0x22){block_ok=1;silent=0;}
     }
     {
      int block=profile.jobs[at].step_count && profile.jobs[at].read.request[0]==0x22;
      int no=r==1 && (response.nrc==0x31 || response.nrc==0x11 || response.nrc==0x12 ||
                      ((block || switched[at]) && response.nrc!=0x21));
      if((r==2 || (r<0 && response.size)) && block && !block_ok)silent++;
      if(no || silent>=2u){
       /* The session is fine, so only this job changes. Each job changes its way once. */
       const char *way=block?"trying direct read":"trying dynamic block F303";
       int converted=!switched[at] && !(block?n57_job_direct(&profile,at):n57_job_dynamic(&profile,at));
       if(converted){switched[at]=1;if(block && r!=1)block_mute=1;}
       refused[at]=(unsigned char)(converted?0:refused[at]+1u);silent=0;failures=0;due[at]-=interval;if(converted)next=at;
       cfw_log("diagnostic job %u refused rc=%d nrc=%02X: %s",at,
               r,response.nrc,converted?way:refused[at]<2u?"one more try":"disabled");
       worked=1;break;
      }
     }
     if(r==2 && extra_job(&profile,at)){
      /* The other values must not wait for one that this ECU leaves without an answer. */
      if(++missed[at]>=3u){refused[at]=2;cfw_log("diagnostic job %u: no answer, not asked again",at);}
      worked=1;break;
     }
     /* r<0 with the session open: answered, but the value is out of range. The link is fine. */
     failures=r && !(r<0 && diag.opened)?failures+1u:0u;if(!r)refused[at]=0;
     if(r && failures<3u){
      char operation[40];snprintf(operation,sizeof operation,"diagnostic job %u (retry)",at);
      diag_result(operation,r,&response);
     }else if(r){failures=0;
      char operation[32];snprintf(operation,sizeof operation,"diagnostic job %u",at);
      diag_result(operation,r,&response);
      n57_session_close(&diag);ready=0;last_id=cfw_time_ms();
      strcpy(status,"Trabajo ECU rechazado / reintentando identificacion");
     }
     worked=1;break;
    }
   }
  }
  if(ready && diag.opened){read_tyres(&tyres,cfw_time_ms());read_gearbox(&gearbox,cfw_time_ms());read_dynamics(&dynamics,cfw_time_ms());}
  /* A new status, engine or log state goes out at once. */
  if(strcmp(shown,status)){strcpy(shown,status);cfw_log("status: %s",status);sent[N57_BOOST].once=0;}
  if(known_mask!=m.available || told_state!=(m.logging<<1|m.log_error)){
   known_mask=m.available;told_state=m.logging<<1|m.log_error;sent[N57_BOOST+1].once=sent[N57_BOOST+2].once=0;
  }
  now=cfw_time_ms();n57_tick(&m,now);publish(&m,status,identity,&cursor,sent,now);
  if(m.logging && (uint32_t)(now-last_log)>=1000u){
   if(n57_log_write(&log,&m,now)){m.logging=0;m.log_error=1;strcpy(status,"Registro detenido: almacenamiento no disponible");}
   last_log=now;
  }
  /* Back-to-back jobs while any is due; idle polling otherwise. */
  cfw_sleep_ms(worked?2u:(page==N57_SETTINGS && !m.logging?100u:20u));
 }
 n57_session_close(&diag);n57_log_close(&log);
}
