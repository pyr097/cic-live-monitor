/* The app as CFW runs it: entry, screen and engine session, with a fake collector and screen. */
#include "n57/link.h"
#include "n57/timer.h"
#include "n57/ui.h"
#include <cicfw/app.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t now=1000;
uint32_t cfw_time_ms(void){return now;}
void cfw_lock(void){}
void cfw_unlock(void){}
void cfw_log(const char *f,...){(void)f;}
static CfwJobFn work,done;static unsigned jobs;
int cfw_job(CfwJobFn w,CfwJobFn d,void *a){(void)a;work=w;done=d;++jobs;return 0;}
int cfw_job_cancelled(void){return 0;}
void n57_collect(void *a){(void)a;}
/* The Faults tab's logic is tested with the screen; here only the hand-over of the job thread. */
static int fbusy,fruns,frefused;
int faults_busy(void){return fbusy;}
void faults_refuse(void){++frefused;}
void faults_run(void){assert(!n57_collect_wanted());fbusy=1;++fruns;} /* the reader was told to stop first */
int faults_key(unsigned k,unsigned steps){(void)steps;return k==8?2:0;}
void faults_language(int on){(void)on;}
static char settings[256];static unsigned saves;
static char file[2][512]; /* screens.txt: in the CIC, on the USB drive */
static int screens_file(int w,const char *n){assert(w==CFW_DATA || w==CFW_USB);return !strcmp(n,"screens.txt");}
static int history_file(const char *n){return !strcmp(n,"dpf-history.txt") || !strcmp(n,"times.txt");}
static unsigned notices,refuse_notice;static char notice[96];
uint32_t cfw_unix_time(void){return 1798500000u+now/1000u;}
int cfw_hmi_notice(const char *text,uint32_t ms,uint32_t style){assert(ms && !style);if(refuse_notice)return -1;++notices;snprintf(notice,sizeof notice,"%s",text);return 0;}
long cfw_file_size(int w,const char *n){return screens_file(w,n) && file[w==CFW_USB][0]?(long)strlen(file[w==CFW_USB]):-1;}
long cfw_file_read(int w,const char *n,uint32_t o,void *b,uint32_t s)
{
 if(history_file(n))return -1;
 if(screens_file(w,n)){const char *f=file[w==CFW_USB];assert(!o && s>N57_SCREENS_BYTES);if(!*f)return -1;strcpy(b,f);return (long)strlen(f);}
 if(!settings[0])return -1;
 strncpy(b,settings,s);return (long)strlen(settings);}
int cfw_file_write(int w,const char *n,const void *b,uint32_t s)
{
 assert(w==CFW_DATA);
 if(history_file(n))return 0;
 if(screens_file(w,n)){memcpy(file[0],b,s);file[0][s]=0;return 0;}
 assert(!strcmp(n,"settings.ini"));memcpy(settings,b,s);settings[s]=0;++saves;return 0;}
int cfw_file_append(int w,const char *n,const void *b,uint32_t s){(void)w;(void)n;(void)b;(void)s;return -1;}
int cfw_file_remove(int w,const char *n){assert(w==CFW_DATA && screens_file(w,n));file[0][0]=0;return 0;}
static char row[32][64];static unsigned rows;static int full=-1;
int cfw_hmi_rows(const char *const *r,unsigned n){unsigned i;rows=n;for(i=0;i<n;i++)strcpy(row[i],r[i]);return 0;}
int cfw_hmi_fullscreen(int on){full=on;return 0;}
/* the graphic view is tested in test_ui.c */
static lv_disp_drv_t driver;static lv_disp_t display={.driver=&driver};static unsigned drawn;static N57Model seen;
lv_disp_t *lv_disp_get_default(void){return &display;}
void lv_timer_set_period(lv_timer_t *t,uint32_t p){(void)t;(void)p;}
int n57_ui_init(N57Ui *u,int w,int h){(void)w;(void)h;u->ease=1;return 0;}
void n57_ui_update(N57Ui *u,const N57Model *m,uint32_t t){(void)u;(void)t;++drawn;seen=*m;}
void n57_ui_fps(N57Ui *u,unsigned t){(void)u;(void)t;}

