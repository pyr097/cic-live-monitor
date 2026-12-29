/* Isolated CFW app: the list of views, the BMW pages and the graphic view, all on the app thread.
 * The engine is read by the collector, a CFW job. */
#include <cicfw/app.h>
#include <stdio.h>
#include <string.h>
#include "n57/bmw.h"
#include "n57/check.h"
#include "n57/faults.h"
#include "n57/i18n.h"
#include "n57/link.h"
#include "n57/place.h"
#include "n57/storage.h"
#include "n57/timer.h"
#include "n57/watch.h"
#include "n57/ui.h"

/* 1: the entry opens on a list of views, with the BMW pages. 0: it opens the graphic view itself. */
#ifndef N57_BMW_LISTS
#define N57_BMW_LISTS 0
#endif
#define LAUNCH_MS 200u    /* after the start: CFW must know the app before it can show it */
#define KEEP_MS 20000u    /* back in the list, the engine stays connected for the next page */
#define PAINT_MS 500u     /* BMW rows */
#define FRAME_MS 33u      /* graphic view; needle easing runs at this rate */
#define BARS_MS 15u       /* the Bars layout repaints so little that every turn of CFW can draw it */
#define PAGE_MS 300u      /* what to read is repeated: the queue may have been full */
#define EASE_OFF_MS 40u   /* average frame above this: needles jump to each value */
#define EASE_ON_MS 25u

enum View {LIST,BMW,GRAPHIC};
static N57Bmw bmw;        /* both views share its model and client */
static N57Ui ui;
static N57BmwRow painted[N57_BMW_ROWS]; /* rows on the screen: a selection refers to these */
static unsigned view,shown;             /* shown: the BMW page or the graphic view is in front */
static int running,reading;             /* the job exists; a view wants it */
static uint32_t closed_ms,page_ms,paint_ms,frame_ms;
static int held;                         /* reading is paused while the Faults tab asks the car */
static unsigned sent_page;
/* The graphic view: quit = the user left it with BACK. away = something else covers it (reversing
 * camera, another menu), so coming back to the entry shows it again. */
static int launching,quit,away;
static uint32_t launch_ms;
static struct {uint32_t since;unsigned frames,drew,ms,most,kpx;} perf;
#ifndef CFW_HMI_BOOT /* added by the CFW fork */
#define CFW_HMI_BOOT   4u
#define CFW_HMI_OPENED 5u
#endif
static N57Screens screens;              /* pages and lists of the user; all zero = the usual ones */
/* Pop-ups and the history of the filter go on while no screen is shown. */
static N57Watch watch;
static N57Dpf dpf;
static N57Timer timer;
#define DPF_FILE "dpf-history.txt"
#define TIMES_FILE "times.txt"
static N57Check check;
static N57Pull pull;
#define CHECK_FILE "checks.txt"
static void history_load(void)
{
 static int loaded;static char text[N57_DPF_FILE_BYTES];long n;
 bmw.m.dpf=&dpf;bmw.m.timer=&timer;bmw.m.check=&check;bmw.m.pull=&pull;
 if(loaded)return;
 loaded=1;
 n=cfw_file_read(CFW_DATA,DPF_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_dpf_read(&dpf,text);}else n57_dpf_clear(&dpf);
 n=cfw_file_read(CFW_DATA,TIMES_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_timer_read(&timer,text);}
 n=cfw_file_read(CFW_DATA,CHECK_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_check_read(&check,text);}
}
static void dpf_save(void)
{
 static char text[N57_DPF_FILE_BYTES];int n=n57_dpf_write(&dpf,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,DPF_FILE,text,(uint32_t)n))cfw_log("DPF history not saved");
}
static void times_save(void)
{
 char text[128];int n=n57_timer_write(&timer,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,TIMES_FILE,text,(uint32_t)n))cfw_log("times not saved");
}
static void check_save(void)
{
 static char text[N57_CHECK_FILE_BYTES];int n=n57_check_write(&check,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,CHECK_FILE,text,(uint32_t)n))cfw_log("engine checks not saved");
}
#define PAGES (N57_USER_LISTS+1u)
/* BMW pages in the order of the menu: the lists of the user take the place of the three with values. */
static unsigned menu(unsigned out[PAGES])
{
 unsigned i,n=0;
 if(screens.lists)for(i=0;i<screens.lists;i++)out[n++]=N57_USER_LIST+i;
 else {out[n++]=N57_DRIVE;out[n++]=N57_ENGINE;out[n++]=N57_DPF;}
 out[n++]=N57_SETTINGS;return n;
}

