#include "n57/screens.h"
#include "n57/check.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const N57Definition n57_definition[N57_SIGNALS] = {
 {"RPM","rpm",0,10000,2000}, {"Refrigerante","C",-50,150,5000},
 {"Aceite","C",-50,180,5000}, {"Admision absoluta","hPa",100,4500,2000},
 {"Atmosferica","hPa",400,1200,5000}, {"Par motor","Nm",-300,1000,2000},
 {"Turbo objetivo abs.","hPa",100,4500,2000}, {"Rail","bar",0,2500,2000},
 {"Rail objetivo","bar",0,2500,2000}, {"Admision","C",-50,150,5000},
 {"Caudal aire","g/s",0,600,2000}, {"Inyeccion","mg/ciclo",0,200,2000},
 {"Escape","C",-50,1100,5000}, {"Entrada DPF","C",-50,1100,5000},
 {"Diferencial DPF","hPa",-20,1000,15000}, {"Hollin","g",0,200,15000},
 {"Ceniza","g",0,500,15000}, {"Regenerando","",0,1,15000},
 {"Desde regeneracion","km",0,50000,15000}, {"Acelerador","%",0,100,2000},
 {"Correccion 1","mg/ciclo",-20,20,2000}, {"Correccion 2","mg/ciclo",-20,20,2000},
 {"Correccion 3","mg/ciclo",-20,20,2000}, {"Correccion 4","mg/ciclo",-20,20,2000},
 {"Correccion 5","mg/ciclo",-20,20,2000}, {"Correccion 6","mg/ciclo",-20,20,2000},
 {"Avance encendido","deg",-40,70,2000}, {"Lambda banco 1","",0,16,2000},
 {"Lambda banco 2","",0,16,2000}, {"Mariposa","%",-5,110,2000},
 {"Wastegate","%",0,100,2000}, {"Baja presion gasolina","bar",0,12,2000},
 {"Turbo relativo","bar",-1,4,2000}, {"Potencia estimada","kW",-200,600,2000},
 {"Diferencial DPF filtrado","hPa",-20,1000,15000}, {"Diferencial DPF sin corregir","hPa",-20,1000,15000},
 {"Bateria","V",0,30,15000},
 /* The lowest temperature is what a car without the sensor answers with: not shown. */
 {"Corriente bateria","A",-1000,200,5000},
 {"Temperatura bateria","C",-49,150,5000}, {"Carga objetivo","V",5,30,5000},
 {"Presion aceite","bar",-1,15,5000},
 {"Par de friccion","Nm",-400,400,5000}, {"Cilindros","",0,16,60000},
 {"Corriente alternador","A",0,400,5000}, {"Carga alternador","%",0,100,5000},
 {"Valvula EGR","%",-100,200,2000}, {"Valvula EGR objetivo","%",-100,200,2000},
 {"Mariposa de admision","%",-100,200,2000}, {"Mariposa de admision objetivo","%",-100,200,2000},
 {"Mariposas de turbulencia","%",-100,200,2000}, {"Mariposas de turbulencia objetivo","%",-100,200,2000},
 {"Geometria turbo","%",-100,200,2000}, {"Geometria turbo objetivo","%",-100,200,2000},
 {"Tras enfriador EGR","C",-50,1000,5000}
};

void n57_init(N57Model *m, int demo)
{
#ifdef N57_PRODUCTION
 demo=0;
#endif
 memset(m,0,sizeof *m);
 m->available=(N57_BIT(N57_SIGNALS)-1u)&~N57_HELP_MASK&~N57_PETROL_MASK&~N57_EXPORT_MASK&~N57_BIT(N57_OIL_BAR); /* the demo is an N57 diesel */
 m->demo=demo!=0; m->power=N57_POWER_KW; m->popups=7;m->by_lever=1;
 m->favorites[0]=N57_RPM; m->favorites[1]=N57_BOOST; m->favorites[2]=N57_OIL;
 strcpy(m->status,demo?"DEMO - sin conexion al vehiculo":"ECU sin identificar");
 strcpy(m->identity,demo?"N57 3.0 / datos simulados":"Sin identificacion verificada");
}

int n57_sample(N57Model *m,unsigned id,double value,uint32_t stamp,unsigned source)
{
 N57Sample *s;
 if(id>=N57_SIGNALS || source<N57_DIAG || source>N57_DEMO ||
    (m->demo && source!=N57_DEMO) || (!m->demo && source==N57_DEMO)) return -1;
 s=&m->sample[id];
 if(value!=value || value<n57_definition[id].min || value>n57_definition[id].max) {
  s->quality=N57_REJECTED; return -1;
 }
 s->value=value; s->stamp=stamp; s->source=source; s->quality=N57_VALID;
 if(!m->peak_valid[id] || value>m->peaks[id]) {m->peaks[id]=value;m->peak_valid[id]=1;}
 return 0;
}

int n57_valid(const N57Model *m,unsigned id,uint32_t now)
{
 return id<N57_SIGNALS && m->sample[id].quality==N57_VALID &&
        (uint32_t)(now-m->sample[id].stamp)<3u*n57_definition[id].ttl;
}

/* Power needs RPM and torque of about the same moment. Read one by one they are up to one round
 * of reads apart: about 1 s with every signal being logged. Read together they share the stamp. */
#define PAIR_MS 1000u
static int synchronized(const N57Sample *a,const N57Sample *b)
{
 return a->source==b->source &&
  ((uint32_t)(a->stamp-b->stamp)<=PAIR_MS || (uint32_t)(b->stamp-a->stamp)<=PAIR_MS);
}

void n57_derive(N57Model *m,uint32_t now)
{
 N57Sample *rpm=&m->sample[N57_RPM], *torque=&m->sample[N57_TORQUE];
 m->sample[N57_POWER].quality=N57_MISSING;
 m->sample[N57_BOOST].quality=N57_MISSING;
 if(n57_valid(m,N57_RPM,now) && n57_valid(m,N57_TORQUE,now) && synchronized(rpm,torque))
  n57_sample(m,N57_POWER,torque->value*rpm->value*0.00010471975511966,
             (uint32_t)(now-rpm->stamp)>(uint32_t)(now-torque->stamp)?rpm->stamp:torque->stamp,rpm->source);
 if(n57_valid(m,N57_MAP,now) && n57_valid(m,N57_BARO,now) &&
    m->sample[N57_MAP].source==m->sample[N57_BARO].source)
  n57_sample(m,N57_BOOST,(m->sample[N57_MAP].value-m->sample[N57_BARO].value)/1000.0,
             m->sample[N57_MAP].stamp,m->sample[N57_MAP].source);
}

