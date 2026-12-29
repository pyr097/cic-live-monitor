#include "n57/watch.h"
#include "n57/i18n.h"
#include <stdio.h>
#include <string.h>

#define SETTLE_MS 15000u /* the distance since regeneration is read every 5 s */

void n57_dpf_clear(N57Dpf *d){memset(d,0,sizeof *d);d->km=-1;}

static void add(N57Dpf *d,const N57Regen *r)
{
 memmove(d->regen+1,d->regen,(N57_REGENS-1u)*sizeof *r);
 d->regen[0]=*r;if(d->count<N57_REGENS)d->count++;
}
int n57_dpf_write(const N57Dpf *d,char *out,size_t cap)
{
 unsigned i;int n,at;
 at=snprintf(out,cap,"N57DPF 1\nkm %.0f\n",(double)d->km);
 if(at<0 || (size_t)at>=cap)return -1;
 for(i=0;i<d->count+d->open;i++){
  const N57Regen *r=i<d->count?&d->regen[d->count-1u-i]:&d->current; /* oldest first */
  n=snprintf(out+at,cap-(size_t)at,"%s %lu %.0f %.0f %.1f %.1f %u\n",i<d->count?"regen":"open",(unsigned long)r->time,
             (double)r->km,(double)r->minutes,(double)r->soot_from,(double)r->soot_to,r->kind);
  if(n<0 || (size_t)(at+n)>=cap)return -1;
  at+=n;
 }
 for(i=0;i<d->soots;i++){
  n=snprintf(out+at,cap-(size_t)at,"soot %.1f\n",(double)d->soot[d->soots-1u-i]);
  if(n<0 || (size_t)(at+n)>=cap)return -1;
  at+=n;
 }
 return at;
}
int n57_dpf_read(N57Dpf *d,const char *text)
{
 const char *p=text;
 n57_dpf_clear(d);
 if(strncmp(p,"N57DPF 1\n",9))return -1;
 for(p+=9;*p;){
  char word[8];int used=0;
  if(sscanf(p,"%7s %n",word,&used)!=1 || !used)break;
  p+=used;used=0;
  if(!strcmp(word,"km") || !strcmp(word,"soot")){
   float v;
   if(sscanf(p,"%f %n",&v,&used)!=1 || !used)break;
   if(*word=='k')d->km=v;
   else {memmove(d->soot+1,d->soot,(N57_SOOTS-1u)*sizeof v);d->soot[0]=v;if(d->soots<N57_SOOTS)d->soots++;}
  }else{
   N57Regen r;unsigned long t;
   if(sscanf(p,"%lu %f %f %f %f %u %n",&t,&r.km,&r.minutes,&r.soot_from,&r.soot_to,&r.kind,&used)!=6 || !used || r.kind>N57_REGEN_UNSEEN)break;
   r.time=(uint32_t)t;
   if(!strcmp(word,"open")){d->current=r;d->open=1;}else add(d,&r);
  }
  p+=used;
 }
 return 0;
}
N57Mask n57_watch_mask(const N57Model *m)
{
 N57Mask mask=0;
 if(m->popups&N57_POP_DPF)mask|=N57_BIT(N57_REGEN)|N57_BIT(N57_SOOT)|N57_BIT(N57_REGEN_DISTANCE);
 if(m->popups&N57_POP_WARN){
  if(m->limits[0]>0)mask|=N57_BIT(N57_COOLANT);
  if(m->limits[1]>0)mask|=N57_BIT(N57_OIL);
 }
 if(m->popups&N57_POP_WARM)mask|=N57_BIT(N57_OIL);
 if(mask)mask|=N57_BIT(N57_COOLANT); /* the engine check follows it over the drive */
 return mask; /* what the engine does not have is left out by the reader */
}
static float value(const N57Model *m,unsigned id,uint32_t now){return n57_valid(m,id,now)?(float)m->sample[id].value:-1.0f;}
static void close_regen(N57Watch *w,N57Dpf *d,const N57Model *m,uint32_t now)
{
 float km=value(m,N57_REGEN_DISTANCE,now);
 d->current.soot_to=value(m,N57_SOOT,now);
 d->current.kind=km>=0 && km<10?N57_REGEN_DONE:N57_REGEN_STOPPED; /* the ECU counts from zero after a full one */
 add(d,&d->current);d->open=0;d->serial++;
 if(km>=0)d->km=km;
 if(m->popups&N57_POP_DPF)w->pending|=1u<<(d->regen[0].kind==N57_REGEN_DONE?N57_SAY_REGEN_DONE:N57_SAY_REGEN_STOPPED);
 w->ending=0;
}
static int filter(N57Watch *w,N57Dpf *d,const N57Model *m,uint32_t now,uint32_t unix_time)
{
 float km=value(m,N57_REGEN_DISTANCE,now),soot=value(m,N57_SOOT,now);
 int regen=n57_valid(m,N57_REGEN,now)?m->sample[N57_REGEN].value>=0.5:-1,save=0;
 if(regen==1 && !w->on){
  w->on=1;w->ending=0;w->began=now;
  if(!d->open){
   d->open=1;d->current.time=unix_time;d->current.km=km>=0?km:d->km;d->current.minutes=0;
   d->current.soot_from=soot;d->current.soot_to=-1;d->current.kind=N57_REGEN_STOPPED;save=1;d->serial++;
  }
  w->pending&=~(1u<<N57_SAY_REGEN_DONE|1u<<N57_SAY_REGEN_STOPPED);
  if(m->popups&N57_POP_DPF)w->pending|=1u<<N57_SAY_REGEN;
 }
 if(regen==1){
  if((uint32_t)(now-w->began)>=60000u){d->current.minutes+=1;w->began+=60000u;save=1;} /* kept if the car is switched off */
 }
 if(regen==0 && (w->on || (d->open && !w->ending))){ /* ended now, or while the app was not there */
  w->on=0;w->ending=1;w->ended=now;w->pending&=~(1u<<N57_SAY_REGEN);
 }
 if(w->ending && ((km>=0 && km<10) || (uint32_t)(now-w->ended)>=SETTLE_MS)){close_regen(w,d,m,now);save=1;}
 if(km>=0 && !w->on && !w->ending && !d->open){
  if(d->km>=0 && km<d->km-3 && km<d->km/2){ /* a regeneration the app did not see */
   N57Regen r={0,0,0,-1,-1,N57_REGEN_UNSEEN};
   r.km=d->km;r.minutes=-1;add(d,&r);d->serial++;save=1;d->km=km;
  }else if(d->km<0 || km-d->km>=5 || km<d->km){d->km=km;save=1;d->serial++;}
 }
 if(soot>=0 && !w->soot_taken && regen==0){
  w->soot_taken=1;memmove(d->soot+1,d->soot,(N57_SOOTS-1u)*sizeof soot);d->soot[0]=soot;
  if(d->soots<N57_SOOTS)d->soots++;
  d->serial++;save=1;
 }
 return save;
}
static void limit(N57Watch *w,const N57Model *m,unsigned id,unsigned index,unsigned say,uint32_t now)
{
 double top=m->limits[index],v;
 if(!(m->popups&N57_POP_WARN) || top<=0){w->hot&=~(1u<<index);w->pending&=~(1u<<say);return;}
 if(!n57_valid(m,id,now))return;
 v=m->sample[id].value;
 if(v>top && !(w->hot>>index&1u)){w->hot|=1u<<index;w->pending|=1u<<say;}
 else if(v<top-3){w->hot&=~(1u<<index);w->pending&=~(1u<<say);}
}
int n57_watch(N57Watch *w,N57Dpf *d,const N57Model *m,uint32_t now,uint32_t unix_time)
{
 int save=filter(w,d,m,now,unix_time);
 limit(w,m,N57_COOLANT,0,N57_SAY_COOLANT,now);
 limit(w,m,N57_OIL,1,N57_SAY_OIL,now);
 if(n57_valid(m,N57_OIL,now)){
  double oil=m->sample[N57_OIL].value;
  if(oil<60)w->cold=1; /* only an engine that was seen cold gets "warm" */
  if(oil>=N57_OIL_WARM && w->cold && !w->warm_said){
   w->warm_said=1;
   if(m->popups&N57_POP_WARM)w->pending|=1u<<N57_SAY_WARM;
  }
 }
 return save;
}
int n57_watch_take(N57Watch *w)
{
 static const int order[]={N57_SAY_COOLANT,N57_SAY_OIL,N57_SAY_REGEN,N57_SAY_REGEN_STOPPED,N57_SAY_REGEN_DONE,N57_SAY_WARM};
 unsigned i;
 for(i=0;i<sizeof order/sizeof *order;i++)if(w->pending>>order[i]&1u){w->pending&=~(1u<<order[i]);return order[i];}
 return -1;
}
const char *n57_watch_text(int what,unsigned lang)
{
 static const char *const text[N57_SAYS][N57_LANGS-1]={
  {"DPF regeneration: keep driving","Regenerando filtro DPF: sigue circulando","DPF-Regeneration: bitte weiterfahren",
   "R\xc3\xa9g\xc3\xa9n\xc3\xa9ration FAP : continuez \xc3\xa0 rouler","Rigenerazione DPF: continua a guidare",
   "DPF-regeneratie: blijf rijden","Regeneração DPF: continue a conduzir","Regeneracja DPF: jedz dalej","Регенерация DPF: продолжайте"},
  {"DPF regeneration finished","Regeneraci\xc3\xb3n del DPF terminada","DPF-Regeneration beendet",
   "R\xc3\xa9g\xc3\xa9n\xc3\xa9ration FAP termin\xc3\xa9" "e","Rigenerazione DPF terminata",
   "DPF-regeneratie voltooid","Regeneração DPF terminada","Regeneracja DPF zakonczona","Регенерация DPF завершена"},
  {"DPF regeneration interrupted","Regeneraci\xc3\xb3n del DPF interrumpida","DPF-Regeneration unterbrochen",
   "R\xc3\xa9g\xc3\xa9n\xc3\xa9ration FAP interrompue","Rigenerazione DPF interrotta",
   "DPF-regeneratie onderbroken","Regeneração DPF interrompida","Regeneracja DPF przerwana","Регенерация DPF прервана"},
  {"Warning: coolant temperature high","Aviso: refrigerante muy caliente","Achtung: K\xc3\xbchlmittel zu hei\xc3\x9f",
   "Attention : liquide de refroidissement chaud","Attenzione: liquido di raffreddamento caldo",
   "Let op: koelvloeistof te heet","Aviso: refrigerante muito quente","Uwaga: goracy plyn chlodzacy","Внимание: перегрев ОЖ"},
  {"Warning: oil temperature high","Aviso: aceite muy caliente","Achtung: \xc3\x96l zu hei\xc3\x9f",
   "Attention : huile trop chaude","Attenzione: olio troppo caldo",
   "Let op: olie te heet","Aviso: óleo muito quente","Uwaga: olej za goracy","Внимание: перегрев масла"},
  {"Engine oil is warm","El aceite ya est\xc3\xa1 caliente","Motor\xc3\xb6l ist warm","L'huile moteur est chaude","L'olio motore \xc3\xa8 caldo",
   "Motorolie is warm","O óleo do motor está quente","Olej silnika jest rozgrzany","Масло прогрето"}};
 if(what<0 || what>=N57_SAYS)return "";
 return text[what][lang>N57_LANG_AUTO && lang<N57_LANGS?lang-N57_LANG_EN:0];
}