/* ---- engine ---- */

static void ended(void *);

/* The Monitor tab's arrangement, one byte per value. */
#define MONITOR "monitor-layout.bin"
static void monitor_load(N57Model *m)
{
 unsigned char id[N57_PAGE_SLOTS];long n=cfw_file_read(CFW_DATA,MONITOR,0,id,sizeof id),i;
 N57Mask seen=0;
 m->mon_count=0;
 for(i=0;i<n;i++)if(id[i]<N57_DPF_DIFF_FLT && !(seen&N57_BIT(id[i]))){seen|=N57_BIT(id[i]);m->mon[m->mon_count++]=id[i];}
}
#define LANGUAGE_FILE "language.bin"
static unsigned cic_code; /* mmi.language as the CIC last gave it */
static void apply_language(void)
{
 n57_language=n57_language_for(bmw.m.lang_choice,cic_code);
 bmw.spanish=bmw.m.spanish=n57_language==N57_LANG_ES;
 faults_language(n57_language==N57_LANG_ES);
}
static void language_load(N57Model *m)
{
 unsigned char choice=0;
 if(cfw_file_read(CFW_DATA,LANGUAGE_FILE,0,&choice,1)!=1 || choice>=N57_LANGS)choice=0;
 m->lang_choice=choice;apply_language();
}
static void begin(void)
{
 uint32_t next=bmw.client.pending.next; /* the collector ignores a command it has already seen */
 N57Model *m=&bmw.m;
 static double peaks[N57_SIGNALS];static unsigned char valid[sizeof m->peak_valid];
 /* A new session after a long parking manoeuvre is still the same drive: the maxima stay. */
 memcpy(peaks,m->peaks,sizeof peaks);memcpy(valid,m->peak_valid,sizeof valid);
 n57_bmw_reset(&bmw);bmw.client.pending.next=next;m->spanish=bmw.spanish;
 memcpy(m->peaks,peaks,sizeof peaks);memcpy(m->peak_valid,valid,sizeof valid);
 m->popups=N57_POP_ALL;n57_settings_load(m);monitor_load(m);language_load(m);history_load();bmw.loaded=1;
 strcpy(m->status,"Identificando ECU");
 n57_link_clear();n57_collect_run(1);sent_page=N57_PAGES;
 if(cfw_job(n57_collect,ended,NULL)){
  n57_collect_run(0);reading=0;strcpy(m->status,"No se pudo iniciar el servicio");return;
 }
 running=1;
}
static void ended(void *arg)
{
 (void)arg;running=0;
 if(reading)begin(); /* asked for again while it was closing */
}
static void read_engine(void)
{
 if(faults_busy()){held=1;return;} /* the app has one job thread */
 reading=1;
 if(running)n57_collect_run(1);else begin();
}
static void stop_reading(void)
{
 reading=0;n57_collect_run(0);
}

/* The reader again after the Faults tab, keeping the page and what is known about the car. */
static void resume(void)
{
 held=0;reading=1;n57_link_clear();n57_collect_run(1);sent_page=N57_PAGES;
 if(cfw_job(n57_collect,ended,NULL)){n57_collect_run(0);reading=0;return;}
 running=1;
}