void n57_tick(N57Model *m,uint32_t now)
{
 N57Point *p; unsigned i;
 n57_derive(m,now);
 if(m->history_count && (uint32_t)(now-m->history_stamp)<1000u) return;
 p=&m->history[m->history_head]; memset(p,0,sizeof *p);p->stamp=now;
 for(i=0;i<3;i++) if(n57_valid(m,m->favorites[i],now)) {
  p->valid|=1u<<i;p->value[i]=m->sample[m->favorites[i]].value;
 }
 m->history_head=(m->history_head+1u)%N57_HISTORY;
 if(m->history_count<N57_HISTORY) ++m->history_count;
 m->history_stamp=now;
}

#ifndef N57_PRODUCTION
void n57_demo(N57Model *m,uint32_t now)
{
 unsigned i; double load=0.5+0.5*sin((double)(now%30000u)/4774.65);
 if(!m->demo) return;
 m->gear.known=m->gear.sport=m->gear.has_oil=1;m->gear.place='D';m->gear.mode=N57_GEAR_S;m->gear.gear=2u+(unsigned)(load*3.9);
 m->gear.converter=load>0.3?2u:1u;m->gear.oil=(float)(86+4*load);m->gear.stamp=now;
 m->gear.turbine=(unsigned)(780+3300*load);
 {N57Dyn d;double a=(double)(now%12000u)/12000.0*6.2831853,v=m->place.speed_known?m->place.speed:60;
  memset(&d,0,sizeof d);d.has=31u;d.stamp=now;d.lat=(float)(0.62*sin(a));d.lon=(float)(0.45*sin(2*a+1.9));d.steer=(float)(58*sin(a));
  d.brake=d.lon<0?-60.0f*d.lon:0.0f;
  for(i=0;i<4;i++)d.wheel[i]=(float)(v*(1+(i&1u?0.013:-0.013)*sin(a)));
  n57_dyn_take(m,&d);}
 for(i=0;i<N57_SIGNALS;i++) {
  double v=0;
  switch(i) {
  case N57_RPM:v=800+3400*load;break;
  case N57_COOLANT:v=89+3*load;break;
  case N57_OIL:v=97+8*load;break;
  case N57_MAP:v=1000+1600*load;break;
  case N57_BARO:v=1005;break;
  case N57_TORQUE:v=65+430*load;break;
  case N57_BOOST_TARGET:v=1050+1600*load;break;
  case N57_RAIL:v=320+1200*load;break;
  case N57_RAIL_TARGET:v=340+1200*load;break;
  case N57_IAT:v=30+9*load;break;
  case N57_MAF:v=15+140*load;break;
  case N57_INJECTION:v=8+62*load;break;
  case N57_EGT:v=180+420*load;break;
  case N57_EGT_DPF:v=170+380*load;break;
  case N57_DPF_DIFF:v=8+65*load;break;
  case N57_SOOT:v=18.4;break;
  case N57_ASH:v=32.8;break;
  case N57_REGEN_DISTANCE:v=246;break;
  case N57_PEDAL:v=100*load;break;
  case N57_IGNITION:v=8+22*(1-load);break;
  case N57_LAMBDA1:case N57_LAMBDA2:v=1.0-0.18*load;break;
  case N57_THROTTLE:v=4+80*load;break;
  case N57_WASTEGATE:v=12+70*load;break;
  case N57_FUEL_LOW:v=5.0;break;
  case N57_BATTERY:v=14.2;break;
  case N57_BATT_A:v=12-6*load;break;
  case N57_BATT_T:v=31;break;
  case N57_CHARGE:v=14.6;break;
  case N57_OIL_BAR:v=1.8+2.6*load;break;
  case N57_ALT_A:v=62+40*load;break;
  case N57_ALT_LOAD:v=38+20*load;break;
  case N57_EGR:v=26-26*load;break;
  case N57_EGR_TARGET:v=25-25*load;break;
  case N57_FLAP:v=94;break;
  case N57_FLAP_TARGET:v=95;break;
  case N57_SWIRL:v=63-60*load;break;
  case N57_SWIRL_TARGET:v=64-60*load;break;
  case N57_VANES:v=53+30*load;break;
  case N57_VANES_TARGET:v=54+30*load;break;
  case N57_EGR_T:v=128+30*load;break;
  default:if(i>=N57_CORR1 && i<=N57_CORR6)v=((int)i-22)*0.12;break;
  }
  if(N57_LIVE(i)) n57_sample(m,i,v,now,N57_DEMO);
 }
 n57_derive(m,now);
}

#endif
/* Pages with values: everything but Settings. */
#define LIVE(page) ((page)!=N57_SETTINGS)
static const N57UserPage *user_page(const N57Model *m,unsigned page)
{
 return m->screens && page>=N57_PAGES && page-N57_PAGES<m->screens->pages?&m->screens->page[page-N57_PAGES]:NULL;
}
unsigned n57_page_order(const N57Model *m,unsigned out[N57_TABS])
{
 unsigned i,n=0;
 if(m->screens && m->screens->pages)
  for(i=0;i<m->screens->pages;i++)out[n++]=m->screens->page[i].stock?m->screens->page[i].page:N57_PAGES+i;
 else for(i=0;i<N57_SETTINGS;i++)out[n++]=i;
 out[n++]=N57_FAULTS;out[n++]=N57_SETTINGS;return n;
}
unsigned n57_first_page(const N57Model *m)
{
 unsigned order[N57_TABS],i=0;
 n57_page_order(m,order);
 if(m->available)while(!n57_visible(m,order[i]))i++;
 return order[i];
}
#define HAS(id) (mask & N57_BIT(id))
unsigned n57_setting_visible(const N57Model *m,unsigned index)
{
 static const unsigned alert[]={N57_COOLANT,N57_OIL,N57_BOOST};
 if((index>=7 && index<=9) || index==11 || index==13 || index>=15)return 1;
 if(index==12)return !m->available || !!(m->available & N57_BIT(N57_REGEN));
 if(index==14)return !m->available || !!(m->available & N57_BIT(N57_OIL));
 if(index==10)return m->screens && (m->screens->pages || m->screens->lists);
 if(index==0)return !!(m->available & N57_BIT(N57_POWER));
 return index<4 || (index<7 && (m->available & N57_BIT(alert[index-4])));
}
const unsigned char n57_settings_group[N57_SETTINGS_SECTIONS]={6,3,3,3,3};
const unsigned char n57_settings_order[N57_SETTINGS_ITEMS]={
 0,15,8,17,16,11, /* display: power, units, layout, colours, Sport by the lever, language */
 12,14,13, /* pop-ups: filter, warm oil, too hot */
 4,5,6,    /* warning limits: coolant, oil, boost */
 1,2,3,    /* logging: CSV, export, peaks */
 7,9,10};  /* engine and screens */
