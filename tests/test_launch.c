/* Opening from the BMW menu straight into the graphic view, being covered, and the session maxima. */
#include "n57/link.h"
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
static char engines[512];static unsigned engine_reads; /* what was learned */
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
 if(!strcmp(n,"engines.txt")){++engine_reads;return -1;}
 if(strcmp(n,"settings.ini") || !settings[0])return -1;
 strncpy(b,settings,s);return (long)strlen(settings);}
int cfw_file_write(int w,const char *n,const void *b,uint32_t s)
{
 assert(w==CFW_DATA);
 if(history_file(n))return 0;
 if(screens_file(w,n)){memcpy(file[0],b,s);file[0][s]=0;return 0;}
 if(!strcmp(n,"engines.txt")){memcpy(engines,b,s);engines[s]=0;return 0;}
 if(strcmp(n,"settings.ini"))return 0;
 memcpy(settings,b,s);settings[s]=0;++saves;return 0;}
int cfw_file_append(int w,const char *n,const void *b,uint32_t s){(void)w;(void)n;(void)b;(void)s;return -1;}
int cfw_file_remove(int w,const char *n){assert(w==CFW_DATA && screens_file(w,n));file[0][0]=0;return 0;}
static char row[32][64],title[64];static unsigned rows,sent,marked,screens,sets,checked;static int full=-1;
static uint32_t features;
uint32_t cfw_hmi_features(void){return features;}
int cfw_hmi_rows(const char *const *r,unsigned n){unsigned i;++sent;rows=n;marked=0;for(i=0;i<n;i++)strcpy(row[i],r[i]);return 0;}
int cfw_hmi_form(const CicFwHmiRowV1 *r,unsigned n){unsigned i;++sent;rows=n;marked=1;for(i=0;i<n;i++)strcpy(row[i],r[i].text);return 0;}
int cfw_hmi_screen(const CicFwHmiScreenV1 *s){++screens;strcpy(title,s->title);return 0;}
int cfw_hmi_options(const CicFwHmiOptionsV1 *o){++sets;checked=o->checked;return 0;}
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
 while(ms>=20){now+=20;ms-=20;a->tick(20);while(n57_link_recv(N57_TO_COLLECTOR,p))strcpy(asked,p);}
}
static void end_job(void){assert(!n57_collect_wanted());done(0);}
static int press(unsigned k){CicFwKeyEventV1 e;e.struct_size=sizeof e;e.key=k;e.steps=1;e.pressed=1;return a->key(&e);}
static void torque(double v)
{
 char p[80];
 n57_link_send(N57_TO_VIEW,"N57/1 CAP fffff 0 DDE / test");
 snprintf(p,sizeof p,"N57/1 P 1500 %g %lu 1",v,(unsigned long)now);n57_link_send(N57_TO_VIEW,p);run(40);
}
static double most(void){return seen.peak_valid[N57_TORQUE]?seen.peaks[N57_TORQUE]:-1;}
#ifndef CFW_HMI_BOOT
#define CFW_HMI_BOOT   4u
#define CFW_HMI_OPENED 5u
#endif
static void signal_of(unsigned id,double v)
{
 char p[80];snprintf(p,sizeof p,"N57/1 S %u %g %lu 1",id,v,(unsigned long)now);n57_link_send(N57_TO_VIEW,p);run(40);
}
int main(void)
{
 unsigned n;
 a=cfw_app_query();features=CICFW_HOST_CAP_HMI_SCREEN;
 strcpy(settings,"N57SETTINGS 4\nunits_cv 1\nfavorites 0 3 13\nlimits 0.00 0.00 0.00\nlayout 0\npopups 0\n");
 assert(!a->start());
 assert(rows==1 && !strcmp(row[0],"Live Monitor"));
 assert(full==-1);run(300);assert(full==1);full=-1;run(1000);assert(full==-1); /* once, by itself */
 assert(!a->open(0,1280,480));a->visible(1);run(40);
 torque(300);torque(120);assert(most()==300);
 /* The camera for a moment: same session. */
 a->visible(0);run(2000);a->visible(1);run(40);assert(most()==300 && full==-1);
 /* A long parking manoeuvre ends the session; the maxima stay and still grow. */
 n=jobs;a->visible(0);run(25000);assert(!n57_collect_wanted());end_job();
 a->visible(1);run(40);assert(jobs==n+1 && most()==300);torque(200);assert(most()==300);torque(350);assert(most()==350);
 /* The camera view that hands the entry's page back, or another menu in between: open again. */
 a->visible(0);a->hmi(CFW_HMI_LIST);assert(full==1);full=-1;a->visible(1);run(40);assert(most()==350);
 /* It cannot be shown: the list stays, without trying for ever. */
 a->visible(0);a->hmi(CFW_HMI_LIST);assert(full==1);full=-1;a->hmi(CFW_HMI_LIST);run(1000);assert(full==-1);
 a->select(0);assert(full==1);a->visible(1);run(40);assert(most()==350);
 /* BACK leaves for good: nothing opens it again, and the next time the maxima are new. */
 full=-1;press(2);assert(full==0);a->visible(0);a->hmi(CFW_HMI_LIST);assert(full==0 && rows==1);run(5000);assert(full==0);
 a->select(0);assert(full==1);a->visible(1);run(40);assert(most()==-1);torque(90);assert(most()==90);
  /* Twice the torque: the scale grows, is saved, and stays when the reader starts again. */
 for(n=0;n<4;n++)torque(700);
 assert(!strcmp(engines,"N57ENGINES 1\ntest 0 700 0 0\n") && n57_top(&seen,N57_TORQUE)==800);
 a->visible(0);run(25000);end_job();a->visible(1);run(40);torque(90);assert(n57_top(&seen,N57_TORQUE)==800 && engine_reads==1);
 a->visible(0);a->stop();
 { /* Started with the CIC: it watches without asking for the screen, and pops up. */
  unsigned n;
  strcpy(settings,"N57SETTINGS 4\nunits_cv 1\nfavorites 0 3 13\nlimits 110.00 0.00 0.00\nlayout 0\npopups 7\n");
  end_job();full=-1;n=jobs;assert(!a->start());a->hmi(CFW_HMI_BOOT);
  run(1000);assert(full==-1 && n57_collect_wanted() && jobs==n+1);
  n57_link_send(N57_TO_VIEW,"N57/1 CAP fffffffff 0 DDE / test");run(400);
  signal_of(N57_COOLANT,115);run(100);assert(notices==1 && strstr(notice,"coolant"));
  run(30000);assert(notices==1 && n57_collect_wanted()); /* once, and it goes on reading */
  signal_of(N57_REGEN,1);run(100);assert(notices==2 && strstr(notice,"regeneration"));
  refuse_notice=1;signal_of(N57_REGEN_DISTANCE,2);signal_of(N57_REGEN,0);run(100);assert(notices==2);
  refuse_notice=0;run(100);assert(notices==3 && strstr(notice,"finished")); /* a refused one is tried again */
  a->hmi(CFW_HMI_OPENED);run(400);assert(full==1);
  a->stop();assert(!n57_collect_wanted());
 }
 (void)work;(void)saves;(void)screens;(void)sets;(void)checked;(void)marked;(void)frefused;(void)title;
 puts("launch: opens by itself, camera, menus, BACK and session maxima OK");return 0;
}