static const CfwApp *a;static char asked[N57_WIRE_MAX];
static void run(unsigned ms)
{
 char p[N57_WIRE_MAX];
 while(ms>=20){now+=20;ms-=20;a->tick(20);while(n57_link_recv(N57_TO_COLLECTOR,p))if(strcmp(p,"N57/1 TYRES") && strcmp(p,"N57/1 DYNAMICS") && strncmp(p,"N57/1 GEARBOX",13))strcpy(asked,p);}
}
static void end_job(void){assert(!n57_collect_wanted());done(0);}
static int press(unsigned k){CicFwKeyEventV1 e;e.struct_size=sizeof e;e.key=k;e.steps=1;e.pressed=1;return a->key(&e);}
static void choose(unsigned setting){unsigned i;for(i=0;i<20 && seen.selected!=setting;i++){press(10);run(40);}assert(seen.selected==setting);}
int main(void)
{
 unsigned n;
 strcpy(settings,"N57SETTINGS 4\nunits_cv 1\nfavorites 0 3 13\nlimits 0.00 0.00 0.00\nlayout 0\npopups 0\n"); /* nothing watched: see test_launch */
 a=cfw_app_query();assert(!a->start());
 assert(rows==1 && !strcmp(row[0],"Live Monitor"));
 a->select(1);a->select(-1);assert(full<0 && !jobs); /* nothing is asked before the monitor opens */
 /* The entry opens the monitor by itself, and the screen starts the engine session. */
 run(300);assert(full==1 && !jobs);
 assert(!a->open(0,1280,480));a->visible(1);
 assert(jobs==1 && n57_collect_wanted());
 n57_link_send(N57_TO_VIEW,"N57/1 CAP fffff 0 DDE / test");
 n57_link_send(N57_TO_VIEW,"N57/1 T ECU identificada / valores de solo lectura");
 run(100);assert(drawn && !strncmp(asked,"N57/1 PAGE 0 ",13) && seen.layout==0 && seen.power==N57_POWER_HP);
 /* Covered (camera): nothing is read. Uncovered: the same page and session. */
 a->visible(0);run(320);assert(!strcmp(asked,"N57/1 PAGE 4 0 0"));
 a->visible(1);run(320);assert(!strncmp(asked,"N57/1 PAGE 0 ",13) && jobs==1);
 /* Covered and back through the entry: it shows itself again. */
 a->visible(0);full=-1;a->hmi(CFW_HMI_LIST);assert(rows==1 && full==1);a->visible(1);
 /* BACK: detail, then out. The reading stops after a while. */
 assert(press(8)==1 && full==1);press(2);assert(full==1);press(2);assert(full==0);
 a->visible(0);full=-1;a->hmi(CFW_HMI_LIST);assert(full<0); /* left on purpose: the row stays */
 n=drawn;run(10000);assert(n57_collect_wanted());run(10100);assert(drawn==n && !n57_collect_wanted());
 /* Asked for again before the collector has ended: it starts over. */
 a->select(0);assert(full==1);a->visible(1);assert(jobs==1 && n57_collect_wanted());
 n57_collect_run(0);end_job();assert(jobs==2 && n57_collect_wanted());
 n57_link_send(N57_TO_VIEW,"N57/1 CAP fffff 0 DDE / test");run(40);
 /* Screens of the user, from the rows of Settings. */
 for(n=0;n<6 && seen.page!=N57_SETTINGS;n++){press(12);run(40);}
 assert(seen.page==N57_SETTINGS);
 choose(9);press(8);run(40);assert(!strcmp(seen.screens_note,"no hay CFW_DATA/n57-monitor/screens.txt"));
 strcpy(file[1],"LIVESCREENS 1\npage \"Track\"\nnumber speed 0 0 2 1\n");
 press(8);run(40);assert(!strcmp(seen.screens_note,"linea 3, valor desconocido") && !file[0][0]);
 /* A list of the original app is accepted in the file, though this fork does not show it. */
 strcpy(file[1],"LIVESCREENS 1\nalert oil 120\npage \"Track\"\ngauge rpm 0 0 4 5\nnumber coolant 4 0 2 2\nstock engine\nlist \"Mine\"\nvalue oil\n");
 n=saves;press(8);run(40);assert(!strcmp(seen.screens_note,"pantallas importadas") && !strcmp(file[0],file[1]) && saves>n);
 assert(strstr(settings,"limits 0.00 120.00"));
 strcpy(file[1],"broken");press(8);run(40);assert(!strncmp(seen.screens_note,"linea 1,",8) && !strncmp(file[0],"LIVESCREENS",11));
 for(n=0;n<6 && seen.page!=N57_PAGES;n++){press(12);run(40);}
 assert(seen.page==N57_PAGES && !strcmp(asked,"N57/1 PAGE 1 7 0")); /* rpm, coolant and the oil alert */
 /* Position and speed go to the collector while the log runs. */
 n57_link_send(N57_TO_VIEW,"N57/1 LOGSTATE 1 0");run(40);
 {static const unsigned char where[]={0,9,0,'1',0,'2',0,',',0,'-',0,'3',0,0},fast[]={0,0,0,231,0,0,3,102},no[]={0,9,0,'0',0,',',0,'0',0,0};
  char p[N57_WIRE_MAX];
  while(n57_link_recv(N57_TO_COLLECTOR,p)){}
  a->data(230,no,sizeof no);assert(!n57_link_recv(N57_TO_COLLECTOR,p));
  a->data(230,where,sizeof where);assert(n57_link_recv(N57_TO_COLLECTOR,p) && !strcmp(p,"N57/1 POS 12 -3"));
  a->data(231,fast,sizeof fast);assert(n57_link_recv(N57_TO_COLLECTOR,p) && !strcmp(p,"N57/1 SPEED 87"));
  a->data(238,fast,sizeof fast);assert(!n57_link_recv(N57_TO_COLLECTOR,p));}
 /* The next start of the app takes the copy of the CIC, and the usual screens come back on request. */
 a->visible(0);a->stop();end_job();assert(!a->start() && rows==1);
 a->select(0);a->visible(1);run(40);assert(seen.screens && seen.screens->pages==2);
 n57_link_send(N57_TO_VIEW,"N57/1 CAP fffff 0 DDE / test");run(40);
 for(n=0;n<6 && seen.page!=N57_SETTINGS;n++){press(12);run(40);}
 choose(10);press(8);run(40);assert(!file[0][0] && !strcmp(seen.screens_note,"pantallas de serie") && !seen.screens->pages);
 { /* Acceleration is timed on its page only; the tyres are asked for on the Live tab only. */
  unsigned v,k;char p[N57_WIRE_MAX];int tyres;
#define DRIVE() do{for(v=0;v<=110;v+=10){unsigned char b[8]={0,0,0,231,0,0,(unsigned char)(v*10>>8),(unsigned char)(v*10)};a->data(231,b,sizeof b);run(500);}}while(0)
  for(n=0;n<8 && seen.page!=N57_DRIVE;n++){press(12);run(40);}
  DRIVE();assert(!seen.timer->run[0].count && seen.timer->state==N57_TIMER_NO_SPEED && seen.place.speed_known);
  for(k=0;k<N57_LAYOUTS;k++){
   while(n57_link_recv(N57_TO_COLLECTOR,p)){}
   now+=400;a->tick(20);for(tyres=0;n57_link_recv(N57_TO_COLLECTOR,p);)tyres|=!strcmp(p,seen.layout==N57_GFORCE?"N57/1 DYNAMICS":"N57/1 TYRES");
   assert(tyres);press(10);run(40);
  }
  press(12);run(40);assert(seen.page==N57_ENGINE);while(n57_link_recv(N57_TO_COLLECTOR,p)){}
  now+=400;a->tick(20);for(tyres=0;n57_link_recv(N57_TO_COLLECTOR,p);){assert(strcmp(p,"N57/1 TYRES") && strcmp(p,"N57/1 DYNAMICS"));tyres|=!strcmp(p,"N57/1 GEARBOX 3");}
  assert(tyres); /* the lever, for the colours */
  /* The lever: D/S brings the Sport mode on every page, D the usual one. Each keeps its layout; the lever itself saves nothing. */
  {char gear[N57_WIRE_MAX];
#define LEVER(sport) do{sprintf(gear,"N57/1 GEAR 68 3 %u %u 2 1 88.0 %lu",sport?2u:1u,sport,(unsigned long)now);n57_link_send(N57_TO_VIEW,gear);run(40);}while(0)
   LEVER(1u);assert(seen.sporty && seen.page==N57_ENGINE);press(11);run(40);assert(seen.page==N57_DRIVE && seen.layout==N57_SPORT && seen.gear.gear==3);
   {n=saves;press(12);run(40);assert(saves==n);press(11);run(40);assert(saves==n);}
   LEVER(0u);assert(seen.layout==0 && !seen.sporty);
   LEVER(1u);press(10);run(40);assert(seen.layout==N57_GFORCE && strstr(settings,"\nlayout 0") && strstr(settings,"sport_layout 7"));LEVER(0u);assert(seen.layout==0);
   press(10);run(40);assert(seen.layout==1 && strstr(settings,"\nlayout 1") && strstr(settings,"sport_layout 7"));LEVER(1u);assert(seen.layout==N57_GFORCE);LEVER(0u);assert(seen.layout==1);press(9);run(40);
   press(12);run(40);assert(seen.page==N57_ENGINE);while(n57_link_recv(N57_TO_COLLECTOR,p)){}}
  press(10);press(8);press(8);run(40);assert(seen.view_at==N57_VIEW_TIMES);
  DRIVE();assert(seen.timer->run[0].count==1);n=(unsigned)(seen.timer->run[0].best[0]*10+.5f);assert(n>=45 && n<=55);
  press(2);DRIVE();assert(seen.timer->run[0].count==1);press(2);run(40);assert(!seen.view_at);
  /* Standing before the page opens, without another word from the CIC: it is ready all the same. */
  {static const unsigned char still[]={0,0,0,231,0,0,0,0};a->data(231,still,sizeof still);}
  run(9000);press(8);press(8);run(100);assert(seen.view_at==N57_VIEW_TIMES && seen.timer->state==N57_TIMER_READY);
  press(2);press(2);run(40);assert(!seen.view_at && seen.timer->state==N57_TIMER_NO_SPEED);
#undef DRIVE
 }
 a->visible(0);a->hmi(CFW_HMI_LIST);
 { /* Faults tab: reading pauses for a fault job and comes back by itself. */
  unsigned before;
  a->select(0);a->visible(1);run(40);n57_link_send(N57_TO_VIEW,"N57/1 CAP fffff 0 DDE / test");run(40);
  for(n=0;n<8 && seen.page!=N57_FAULTS;n++){press(11);run(40);}
 assert(seen.page==N57_FAULTS && n57_collect_wanted());
  before=jobs;press(8);assert(fruns==1 && !n57_collect_wanted());
  end_job();run(100);assert(jobs==before && !n57_collect_wanted()); /* waits while the car is asked */
  a->visible(0);a->visible(1);run(40);assert(jobs==before && !n57_collect_wanted()); /* left and came back */
  fbusy=0;run(40);assert(jobs==before+1 && n57_collect_wanted());
  assert(seen.page==N57_FAULTS); /* and the tab is still in front */
  n57_link_send(N57_TO_VIEW,"N57/1 LOGSTATE 1 0");run(40);
  press(8);assert(frefused==1 && fruns==1 && n57_collect_wanted()); /* not while the CSV log runs */
  /* A log goes on without a view while the engine gives values, and ends 5 minutes after the last one. */
  a->visible(0);
  {char q[80];int i;
   for(i=0;i<60;i++){snprintf(q,sizeof q,"N57/1 P 1500 200 %lu 1",(unsigned long)now);n57_link_send(N57_TO_VIEW,q);run(1000);assert(n57_collect_wanted());}
   run(290000);assert(n57_collect_wanted());run(20000);assert(!n57_collect_wanted());}
 }
 a->stop();assert(!n57_collect_wanted());
 (void)work;
 puts("main: entry, covered screen, session kept and restarted, screens of the user, faults OK");return 0;
}