unsigned n57_first_setting(const N57Model *m)
{
 unsigned i;
 for(i=0;i<N57_SETTINGS_ITEMS;i++)if(n57_setting_visible(m,n57_settings_order[i]))return n57_settings_order[i];
 return 0;
}
static unsigned next_setting(const N57Model *m,unsigned index,int forward)
{
 unsigned at=0;
 while(at<N57_SETTINGS_ITEMS-1u && n57_settings_order[at]!=index)at++;
 do at=(at+(forward?1u:N57_SETTINGS_ITEMS-1u))%N57_SETTINGS_ITEMS;
 while(!n57_setting_visible(m,n57_settings_order[at]));
 return n57_settings_order[at];
}
unsigned n57_visible(const N57Model *m,unsigned page)
{
 N57Mask mask=m->available;
 if(page>=N57_PAGES)return mask && user_page(m,page);
 if(page==N57_DPF)return !!(mask & (N57_FILTER_MASK|N57_PETROL_MASK));
 if(page==N57_ENGINE)return !!(mask & N57_ENGINE_MASK);
 if(page==N57_DRIVE)return !!(mask & N57_DRIVE_MASK);
 return page==N57_CHARTS?!!mask:1u;
}
void n57_available(N57Model *m,N57Mask mask)
{
 unsigned i,j;
 mask&=N57_READ_MASK;
 if(HAS(N57_MAP) && HAS(N57_BARO))mask|=N57_BIT(N57_BOOST);
 if(HAS(N57_RPM) && HAS(N57_TORQUE))mask|=N57_BIT(N57_POWER);
 if(m->available==mask)return;
 m->dpf_at=m->dpf_view=0;m->view_at=0;
 m->available=mask;m->history_count=m->history_head=m->detail=0;
 if(!n57_visible(m,m->page) || (mask && m->moved)){
  m->page=mask?n57_first_page(m):N57_SETTINGS;m->moved=!mask;m->selected=0;
 }
 m->selected=m->page==N57_SETTINGS?n57_first_setting(m):0;
 if(!mask)return;
 if(LIVE(m->page))while(!HAS(m->selected))m->selected++;
 for(i=0;i<3;i++)if(!HAS(m->favorites[i])){
  for(j=0;j<N57_SIGNALS;j++)if(HAS(j) && (!i || j!=m->favorites[0]) && (i<2 || j!=m->favorites[1]))break;
  if(j==N57_SIGNALS)for(j=0;!HAS(j);j++){}
  m->favorites[i]=j;
 }
}
#undef HAS