/* Nothing is read for a view that is not in front, except a log in progress. */
static void ask(uint32_t now)
{
 char packet[N57_WIRE_MAX];N57Model *m=&bmw.m;
 /* A page of the user is read as fast as the Engine page. */
 unsigned page=!shown?(unsigned)N57_SETTINGS:view==GRAPHIC?m->page:bmw.page;
 N57Mask need=!shown?0:view==GRAPHIC?n57_needed(m):n57_bmw_needed(&bmw);
 if(page>=N57_PAGES)page=N57_ENGINE;
 if(bmw.loaded)need|=n57_watch_mask(m);
 if(shown && view==GRAPHIC && m->view_at==2)page=N57_ENGINE; /* rail pressure as often as on the Monitor tab */
 if(page!=sent_page || (uint32_t)(now-page_ms)>=PAGE_MS){
  snprintf(packet,sizeof packet,"N57/1 PAGE %u %llx %u",page,need,m->secondary);
  if(!n57_link_send(N57_TO_COLLECTOR,packet)){page_ms=now;sent_page=page;}
 }
 if(bmw.client.pending.id && (uint32_t)(now-bmw.client.pending.sent)>=250u &&
    !n57_link_send(N57_TO_COLLECTOR,bmw.client.pending.packet))bmw.client.pending.sent=now;
}
static void save(void)
{
 if(n57_settings_save(&bmw.m))strcpy(bmw.m.status,"No se pudieron guardar ajustes");
}

/* The import and the way back to the usual screens. The file is checked before anything changes. */
static void change_screens(int import)
{
 N57Model *m=&bmw.m;static N57Screens fresh;unsigned line=0,i;int rc=0;
 if(!import){
  rc=n57_screens_reset();if(!rc)memset(&screens,0,sizeof screens);
  strcpy(m->screens_note,rc?"no se pudo guardar":"pantallas de serie");
 }else {
  rc=n57_screens_import(&fresh,&line);
  if(rc>0)snprintf(m->screens_note,sizeof m->screens_note,"linea %u, %s",line,n57_screens_error(rc));
  else strcpy(m->screens_note,!rc?"pantallas importadas":rc==-1?"no hay CFW_DATA/n57-monitor/screens.txt":"no se pudo guardar");
  if(!rc){
   screens=fresh;
   for(i=0;i<3;i++)if(screens.alerts>>i&1u)m->limits[i]=screens.alert[i];
   if(screens.alerts)save();
  }
 }
 cfw_log("screens: %s",m->screens_note);
 m->screens_serial++;
 if(m->page>=N57_PAGES)m->page=N57_SETTINGS;
}

/* ---- BMW list and pages ---- */