/* Every value this car has: those on the Monitor tab in their order, then the others. */
static void arrange_monitor(N57Model *m)
{
 unsigned ids[N57_PAGE_SLOTS],n=n57_page_signals(m,N57_ENGINE,ids),i;N57Mask seen=0;
 for(i=0;i<n;i++){m->arr[i]=(unsigned char)ids[i];seen|=N57_BIT(ids[i]);}
 m->arr_shown=n;
 for(i=0;i<N57_SIGNALS;i++)if(N57_CARD(i) && (m->available & ~seen)>>i&1u)m->arr[n++]=(unsigned char)i;
 m->arr_n=n;
}
/* Moving an entry past the last shown one hides it, and back again shows it. */
static void carry(N57Model *m,int step)
{
 unsigned p=m->edit_at-2u,q;unsigned char t;
 if(step>0 && p+1u==m->arr_shown){if(m->arr_shown>1)m->arr_shown--;return;}
 if(step<0 && p==m->arr_shown){if(m->arr_shown<N57_PAGE_SLOTS)m->arr_shown++;return;}
 if((step<0 && !p) || (step>0 && p+1u>=m->arr_n))return;
 q=step>0?p+1u:p-1u;t=m->arr[p];m->arr[p]=m->arr[q];m->arr[q]=t;m->edit_at=q+2u;
}
static int editor_key(N57Model *m,unsigned key,unsigned steps)
{
 int step=(key==10 || key==12 || key==13)?1:-1;
 m->edit_serial++;
 if(key==8 && m->edit_at==1){m->mon_count=0;arrange_monitor(m);return N57_CMD_NONE;}
 if(key==8 && m->edit_at>=2){m->edit_held=!m->edit_held;return N57_CMD_NONE;}
 if(key==2 && m->edit_held){m->edit_held=0;return N57_CMD_NONE;}
 if(key==2 || key==8){ /* Done */
  unsigned i;
  for(i=0;i<m->arr_shown;i++)m->mon[i]=m->arr[i];
  m->mon_count=m->arr_shown;m->edit=m->mon_at=0;
  return N57_CMD_MONITOR;
 }
 if(key<9 || key>14)return N57_CMD_NONE;
 while(steps--){
  if(m->edit_held)carry(m,step);
  else m->edit_at=(m->edit_at+(step>0?1u:m->arr_n+1u))%(m->arr_n+2u);
 }
 return N57_CMD_NONE;
}
unsigned n57_dpf_buttons(const N57Model *m,unsigned views[2])
{
 unsigned n=0;
 if(m->available&N57_BIT(N57_REGEN))views[n++]=N57_DPF_HISTORY;
 if(m->available&N57_BIT(N57_EGR))views[n++]=N57_DPF_AIR;
 return n;
}
int n57_red(const N57Model *m){return m->colours==N57_COLOURS_RED || (m->colours==N57_COLOURS_AUTO && m->layout==N57_SPORT);}
int n57_dyn_fresh(const N57Model *m,unsigned what,uint32_t now){return (m->dyn.has&what) && (uint32_t)(now-m->dyn.stamp)<N57_DYN_MS;}
/* A value counts as the highest once two in a row reached it: a pothole does not. */
void n57_dyn_take(N57Model *m,const N57Dyn *d)
{
 const N57Dyn *was=&m->dyn;unsigned i,both=was->has&d->has;float now[N57_TOPS],old[N57_TOPS];const N57Dyn *of[2];float *out[2];
 of[0]=d;of[1]=was;out[0]=now;out[1]=old;
 for(i=0;i<2;i++){
  float lat=both&N57_DYN_LAT?of[i]->lat:0,lon=both&N57_DYN_LON?of[i]->lon:0;
  out[i][N57_TOP_ALL]=(float)sqrt((double)(lat*lat+lon*lon));out[i][N57_TOP_BRAKE]=-lon;out[i][N57_TOP_ACCEL]=lon;
  out[i][N57_TOP_LEFT]=lat;out[i][N57_TOP_RIGHT]=-lat;
 }
 if((uint32_t)(d->stamp-was->stamp)<N57_DYN_MS)for(i=0;i<N57_TOPS;i++){
  float v=now[i]<old[i]?now[i]:old[i];if(v>m->g_top[i])m->g_top[i]=v;
 }
 m->dyn=*d;
}
unsigned n57_tests(const N57Model *m,unsigned views[4])
{
 unsigned n=0;
 views[n++]=N57_VIEW_TIMES;
 if(n57_has_check(m))views[n++]=N57_VIEW_CHECK;
 if(n57_has_pull(m))views[n++]=N57_VIEW_PULL;
 if(m->gear.known)views[n++]=N57_VIEW_GEARBOX;
 return n;
}
/* The Tests page (its cards, then Back) and the pages behind it. Turning or moving in any direction stays on the page. */
#define NEXT(key) ((key)==10 || (key)==12 || (key)==13)
static int view_key(N57Model *m,unsigned key,unsigned steps)
{
 unsigned views[4],n=n57_tests(m,views),i,first=m->view_at==N57_VIEW_TIMES || m->view_at==N57_VIEW_GEARBOX;
 if(m->view_at==N57_VIEW_TESTS){
  if(key==2 || (key==8 && m->view_button>=n)){m->view_at=0;return N57_CMD_NONE;}
  if(key==8){m->view_at=views[m->view_button];m->view_button=0;return N57_CMD_NONE;}
  while(steps--)m->view_button=(m->view_button+(NEXT(key)?1u:n))%(n+1u);
  return N57_CMD_NONE;
 }
 if(key>=9){m->view_button^=steps&1u;return N57_CMD_NONE;}
 /* Back is the first button of the times, so that a press does not clear them, and the second one of the others. */
 if(key==2 || (m->view_button==0)==(first!=0)){
  for(i=0;i<n && views[i]!=m->view_at;i++){}
  m->view_at=N57_VIEW_TESTS;m->view_button=i%n;return N57_CMD_NONE;
 }
 if(m->view_at==N57_VIEW_GEARBOX){memset(&m->book,0,sizeof m->book);return N57_CMD_NONE;}
 if(m->view_at!=N57_VIEW_TIMES)return m->view_at==N57_VIEW_CHECK?N57_CMD_CHECK:N57_CMD_PULL;
 if(!m->times_armed){m->times_armed=1;return N57_CMD_NONE;}
 m->times_armed=0;return N57_CMD_TIMES;
}
int n57_key(N57Model *m,unsigned key,unsigned steps,unsigned pressed)
{
 unsigned count;
 if(!pressed) return N57_CMD_NONE;
 if(steps>24) steps=24;
 if(!steps) steps=1;
 m->moved=0;
 if(m->edit)return editor_key(m,key,steps);
 if(key!=8)m->times_armed=0;
 if(m->dpf_view){
  if(m->page!=N57_DPF)m->dpf_view=0;
  else if(key==2 || key==8){m->dpf_view=0;return N57_CMD_NONE;}
  else if(key==9 || key==10)return N57_CMD_NONE;
  else m->dpf_view=0; /* changing tab also leaves it */
 }
 if(m->view_at){
  if(m->page!=N57_ENGINE)m->view_at=0;
  else if(key==2 || (key>=8 && key<=14))return view_key(m,key,steps);
 }
 if(m->page==N57_CHARTS && !m->detail && !user_page(m,m->page) && (key==9 || key==10))return N57_CMD_NONE; /* one button */
 if(m->page==N57_DPF && !m->detail && !user_page(m,m->page) && (key==8 || key==9 || key==10)){
  unsigned list[N57_PAGE_SLOTS],all=n57_page_signals(m,N57_DPF,list),ids[N57_PAGE_SLOTS],views[2],b=n57_dpf_buttons(m,views),i,n=0;
  if(b){ /* the buttons, then the values */
   for(i=0;i<all;i++)if(m->available>>list[i]&1u)ids[n++]=list[i];
   if(m->dpf_at>=n+b)m->dpf_at=0;
   if(key!=8){while(steps--)m->dpf_at=(m->dpf_at+(key==10?1u:n+b-1u))%(n+b);}
   else if(m->dpf_at<b)m->dpf_view=views[m->dpf_at];
   else {m->selected=ids[m->dpf_at-b];m->detail=1;}
   return N57_CMD_NONE;
  }
 }
 /* Edit and Tests stand side by side: right and left go from one to the other, and only then to the next tab. */
 if(m->page==N57_ENGINE && !m->detail && ((key==12 && !m->mon_at) || (key==11 && m->mon_at==1))){m->mon_at=key==12;m->edit_serial++;return N57_CMD_NONE;}
 if(m->page==N57_ENGINE && !m->detail && (key==8 || key==9 || key==10)){
  unsigned ids[N57_PAGE_SLOTS],n=n57_page_signals(m,N57_ENGINE,ids),buttons=2; /* Edit and Tests */
  m->edit_serial++;
  if(m->mon_at>=n+buttons)m->mon_at=0;
  if(key!=8){while(steps--)m->mon_at=(m->mon_at+(key==10?1u:n+buttons-1u))%(n+buttons);return N57_CMD_NONE;}
  if(m->mon_at==1){m->view_at=N57_VIEW_TESTS;m->view_button=0;return N57_CMD_NONE;}
  if(!m->mon_at){
   if(!m->available)return N57_CMD_NONE; /* the car is not known yet */
   arrange_monitor(m);m->edit=1;m->edit_held=0;m->edit_at=2;
  }else{m->selected=ids[m->mon_at-buttons];m->detail=1;}
  return N57_CMD_NONE;
 }
 if(key==2) {if(m->detail){m->detail=0;return N57_CMD_NONE;}return N57_CMD_EXIT;}
 if(key==8) {
  if(m->page==N57_SETTINGS) {
   if(m->selected==7)m->secondary=!m->secondary;
   else if(m->selected==8){m->layout=(n57_chosen_layout(m)+1u)%N57_LAYOUTS;m->layout_back=0;}
   else if(m->selected==16)m->by_lever=!m->by_lever;
   else if(m->selected==0)m->power=(m->power+1u)%N57_POWER_UNITS;
   else if(m->selected==15)m->units=(m->units+1u)%N57_UNITS_MODES;
   else if(m->selected==1)return N57_CMD_LOG;
   else if(m->selected==2)return N57_CMD_EXPORT;
   else if(m->selected==9)return N57_CMD_IMPORT;
   else if(m->selected==10)return N57_CMD_STOCK;
   else if(m->selected==11){m->lang_choice=(m->lang_choice+1u)%6u;return N57_CMD_LANGUAGE;}
   else if(m->selected==3){memset(m->peak_valid,0,sizeof m->peak_valid);memset(&m->book,0,sizeof m->book);memset(m->g_top,0,sizeof m->g_top);}
   else if(m->selected==17)m->colours=(m->colours+1u)%N57_COLOURS;
   else if(m->selected>=12)m->popups^=1u<<(m->selected-12u);
   return N57_CMD_NONE;
  }
  m->detail=!m->detail;return N57_CMD_NONE;
 }
 if(m->page==N57_SETTINGS && m->selected>=4 && m->selected<=6 && (key==11 || key==12)){
  unsigned at=m->selected-4;double step=at==2?0.1:5.0;
  double max=at==2?4.0:180.0,min=at==2?0.5:60.0;
  double next=m->limits[at]+(key==12?step:-step);
  if(m->limits[at]==0 && key==12)next=min;
  if(next<min)next=0;
  if(next>max)next=max;
  m->limits[at]=next;
 }else if(m->page==N57_DRIVE && !m->detail && (key==9 || key==10)) {
  /* Driving page: up/down switch the presentation */
  m->layout=(m->layout+(key==10?1u:N57_LAYOUTS-1u))%N57_LAYOUTS;m->layout_back=0;
 }else if(key==9 || key==10) {
  count=(unsigned)N57_SIGNALS;
  if(m->page==N57_SETTINGS)m->selected=next_setting(m,m->selected,key==10);
  else do {m->selected=(m->selected+(key==10?1u:count-1u))%count;}
  while(m->available && !(m->available>>m->selected&1u));
 } else if(m->detail && (key==11 || key==12)) {
  if(key==12){m->favorites[m->favorite_slot]=m->selected;m->favorite_slot=(m->favorite_slot+1u)%3u;}
  else m->favorite_slot=(m->favorite_slot+2u)%3u;
  m->history_count=0; m->history_head=0;
 } else if(key==13 || key==14 || key==11 || key==12) {
  unsigned order[N57_TABS],at=0;
  count=n57_page_order(m,order);
  while(at<count-1u && order[at]!=m->page)at++;
  while(steps--){
   do {at=(at+((key==13 || key==12)?1u:count-1u))%count;m->page=order[at];}
   while(!n57_visible(m,m->page));
  }
  m->selected=m->page==N57_SETTINGS?n57_first_setting(m):0;m->detail=0;m->mon_at=0;
  if(LIVE(m->page) && m->available)while(!(m->available>>m->selected&1u))m->selected++;
 }
 return N57_CMD_NONE;
}

unsigned n57_drive_signals(const N57Model *m,unsigned ids[N57_DRIVE_SLOTS])
{
 /* The usual six, then the replacements for those the engine does not have. */
 static const unsigned order[]={N57_RPM,N57_BOOST,N57_POWER,N57_TORQUE,N57_OIL,N57_COOLANT,
  N57_MAP,N57_MAF,N57_IAT,N57_THROTTLE,N57_IGNITION,N57_PEDAL,N57_RAIL,N57_EGT};
 unsigned i,count=0;
 for(i=0;i<sizeof order/sizeof *order && count<N57_DRIVE_SLOTS;i++){
  if(!(m->available & N57_BIT(order[i])))continue;
  if(order[i]==N57_MAP && (m->available & N57_BIT(N57_BOOST)))continue; /* same reading twice */
  ids[count++]=order[i];
 }
 return count;
}

#define END N57_SIGNALS
/* The first of a list that the engine gives and nothing else shows yet. */
static unsigned take(N57Mask *left,const unsigned char *list)
{
 for(;*list!=END;list++)if(*left>>*list&1u){*left&=~N57_BIT(*list);return *list;}
 return N57_SIGNALS;
}
/* The ECU has a number for the oil pressure also in cars without the sensor. */
int n57_oil_pressure(const N57Model *m){return (m->available&N57_BIT(N57_OIL_BAR)) && m->peak_valid[N57_OIL_BAR] && m->peaks[N57_OIL_BAR]>=0.3;}
/* Each place has its own value; what the engine does not give is replaced by something else it does. The third box is for
 * the oil pressure, once there is some: the ECU has a number for it also in cars without the sensor. */