static void show_list(void)
{
 char text[PAGES+1][CICFW_ROW_MAX];const char *row[PAGES+1];unsigned i,n=0,page[PAGES],count=menu(page);
 if(!N57_BMW_LISTS){ /* seen only after leaving with BACK */
  row[0]="Live Monitor";cfw_hmi_rows(row,1);return;
 }
 n57_bmw_text(&bmw,"Vista grafica",text[n++],CICFW_ROW_MAX);
 if(cfw_hmi_features() & CICFW_HOST_CAP_HMI_SCREEN)
  for(i=0;i<count;i++)n57_bmw_title(&bmw,page[i],text[n++],CICFW_ROW_MAX);
 for(i=0;i<n;i++)row[i]=text[i];
 cfw_hmi_rows(row,n);
}
static void show_page(int always)
{
 static N57BmwRow now[N57_BMW_ROWS];CicFwHmiRowV1 mark[N57_BMW_ROWS];const char *row[N57_BMW_ROWS];
 int form;unsigned i,n=n57_bmw_rows(&bmw,now,cfw_time_ms(),&form);
 if(!always && !memcmp(now,painted,sizeof now))return;
 memcpy(painted,now,sizeof now);
 for(i=0;i<n;i++){
  row[i]=mark[i].text=painted[i].text;mark[i].kind=painted[i].kind;mark[i].checked=painted[i].checked;
 }
 if(form)cfw_hmi_form(mark,n);else cfw_hmi_rows(row,n);
}
/* Options menu of the page (OPTION key). */
static void options(int log_changed)
{
 char text[3][CICFW_ROW_MAX];CicFwHmiOptionsV1 o;
 memset(&o,0,sizeof o);o.struct_size=sizeof o;
 n57_bmw_text(&bmw,"Reiniciar maximos de sesion",text[0],sizeof text[0]);
 n57_bmw_text(&bmw,"Exportar registros a USB",text[1],sizeof text[1]);
 n57_bmw_text(&bmw,"Registro CSV",text[2],sizeof text[2]);
 o.checked=log_changed?!bmw.m.logging:bmw.m.logging; /* the collector confirms later */
 o.entry[0]=text[0];o.entry[1]=text[1];o.check=text[2];
 cfw_hmi_options(&o);
}
static void open_page(unsigned page)
{
 char title[CICFW_ROW_MAX];CicFwHmiScreenV1 s;
 n57_bmw_open(&bmw,page);
 view=BMW;shown=1;read_engine();
 n57_bmw_title(&bmw,page,title,sizeof title);
 options(0);
 memset(&s,0,sizeof s);s.struct_size=sizeof s;s.title=title; /* no label: it would take one row of values */
 cfw_hmi_screen(&s);
 show_page(1);paint_ms=cfw_time_ms();
}
static void open_graphic(void)
{
 N57Model *m=&bmw.m;
 m->page=n57_first_page(m);m->selected=m->detail=m->moved=0;
 m->history_count=m->history_head=0;
 if(m->page==N57_SETTINGS)m->selected=n57_first_setting(m);
 else if(m->available)while(!(m->available>>m->selected&1u))m->selected++;
 launching=0;
 cfw_hmi_fullscreen(1);
}
static void select_row(int row)
{
 if(row<0)return;
 if(view==BMW){
  unsigned action;
  if(row>=(int)N57_BMW_ROWS)return;
  action=painted[row].action;
  if(action==N57_BMW_IMPORT || action==N57_BMW_STOCK)change_screens(action==N57_BMW_IMPORT);
  else if(n57_bmw_select(&bmw,action,painted[row].arg))save();
  if(action==N57_BMW_LOG)options(1);
  show_page(0);
 }else if(!row)open_graphic();
 else if(N57_BMW_LISTS && cfw_hmi_features() & CICFW_HOST_CAP_HMI_SCREEN){
  unsigned page[PAGES],count=menu(page);
  if((unsigned)row<=count)open_page(page[row-1]);
 }
}
static void leave_front(void)
{
 if(shown)closed_ms=cfw_time_ms();
 shown=0;
}
static void hmi(uint32_t id)
{
 unsigned action=id==CICFW_HMI_OPTION1?N57_BMW_RESET:id==CICFW_HMI_OPTION2?N57_BMW_EXPORT:
  id==CICFW_HMI_CHECK?N57_BMW_LOG:N57_BMW_NONE;
 if(id==CFW_HMI_BOOT){ /* started with the CIC: read in the background, no screen */
  launching=0;away=0;closed_ms=cfw_time_ms();
  if(!reading)read_engine();
 }else if(id==CFW_HMI_OPENED){
  if(!shown){launching=1;launch_ms=cfw_time_ms();away=0;}
 }else if(id==CFW_HMI_LIST){
  if(view==BMW){leave_front();view=LIST;}
  show_list();
  /* Once per time it was covered: if it cannot be shown, the list stays. */
  if(!N57_BMW_LISTS && away && !shown){away=0;cfw_hmi_fullscreen(1);}
 }else if(id==CFW_HMI_HIDDEN){if(view==BMW)leave_front();}
 else if(id==CFW_HMI_SHOWN){
  if(view==BMW){shown=1;read_engine();show_page(1);}
 }else if(action && view==BMW){
  n57_bmw_select(&bmw,action,0);
  if(action==N57_BMW_LOG)options(1);
  show_page(0);
 }
}

/* ---- graphic view ---- */