void n57_overview(const N57Model *m,N57Overview *o)
{
 static const unsigned char box[6][7]={{N57_OIL,END},{N57_COOLANT,END},{N57_OIL_BAR,N57_FUEL_LOW,N57_RAIL,N57_SOOT,N57_DPF_DIFF,N57_EGT_DPF,END},
  {N57_BOOST,N57_MAP,END},{N57_IAT,END},{N57_BATTERY,END}};
 static const unsigned char corner[4][4]={{N57_TORQUE,END},{N57_POWER,END},{N57_REGEN_DISTANCE,N57_THROTTLE,N57_PEDAL,END},
  {N57_EGT,N57_IGNITION,N57_EGT_DPF,END}};
 static const unsigned char any[]={N57_THROTTLE,N57_IGNITION,N57_LAMBDA1,N57_EGT,N57_PEDAL,N57_MAF,N57_RAIL,N57_WASTEGATE,
  N57_INJECTION,N57_MAP,N57_CHARGE,N57_BATT_A,N57_BATT_T,N57_LAMBDA2,N57_BARO,END};
 N57Mask left=m->available;unsigned i;
 if(!n57_oil_pressure(m))left&=~N57_BIT(N57_OIL_BAR);
 for(i=0;i<6;i++)o->box[i]=take(&left,box[i]);
 if(o->box[3]!=END)left&=~N57_BIT(N57_MAP); /* the same reading twice */
 for(i=0;i<4;i++)o->corner[i]=take(&left,corner[i]);
 for(i=0;i<6;i++)if(o->box[i]==END)o->box[i]=take(&left,any);
 for(i=0;i<4;i++)if(o->corner[i]==END)o->corner[i]=take(&left,any);
}
#undef END
int n57_geared(const N57Model *m,uint32_t now){return m->gear.known && (uint32_t)(now-m->gear.stamp)<N57_GEAR_MS;}
unsigned n57_chosen_layout(const N57Model *m){return m->layout_back?m->layout_back-1u:m->layout;}
void n57_follow_gear(N57Model *m,uint32_t now)
{
 int fresh=n57_geared(m,now);unsigned sport;
 if(!m->by_lever){if(m->layout_back){m->layout=m->layout_back-1u;m->layout_back=0;}m->sport_was=0;return;}
 if(m->page!=N57_DRIVE || m->detail)return;
 /* A few lost answers change nothing; a gearbox that went to sleep is no longer at D/S. */
 if(!fresh && m->gear.known && (uint32_t)(now-m->gear.stamp)<4u*N57_GEAR_MS)return;
 sport=fresh && m->gear.sport;
 if(sport==m->sport_was)return;
 m->sport_was=sport;
 if(sport){if(m->layout!=N57_SPORT){m->layout_back=m->layout+1u;m->layout=N57_SPORT;}}
 else if(m->layout_back){m->layout=m->layout_back-1u;m->layout_back=0;}
}
void n57_gear_keep(N57Model *m)
{
 const N57Gear *g=&m->gear;N57GearBook *b=&m->book;
 if(!g->known || g->stamp==b->stamp)return;
 if(b->last && g->gear && (uint32_t)(g->stamp-b->stamp)<N57_GEAR_MS){ /* a longer silence counts for no gear */
  if(g->gear==b->last)b->ms[g->gear]+=g->stamp-b->stamp;else b->changes++;
 }
 b->last=g->gear<9u?g->gear:0;b->stamp=g->stamp;
 if(g->has_oil && (!b->has_oil || g->oil>b->oil)){b->oil=g->oil;b->has_oil=1;}
}
int n57_slip(const N57Model *m,uint32_t now,double *slip)
{
 const N57Gear *g=&m->gear;
 if(!n57_geared(m,now) || !g->turbine || (!g->engine && !n57_valid(m,N57_RPM,now)))return 0;
 *slip=(g->engine?(double)g->engine:m->sample[N57_RPM].value)-(double)g->turbine;return 1;
}
unsigned n57_first_warning(unsigned w)
{
 unsigned top=w&(N57_WARN_COOLANT|N57_WARN_OIL);
 if(!top)top=w&N57_WARN_GEARBOX;
 if(!top)top=w;
 return top&(0u-top);
}
static int tyre_fresh(const N57Model *m,unsigned i,uint32_t now){return m->tyre[i].has && (uint32_t)(now-m->tyre[i].stamp)<N57_TYRE_MS;}
int n57_tyres(const N57Model *m,uint32_t now)
{
 unsigned i;
 for(i=0;i<N57_TYRES;i++)if(tyre_fresh(m,i,now))return 1;
 return 0;
}
/* 0.3 bar under what the car was set to. Where that is not known, guide limits: under 1.8 bar, or 0.3 bar less than the
 * other wheel of the axle. */
int n57_tyre_low(const N57Model *m,unsigned i,uint32_t now)
{
 const N57Tyre *t=&m->tyre[i],*other=&m->tyre[i^1u];
 if(!tyre_fresh(m,i,now) || !(t->has&N57_TYRE_BAR))return 0;
 if(t->target>0)return t->target-t->bar>=0.295f;
 return t->bar<1.8f || (tyre_fresh(m,i^1u,now) && (other->has&N57_TYRE_BAR) && other->bar-t->bar>=0.295f);
}
static int above(const N57Model *m,unsigned id,double limit,uint32_t now){return n57_valid(m,id,now) && m->sample[id].value>limit;}
double n57_hottest(const N57Model *m,unsigned id)
{
 double own=m->limits[id==N57_OIL];int petrol=!strncmp(m->identity,"DME",3); /* anything else: the lower ones */
 if(own>0)return own;
 return id==N57_OIL?(petrol?N57_MAX_OIL:N57_MAX_OIL_DIESEL):petrol?N57_MAX_COOLANT:N57_MAX_COOLANT_DIESEL;
}
int n57_cold(const N57Model *m,unsigned id,uint32_t now)
{
 return (id==N57_OIL || id==N57_COOLANT) && n57_valid(m,id,now) &&
        m->sample[id].value<(id==N57_OIL?N57_WARM_OIL:N57_WARM_COOLANT)-0.5;
}
unsigned n57_warnings(const N57Model *m,uint32_t now,unsigned before)
{
 unsigned mask=0,i;
 /* From one degree over the limit until two under it, as the rounded number says. */
 if(above(m,N57_COOLANT,n57_hottest(m,N57_COOLANT)+(before&N57_WARN_COOLANT?-1.5:0.5),now))mask|=N57_WARN_COOLANT;
 if(above(m,N57_OIL,n57_hottest(m,N57_OIL)+(before&N57_WARN_OIL?-1.5:0.5),now))mask|=N57_WARN_OIL;
 for(i=0;i<N57_TYRES;i++)if(n57_tyre_low(m,i,now))mask|=N57_WARN_TYRE<<i;
 /* Under 12 V with the engine running, the alternator does not charge. */
 if(above(m,N57_RPM,600,now) && n57_valid(m,N57_BATTERY,now) &&
    m->sample[N57_BATTERY].value<(before&N57_WARN_BATTERY?12.3:12.0))mask|=N57_WARN_BATTERY;
 if(above(m,N57_REGEN,0.5,now))mask|=N57_WARN_FILTER;
 if(n57_geared(m,now) && m->gear.has_oil && m->gear.oil>N57_HOT_GEARBOX+(before&N57_WARN_GEARBOX?-2.5f:0.5f))mask|=N57_WARN_GEARBOX;
 return mask;
}
double n57_speed(const N57Model *m,uint32_t now)
{
 const N57Place *p=&m->place;
 return p->speed_known && (p->speed<=0.5 || (uint32_t)(now-p->speed_stamp)<N57_PLACE_MS)?p->speed:-1.0;
}
unsigned n57_page_signals(const N57Model *m,unsigned page,unsigned ids[N57_PAGE_SLOTS])
{
 static const unsigned engine[]={N57_MAP,N57_BOOST_TARGET,N57_OIL_BAR,N57_RAIL,N57_RAIL_TARGET,N57_IAT,N57_MAF,N57_INJECTION,N57_PEDAL,
  N57_CORR1,N57_CORR2,N57_CORR3,N57_CORR4,N57_CORR5,N57_CORR6,
  N57_BATTERY,N57_BATT_A,N57_BATT_T,N57_CHARGE,N57_ALT_A};
 static const unsigned dpf[]={N57_REGEN,N57_SOOT,N57_ASH,N57_DPF_DIFF,N57_EGT,N57_EGT_DPF,N57_REGEN_DISTANCE,
  N57_IGNITION,N57_LAMBDA1,N57_LAMBDA2,N57_THROTTLE,N57_WASTEGATE,N57_FUEL_LOW};
 const unsigned *list;unsigned i,count;const N57UserPage *p=user_page(m,page);
 if(page==N57_FAULTS)return 0; /* nothing of the engine is on it */
 if(page==N57_ENGINE){
  unsigned n=0;
  for(i=0;i<m->mon_count && i<N57_PAGE_SLOTS;i++)if(m->available>>m->mon[i]&1u)ids[n++]=m->mon[i];
  if(!n)for(i=0;i<sizeof engine/sizeof *engine;i++)if(m->available>>engine[i]&1u)ids[n++]=engine[i];
  return n;
 }
 if(p){
  N57Mask seen=0;unsigned k;
  for(count=i=0;i<p->count;i++)for(k=0;k<p->widget[i].count;k++){
   unsigned id=p->widget[i].signal[k];
   if(!(seen & N57_BIT(id)) && count<N57_PAGE_SLOTS){seen|=N57_BIT(id);ids[count++]=id;}
  }
  return count;
 }
 switch(page){
 case N57_DRIVE:return n57_drive_signals(m,ids);
 case N57_ENGINE:list=engine;count=sizeof engine/sizeof *engine;break;
 case N57_DPF:list=dpf;count=sizeof dpf/sizeof *dpf;break;
 case N57_CHARTS:list=m->favorites;count=3;break;
 default:return 0; /* Settings shows no live values */
 }
 for(i=0;i<count;i++)ids[i]=list[i];
 return count;
}

N57Mask n57_needed(const N57Model *m)
{
 static const unsigned alert[]={N57_COOLANT,N57_OIL,N57_BOOST};
 unsigned ids[N57_PAGE_SLOTS],count=n57_page_signals(m,m->page,ids),i;
 N57Mask mask=0;
#define NEED(id) mask|=N57_BIT(id)
 if(m->view_at && m->page==N57_ENGINE)
  mask=m->view_at==N57_VIEW_CHECK?n57_check_mask():m->view_at==N57_VIEW_PULL?n57_pull_mask():m->view_at==N57_VIEW_TIMES || m->view_at==N57_VIEW_GEARBOX?N57_BIT(N57_RPM):0;
 else if(m->page==N57_DRIVE && m->layout==N57_OVERVIEW){
  N57Overview o;n57_overview(m,&o);NEED(N57_RPM);NEED(N57_SOOT);NEED(N57_OIL_BAR);
  for(i=0;i<6;i++)if(o.box[i]<N57_SIGNALS)NEED(o.box[i]);
  for(i=0;i<4;i++)if(o.corner[i]<N57_SIGNALS)NEED(o.corner[i]);
 }
 else if(m->page==N57_DPF && m->dpf_view==N57_DPF_AIR)
  mask=N57_AIR_MASK|N57_BIT(N57_MAF)|N57_BIT(N57_BOOST)|N57_BIT(N57_BOOST_TARGET)|N57_BIT(N57_EGT)|N57_BIT(N57_IAT)|N57_BIT(N57_COOLANT);
 else if(m->page==N57_DRIVE && m->layout==N57_GFORCE)NEED(N57_RPM);
 else for(i=0;i<count;i++)if(ids[i]<N57_SIGNALS)NEED(ids[i]);
 if(m->page==N57_DRIVE){NEED(N57_COOLANT);NEED(N57_OIL);NEED(N57_BATTERY);NEED(N57_REGEN);NEED(N57_RPM); /* its warnings */
  if(m->layout==N57_GSERIES || m->layout==N57_SPORT)NEED(N57_OIL_BAR);}
 for(i=0;i<3;i++)if(m->limits[i]>0)NEED(alert[i]);
 if(mask&N57_BIT(N57_OIL_BAR))NEED(N57_RPM); /* only a running engine tells whether there is a sensor */
 if(mask&N57_BIT(N57_BOOST)){NEED(N57_MAP);NEED(N57_BARO);}
 if(mask&N57_BIT(N57_POWER)){NEED(N57_RPM);NEED(N57_TORQUE);}
#undef NEED
 return mask&m->available&N57_READ_MASK; /* derived signals are never read from the ECU */
}

unsigned n57_interval(unsigned id,unsigned page)
{
 unsigned base;
 if(N57_BIT(id)&N57_HELP_MASK)return 1000u;
 if(!N57_LIVE(id)) return 0;
 base=n57_definition[id].ttl==15000?5000u:(n57_definition[id].ttl==5000?1000u:100u);
 if(page!=N57_ENGINE && (id==N57_RAIL || id==N57_RAIL_TARGET ||
    id==N57_INJECTION || id==N57_MAF || (id>=N57_CORR1 && id<=N57_CORR6))) base=1000;
 return base;
}

int n57_wire_sample(char *out,size_t cap,unsigned id,const N57Sample *s)
{
 if(cap<N57_WIRE_MAX || !N57_LIVE(id)) return -1;
 if(s->quality!=N57_VALID)return sprintf(out,"N57/1 X %u",id);
 return sprintf(out,"N57/1 S %u %.9g %lu %u",id,s->value,(unsigned long)s->stamp,s->source);
}