static void drawn(lv_disp_drv_t *d,uint32_t ms,uint32_t px)
{
 (void)d;(void)ms; /* the clock of LVGL stands still while it draws */
 perf.frames++;perf.drew=1;perf.kpx+=px/1000u;
}
static int open_screen(CicFwUi *unused,int width,int height)
{
 lv_disp_t *d=lv_disp_get_default();
 (void)unused;
 if(width<640 || height<400 || !d)return -1;
 d->driver->monitor_cb=drawn;
 if(d->refr_timer)lv_timer_set_period(d->refr_timer,FRAME_MS);
 return n57_ui_init(&ui,width,height);
}
static void visible(int on)
{
 uint32_t now=cfw_time_ms();
 if(on){
  if(quit)memset(bmw.m.peak_valid,0,sizeof bmw.m.peak_valid); /* opened anew: new maxima */
  launching=quit=away=0;
  view=GRAPHIC;shown=1;read_engine();
  memset(&perf,0,sizeof perf);perf.since=now;frame_ms=now-FRAME_MS;
 }else {leave_front();view=LIST;away=!quit;}
}
static int key(const CicFwKeyEventV1 *k)
{
 N57Model *m=&bmw.m;unsigned bank=m->secondary,cv=m->units_cv,layout=m->layout,popups=m->popups;
 unsigned favorites[3];double limits[3];int command;
 memcpy(favorites,m->favorites,sizeof favorites);memcpy(limits,m->limits,sizeof limits);
 if(m->page==N57_FAULTS && k->pressed){
  int used=faults_key(k->key,k->steps);
  if(used==2){
   if(m->logging)faults_refuse();
   else {held=1;stop_reading();faults_run();}
  }
  if(used)return 1;
 }
 command=n57_key(m,k->key,k->steps,k->pressed);
 if(bank!=m->secondary)n57_client_bank(m);
 if(command==N57_CMD_EXIT){quit=1;cfw_hmi_fullscreen(0);}
 else if(command==N57_CMD_IMPORT || command==N57_CMD_STOCK)change_screens(command==N57_CMD_IMPORT);
 else if(command==N57_CMD_TIMES){n57_timer_clear(&timer);times_save();}
 else if(command==N57_CMD_CHECK)n57_check_start(&check);
 else if(command==N57_CMD_PULL)n57_pull_arm(&pull);
 else if(command==N57_CMD_MONITOR){
  if(cfw_file_write(CFW_DATA,MONITOR,m->mon,m->mon_count))cfw_log("monitor layout not saved");
 }
 else if(command==N57_CMD_LANGUAGE){
  unsigned char choice=(unsigned char)m->lang_choice;
  if(cfw_file_write(CFW_DATA,LANGUAGE_FILE,&choice,1))cfw_log("language not saved");
  apply_language();
 }
 else if(command!=N57_CMD_NONE)n57_client_command(m,&bmw.client,command);
 if(cv!=m->units_cv || layout!=m->layout || popups!=m->popups || memcmp(favorites,m->favorites,sizeof favorites) ||
    memcmp(limits,m->limits,sizeof limits))save();
 return 1;
}
static void draw(uint32_t now,uint32_t elapsed)
{
 static uint32_t was;
 uint32_t span=now-perf.since,frame=bmw.m.page==N57_DRIVE && bmw.m.layout==2?BARS_MS:FRAME_MS;
 if(frame!=was){lv_disp_t *d=lv_disp_get_default();if(d && d->refr_timer)lv_timer_set_period(d->refr_timer,frame);was=frame;}
 /* CFW rests after a frame as long as it took, sending it to the screen included. */
 if(perf.drew){unsigned ms=elapsed/2u;perf.ms+=ms;if(ms>perf.most)perf.most=ms;perf.drew=0;}
 n57_tick(&bmw.m,now);
 if((uint32_t)(now-frame_ms)>=frame){n57_ui_update(&ui,&bmw.m,now);frame_ms=now;}
 if(span>=5000u){
  unsigned mean=perf.frames?perf.ms/perf.frames:0,ease=ui.ease;
  n57_ui_fps(&ui,perf.frames*10000u/span);
  /* Gliding needles repaint the gauges every frame: drop them while frames are slow. */
  if(mean>EASE_OFF_MS)ui.ease=0;else if(mean<EASE_ON_MS)ui.ease=1;
  cfw_log("perf: fps=%u.%u draw=%u max=%u kpx=%u easing=%u",perf.frames*1000u/span,perf.frames*10000u/span%10u,
          mean,perf.most,perf.frames?perf.kpx/perf.frames:0,ui.ease);
  if(ease!=ui.ease)cfw_log("perf: needle easing %s",ui.ease?"on":"off");
  memset(&perf,0,sizeof perf);perf.since=now;
 }
}

/* ---- app ---- */