int n57_wire_is_value(const char *wire)
{
 return !strncmp(wire,"N57/1 ",6) && wire[6] && strchr("SPX",wire[6]) && wire[7]==' ';
}

int n57_wire_read(N57Model *m,const char *wire,size_t bytes)
{
 char b[N57_WIRE_MAX];unsigned id,source;unsigned long stamp;double value;int n=0;
 if(!bytes || bytes>=sizeof b || memchr(wire,0,bytes)) return -1;
 memcpy(b,wire,bytes);b[bytes]=0;
 if(!strncmp(b,"N57/1 P ",8)){
  double rpm,torque;
  if(sscanf(b,"N57/1 P %lf %lf %lu %u %n",&rpm,&torque,&stamp,&source,&n)!=4 ||
     !n || b[n] || stamp>0xffffffffUL || source<N57_DIAG || source>N57_DEMO ||
     (m->demo && source!=N57_DEMO) || (!m->demo && source==N57_DEMO) ||
     rpm!=rpm || rpm<n57_definition[N57_RPM].min || rpm>n57_definition[N57_RPM].max ||
     torque!=torque || torque<n57_definition[N57_TORQUE].min || torque>n57_definition[N57_TORQUE].max)return -1;
  /* Validate both before updating either: a renderer frame never sees half a job. */
  n57_sample(m,N57_RPM,rpm,(uint32_t)stamp,source);
  n57_sample(m,N57_TORQUE,torque,(uint32_t)stamp,source);
  return 0;
 }
 if(sscanf(b,"N57/1 X %u %n",&id,&n)==1 && n && !b[n] && N57_LIVE(id)){
  m->sample[id].quality=N57_MISSING;return 0;
 }
 n=0;
 if(sscanf(b,"N57/1 S %u %lf %lu %u %n",&id,&value,&stamp,&source,&n)!=4 ||
    !n || b[n] || stamp>0xffffffffUL || !N57_LIVE(id)) return -1;
 return n57_sample(m,id,value,(uint32_t)stamp,source);
}

#define DEGREE "\xc2\xb0"
/* The name of the ECU in the identity: "DME / MSD80 N53/N54". */
static int is_ecu(const N57Model *m,const char *const *list)
{
 const char *s=strstr(m->identity," / ");size_t n;
 if(!s)return 0;
 for(s+=3;*list;list++){n=strlen(*list);if(!strncmp(s,*list,n))return 1;}
 return 0;
}
int n57_top_rpm(const N57Model *m,int dial)
{
 static const char *const high[]={"MSS","MS_S65","S55",NULL}; /* S54, S65, S85, S55: the red line is above 7500 */
 if(strncmp(m->identity,"DME / ",6))return dial?6000:5000;
 return dial?10000:is_ecu(m,high)?9000:7500;
}
#include "learn.h"
/* factor and offset of the unit on screen; NULL = the one of the definition */
static const char *unit_of(const N57Model *m,unsigned id,double *factor,double *offset)
{
 const char *u=n57_definition[id].unit;
 unsigned car=m->units==N57_UNITS_US?N57_CAR_F|N57_CAR_PSI|N57_CAR_MILES:m->units==N57_UNITS_METRIC?0u:m->car_units;
 *offset=0;
 if(id==N57_POWER){
  if(m->power==N57_POWER_CV){*factor=1.3596216173;return "CV";}
  if(m->power==N57_POWER_HP){*factor=1.3410220896;return "hp";}
 }else if(!strcmp(u,"C")){
  if(car&N57_CAR_F){*factor=1.8;*offset=32;return DEGREE "F";}
  *factor=1;return DEGREE "C";
 }else if(!strcmp(u,"hPa")){
  if(car&N57_CAR_PSI){*factor=0.0145037738;return "psi";}
  if(car&N57_CAR_KPA){*factor=0.1;return "kPa";}
 }else if(!strcmp(u,"bar")){
  if(car&N57_CAR_PSI){*factor=14.5037738;return "psi";}
  if((car&N57_CAR_KPA) && id!=N57_RAIL && id!=N57_RAIL_TARGET){*factor=100;return "kPa";} /* rail: six digits */
 }else if(!strcmp(u,"Nm")){
  if(car&N57_CAR_MILES){*factor=0.7375621493;return "lb-ft";}
 }else if(!strcmp(u,"deg")){
  *factor=1;return DEGREE;
 }else if(!strcmp(u,"km")){
  if(car&N57_CAR_MILES){*factor=0.6213711922;return "mi";}
 }
 *factor=1;return NULL;
}
double n57_convert(const N57Model *m,unsigned id,double value)
{
 double factor,offset;unit_of(m,id,&factor,&offset);
 return value*factor+offset;
}
double n57_display_value(const N57Model *m,unsigned id){return n57_convert(m,id,m->sample[id].value);}
const char *n57_display_unit(const N57Model *m,unsigned id)
{
 double factor,offset;const char *u=unit_of(m,id,&factor,&offset);
 return u?u:n57_definition[id].unit;
}
int n57_decimals(const N57Model *m,unsigned id)
{
 const char *u=n57_display_unit(m,id);
 if(!strcmp(u,"psi"))return id==N57_DPF_DIFF?2:id==N57_RAIL || id==N57_RAIL_TARGET?0:1;
 if(!strcmp(u,"kPa"))return id==N57_DPF_DIFF?1:0;
 return id==N57_BOOST || (id>=N57_CORR1 && id<=N57_CORR6) || id==N57_LAMBDA1 || id==N57_LAMBDA2 || id==N57_FUEL_LOW?2:id==N57_IGNITION || id==N57_BATTERY || id==N57_CHARGE || id==N57_OIL_BAR?1:0;
}
void n57_scale(const N57Model *m,unsigned id,float *min,float *max)
{
 double factor,offset,lo,hi,step=0.01;unsigned i;
 unit_of(m,id,&factor,&offset);
 lo=*min*factor+offset;hi=*max*factor+offset;
 if((factor!=1 || offset!=0) && id!=N57_POWER && hi>lo){
  for(i=0;step*10<hi-lo;i++)step*=i%3==1?2.5:2; /* 1, 2, 5, 10... */
  lo=step*floor(lo/step+1e-6);hi=step*ceil(hi/step-1e-6);
 }
 *min=(float)lo;*max=(float)hi;
}
int n57_boost_high(const N57Model *m,uint32_t now){return m->limits[2]>0 && above(m,N57_BOOST,m->limits[2],now);}