static int start(void)
{
 unsigned line=0;int rc=n57_screens_load(&screens,&line);
 if(rc>0)cfw_log("screens: line %u, %s",line,n57_screens_error(rc));
 bmw.m.screens=&screens;n57_bmw_reset(&bmw);show_list();
 launching=!N57_BMW_LISTS;launch_ms=cfw_time_ms();quit=away=0;
 history_load();
 return 0;
}
static void stop(void){stop_reading();}
/* The check and the recorder run only while their screen is in front. */
static void measure(uint32_t now)
{
 const N57Model *m=&bmw.m;int front=shown && view==GRAPHIC;
 double speed=timer.state!=N57_TIMER_NO_SPEED && (uint32_t)(now-timer.at)<5000u?(double)timer.speed:-1.0;
 n57_check_coolant(&check,m,now);
 if(front && m->view_at==1 && m->page==N57_ENGINE){
  if(n57_check_feed(&check,m,speed,now,cfw_unix_time()))check_save();
 }else n57_check_cancel(&check);
 if(front && m->view_at==2 && m->page==N57_CHARTS)n57_pull_feed(&pull,m,now);
 else n57_pull_cancel(&pull);
}
/* Pop-ups only while the monitor is not in front: its own screen covers the line of the car. */
static void look(uint32_t now)
{
 int what;
 if(n57_watch(&watch,&dpf,&bmw.m,now,cfw_unix_time()))dpf_save();
 if(shown)return;
 what=n57_watch_take(&watch);
 if(what>=0 && cfw_hmi_notice(n57_watch_text(what,n57_language),10000u,0))
  watch.pending|=1u<<what; /* try again */
}
static void tick(uint32_t elapsed)
{
 char packet[N57_WIRE_MAX];int n;uint32_t now=cfw_time_ms();
 if(launching && (uint32_t)(now-launch_ms)>=LAUNCH_MS)open_graphic();
 if(reading && running){
  while((n=n57_link_recv(N57_TO_VIEW,packet))>0)n57_client_packet(&bmw.m,&bmw.client,packet,(size_t)n);
  ask(now);
  if(bmw.loaded){look(now);measure(now);}
  if(!shown && (uint32_t)(now-closed_ms)>=KEEP_MS && !bmw.m.logging && !(bmw.loaded && n57_watch_mask(&bmw.m)))stop_reading();
 }
 if(held && !running && !faults_busy()){if(shown)resume();else held=0;}
 if(view==GRAPHIC && shown)draw(now,elapsed);
 else if(view==BMW && shown && (uint32_t)(now-paint_ms)>=PAINT_MS){show_page(0);paint_ms=now;}
}
/* Position and speed of the car: for the CSV log, and the speed for the 0-100 times. */
static void data(uint32_t id,const uint8_t *bytes,unsigned size)
{
 static int told;char packet[N57_WIRE_MAX];int32_t lat,lon;double speed;
 if(id==230u){
  if(n57_place_position(bytes,size,&lat,&lon))return; /* also right after the start of the CIC */
  snprintf(packet,sizeof packet,"N57/1 POS %ld %ld",(long)lat,(long)lon);
 }else if(id==231u){
  int bad=n57_place_speed(bytes,size,&speed);
  if(!told && size>=6u){ /* the format of the speed was never seen in a car */
   told=1;cfw_log("speed: %u bytes %02X%02X%02X%02X%02X%02X %s",size,bytes[0],bytes[1],bytes[2],bytes[3],bytes[4],bytes[5],bad?"unknown":"ok");
  }
  if(bad)return;
  {unsigned before=timer.serial;n57_timer_feed(&timer,speed,cfw_time_ms());if(timer.serial!=before)times_save();}
  snprintf(packet,sizeof packet,"N57/1 SPEED %.5g",speed);
 }else return;
 if(running && bmw.m.logging)n57_link_send(N57_TO_COLLECTOR,packet);
}
static void language(uint32_t id)
{
 cic_code=id;apply_language();
 if(view==BMW)show_page(1);else show_list();
}
static const CfwApp app={
 .abi=CFW_APP_ABI,.struct_size=sizeof(CfwApp),.flags=CFW_APP_OWN_UI|CFW_APP_BACKGROUND,.contract=CICFW_UI_CONTRACT,
 .data_mask=CICFW_DATA_LOCATION|CICFW_DATA_SPEED,.data=data,
 .start=start,.stop=stop,.open=open_screen,.visible=visible,.key=key,.tick=tick,
 .select=select_row,.hmi=hmi,.language=language,
};
const CfwApp *cfw_app_query(void){return &app;}
