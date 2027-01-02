/* Isolated CFW app: the monitor's own screen, on the app thread. The engine is read by the collector, a CFW job. */
#include <cicfw/app.h>
#include <stdio.h>
#include <string.h>
#include "n57/check.h"
#include "n57/client.h"
#include "n57/faults.h"
#include "n57/i18n.h"
#include "n57/link.h"
#include "n57/place.h"
#include "n57/storage.h"
#include "n57/timer.h"
#include "n57/watch.h"
#include "n57/ui.h"

#define LAUNCH_MS 200u    /* after the start: CFW must know the app before it can show it */
#define KEEP_MS 20000u    /* after leaving, the engine stays connected in case the monitor is opened again */
#define LOG_KEEP_MS 300000u /* a log goes on without a view until the ECU gives nothing for this long */
#define FRAME_MS 33u      /* gliding needles and bars run at this rate */
#define BARS_MS 15u       /* the Bars layout repaints so little that every turn of CFW can draw it */
#define PAGE_MS 300u      /* what to read is repeated: the queue may have been full */
#define EASE_OFF_MS 40u   /* average frame above this: needles jump to each value */
#define EASE_ON_MS 25u

static N57Model model;
static N57Client client;
static unsigned loaded;                  /* settings read: pop-ups, checks and saving can go on */
static N57Ui ui;
static unsigned shown;                   /* the monitor is in front */
static int running,reading;             /* the job exists; it is wanted */
static uint32_t closed_ms,page_ms,frame_ms;
static int held;                         /* reading is paused while the Faults tab asks the car */
static unsigned sent_page;
/* quit = the user left the monitor with BACK. away = something else covers it (reversing
 * camera, another menu), so coming back to the entry shows it again. */
static int launching,quit,away;
static uint32_t launch_ms;
static struct {uint32_t since;unsigned frames,drew,ms,most,kpx;} perf;
#ifndef CFW_HMI_BOOT /* added by the CFW fork */
#define CFW_HMI_BOOT   4u
#define CFW_HMI_OPENED 5u
#endif
static N57Screens screens;              /* pages of the user; all zero = the usual ones */
/* Pop-ups and the history of the filter go on while no screen is shown. */
static N57Watch watch;
static N57Dpf dpf;
static N57Timer timer;
#define DPF_FILE "dpf-history.txt"
#define TIMES_FILE "times.txt"
static N57Check check;
static N57Pull pull;
#define CHECK_FILE "checks.txt"
#define ENGINES_FILE "engines.txt" /* what was learned about each engine */
static void history_load(void)
{
 static int loaded;static char text[N57_DPF_FILE_BYTES];long n;
 model.dpf=&dpf;model.timer=&timer;model.check=&check;model.pull=&pull;
 if(loaded)return;
 loaded=1;
 n=cfw_file_read(CFW_DATA,DPF_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_dpf_read(&dpf,text);}else n57_dpf_clear(&dpf);
 n=cfw_file_read(CFW_DATA,CHECK_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_check_read(&check,text);}
}
static void engines_load(void)
{
 static int read;char text[N57_ENGINE_BYTES];long n;
 if(read)return;
 read=1;n=cfw_file_read(CFW_DATA,ENGINES_FILE,0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_engines_read(&model,text);}
}
static void engines_save(void)
{
 char text[N57_ENGINE_BYTES];int n=n57_engines_write(&model,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,ENGINES_FILE,text,(uint32_t)n))cfw_log("engines not saved");
}
static void dpf_save(void)
{
 static char text[N57_DPF_FILE_BYTES];int n=n57_dpf_write(&dpf,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,DPF_FILE,text,(uint32_t)n))cfw_log("DPF history not saved");
}
static const char *times_file(void){return timer.mph?"times-mph.txt":TIMES_FILE;}
static void times_save(void)
{
 char text[N57_TIMES_BYTES];int n=n57_timer_write(&timer,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,times_file(),text,(uint32_t)n))cfw_log("times not saved");
}
/* The times in km/h and, with miles, in mph: each in its own file. */
static void times_mode(void)
{
 static int was=-1;char text[N57_TIMES_BYTES];long n;
 int mph=!strcmp(n57_display_unit(&model,N57_REGEN_DISTANCE),"mi");
 if(mph==was)return;
 was=mph;n57_timer_mode(&timer,(unsigned)mph);
 n=cfw_file_read(CFW_DATA,times_file(),0,text,sizeof text-1u);
 if(n>0){text[n]=0;n57_timer_read(&timer,text);}
}
static void check_save(void)
{
 static char text[N57_CHECK_FILE_BYTES];int n=n57_check_write(&check,text,sizeof text);
 if(n<0 || cfw_file_write(CFW_DATA,CHECK_FILE,text,(uint32_t)n))cfw_log("engine checks not saved");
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
 for(i=0;i<n;i++)if(N57_CARD(id[i]) && !(seen&N57_BIT(id[i]))){seen|=N57_BIT(id[i]);m->mon[m->mon_count++]=id[i];}
}
#define LANGUAGE_FILE "language.bin"
static unsigned cic_code; /* mmi.language as the CIC last gave it */
static void apply_language(void)
{
 n57_language=n57_language_for(model.lang_choice,cic_code);
 model.spanish=n57_language==N57_LANG_ES;
 faults_language(n57_language==N57_LANG_ES);
}
static void language_load(N57Model *m)
{
 unsigned char choice=0;
 if(cfw_file_read(CFW_DATA,LANGUAGE_FILE,0,&choice,1)!=1 || choice>=N57_LANGS)choice=0;
 m->lang_choice=choice;apply_language();
}
/* A fresh model: nothing is known about the engine. What the CIC told, the screens of the user and the language stay. */
static void reset(void)
{
 unsigned serial=model.screens_serial,spanish=model.spanish,car=model.car_units;char note[sizeof model.screens_note];N57Place place=model.place;
 strcpy(note,model.screens_note);
 n57_init(&model,0);memset(&client,0,sizeof client);loaded=0;
 model.screens=&screens;model.screens_serial=serial;strcpy(model.screens_note,note);
 model.available=0;model.spanish=spanish;model.car_units=car;model.place=place;
}
static void begin(void)
{
 uint32_t next=client.pending.next; /* the collector ignores a command it has already seen */
 N57Model *m=&model;
 static double peaks[N57_SIGNALS];static unsigned char valid[sizeof m->peak_valid];static N57Engine engine[N57_ENGINES];unsigned engines=m->engines;N57GearBook book=m->book;float g_top[N57_TOPS];
 /* A new session after a long parking manoeuvre is still the same drive: the maxima stay. */
 memcpy(peaks,m->peaks,sizeof peaks);memcpy(valid,m->peak_valid,sizeof valid);memcpy(engine,m->engine,sizeof engine);
 memcpy(g_top,m->g_top,sizeof g_top);reset();client.pending.next=next;memcpy(m->g_top,g_top,sizeof g_top);
 memcpy(m->peaks,peaks,sizeof peaks);memcpy(m->peak_valid,valid,sizeof valid);memcpy(m->engine,engine,sizeof engine);m->engines=engines;m->book=book;
 m->popups=N57_POP_ALL;n57_settings_load(m);monitor_load(m);language_load(m);history_load();engines_load();loaded=1;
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

/* The lever decides the colours of every page. Not while something is measured: that needs all the values it can get. */
static int lever_asked(void)
{
 const N57Model *m=&model;
 if(!shown || m->page==N57_FAULTS)return 0;
 if(m->page==N57_ENGINE && (m->view_at==N57_VIEW_TIMES || m->view_at==N57_VIEW_PULL || m->view_at==N57_VIEW_CHECK))return 0;
 return m->page==N57_DRIVE || m->red_style==N57_RED_AUTO;
}
/* Nothing is read while the monitor is not in front, except for a log in progress and the pop-ups. */
static void ask(uint32_t now)
{
 char packet[N57_WIRE_MAX];N57Model *m=&model;
 /* A page of the user is read as fast as the Monitor tab. */
 unsigned page=shown?m->page:(unsigned)N57_SETTINGS;
 N57Mask need=shown?n57_needed(m):0;
 if(page>=N57_PAGES)page=N57_ENGINE;
 if(loaded)need|=n57_watch_mask(m);
 if(page!=sent_page || (uint32_t)(now-page_ms)>=PAGE_MS){
  snprintf(packet,sizeof packet,"N57/1 PAGE %u %llx %u",page,need,m->secondary);
  if(!n57_link_send(N57_TO_COLLECTOR,packet)){page_ms=now;sent_page=page;}
  if(shown && m->page==N57_DRIVE){
   n57_link_send(N57_TO_COLLECTOR,m->layout==N57_GFORCE?"N57/1 DYNAMICS":"N57/1 TYRES");
   n57_link_send(N57_TO_COLLECTOR,m->layout==N57_SPORT?"N57/1 GEARBOX 1":"N57/1 GEARBOX 0");
  }else if(shown && m->page==N57_ENGINE && m->view_at==N57_VIEW_GEARBOX)n57_link_send(N57_TO_COLLECTOR,"N57/1 GEARBOX 2");
  else if(lever_asked())n57_link_send(N57_TO_COLLECTOR,"N57/1 GEARBOX 3");
 }
 if(client.pending.id && (uint32_t)(now-client.pending.sent)>=250u &&
    !n57_link_send(N57_TO_COLLECTOR,client.pending.packet))client.pending.sent=now;
}
static void save(void)
{
 if(n57_settings_save(&model))strcpy(model.status,"No se pudieron guardar ajustes");
}

/* The import and the way back to the usual screens. The file is checked before anything changes. */
static void change_screens(int import)
{
 N57Model *m=&model;static N57Screens fresh;unsigned line=0,i;int rc=0;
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

/* ---- the entry ---- */

/* The one row of the entry: seen after leaving with BACK. */
static void show_list(void)
{
 static const char *const row[]={"Live Monitor"};
 cfw_hmi_rows(row,1);
}
static void open_monitor(void)
{
 N57Model *m=&model;
 m->page=n57_first_page(m);m->selected=m->detail=m->moved=0;
 m->history_count=m->history_head=0;
 if(m->page==N57_SETTINGS)m->selected=n57_first_setting(m);
 else if(m->available)while(!(m->available>>m->selected&1u))m->selected++;
 launching=0;
 cfw_hmi_fullscreen(1);
}
static void select_row(int row){if(!row)open_monitor();}
static void leave_front(void)
{
 if(shown)closed_ms=cfw_time_ms();
 shown=0;
}
static void hmi(uint32_t id)
{
 if(id==CFW_HMI_BOOT){ /* started with the CIC: read in the background, no screen */
  launching=0;away=0;closed_ms=cfw_time_ms();
  if(!reading)read_engine();
 }else if(id==CFW_HMI_OPENED){
  if(!shown){launching=1;launch_ms=cfw_time_ms();away=0;}
 }else if(id==CFW_HMI_LIST){
  show_list();
  /* Once per time it was covered: if it cannot be shown, the row stays. */
  if(away && !shown){away=0;cfw_hmi_fullscreen(1);}
 }
}

/* ---- screen ---- */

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
  if(quit)memset(model.peak_valid,0,sizeof model.peak_valid),memset(&model.book,0,sizeof model.book),memset(model.g_top,0,sizeof model.g_top); /* opened anew: new maxima */
  launching=quit=away=0;
  shown=1;read_engine();
  memset(&perf,0,sizeof perf);perf.since=now;frame_ms=now-FRAME_MS;
 }else {leave_front();away=!quit;}
}
static int key(const CicFwKeyEventV1 *k)
{
 N57Model *m=&model;unsigned bank=m->secondary,power=m->power,units=m->units,layout=n57_chosen_layout(m,0),sport=n57_chosen_layout(m,1),popups=m->popups,red=m->red_style;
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
 else if(command!=N57_CMD_NONE)n57_client_command(m,&client,command);
 if(power!=m->power || units!=m->units || layout!=n57_chosen_layout(m,0) || sport!=n57_chosen_layout(m,1) || popups!=m->popups || red!=m->red_style || memcmp(favorites,m->favorites,sizeof favorites) ||
    memcmp(limits,m->limits,sizeof limits))save();
 return 1;
}
static void draw(uint32_t now,uint32_t elapsed)
{
 static uint32_t was;
 uint32_t span=now-perf.since,frame=model.page==N57_DRIVE && model.layout==2?BARS_MS:FRAME_MS;
 if(frame!=was){lv_disp_t *d=lv_disp_get_default();if(d && d->refr_timer)lv_timer_set_period(d->refr_timer,frame);was=frame;}
 /* CFW rests after a frame as long as it took, sending it to the screen included. */
 if(perf.drew){unsigned ms=elapsed/2u;perf.ms+=ms;if(ms>perf.most)perf.most=ms;perf.drew=0;}
 n57_tick(&model,now);
 if((uint32_t)(now-frame_ms)>=frame){n57_ui_update(&ui,&model,now);frame_ms=now;}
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
 reset();show_list();
 launching=1;launch_ms=cfw_time_ms();quit=away=0;
 history_load();
 return 0;
}
static void stop(void){stop_reading();}
/* The times, the check and the recorder run only while their screen is in front. */
static int timing(void){return shown && model.page==N57_ENGINE && model.view_at==N57_VIEW_TIMES;}
static void measure(uint32_t now)
{
 const N57Model *m=&model;
 double speed=n57_speed(m,now);
 n57_check_coolant(&check,m,now);
 if(shown && m->view_at==N57_VIEW_CHECK && m->page==N57_ENGINE){
  if(n57_check_feed(&check,m,speed,now,cfw_unix_time()))check_save();
 }else n57_check_cancel(&check);
 if(shown && m->view_at==N57_VIEW_PULL && m->page==N57_ENGINE)n57_pull_feed(&pull,m,now);
 else n57_pull_cancel(&pull);
 if(!timing()){if(timer.state!=N57_TIMER_NO_SPEED)n57_timer_pause(&timer);}
 else if(timer.state==N57_TIMER_NO_SPEED){if(speed>=0 && speed<=0.5)n57_timer_feed(&timer,speed,now);} /* it stood still before the page opened */
 else n57_timer_tick(&timer,now);
}
/* Pop-ups only while the monitor is not in front: its own screen covers the line of the car. */
static void look(uint32_t now)
{
 int what;
 if(n57_watch(&watch,&dpf,&model,now,cfw_unix_time()))dpf_save();
 if(shown)return;
 what=n57_watch_take(&watch);
 if(what>=0 && cfw_hmi_notice(n57_watch_text(what,n57_language_bmw(n57_language,cic_code)),10000u,0))
  watch.pending|=1u<<what; /* try again */
}
/* A CSV log does not need a view. It ends some time after the ignition: asking for ever could keep the car awake. */
static int in_use(uint32_t now)
{
 unsigned i;
 if(shown)return 1;
 if(model.logging)for(i=0;i<N57_SIGNALS;i++)if(n57_valid(&model,i,now))return 1;
 return 0;
}
static void tick(uint32_t elapsed)
{
 char packet[N57_WIRE_MAX];int n;uint32_t now=cfw_time_ms();
 if(launching && (uint32_t)(now-launch_ms)>=LAUNCH_MS)open_monitor();
 if(reading && running){
  while((n=n57_link_recv(N57_TO_VIEW,packet))>0)n57_client_packet(&model,&client,packet,(size_t)n);
  ask(now);
  if(loaded){
   times_mode();look(now);measure(now);
   n57_derive(&model,now);
   if(n57_learn(&model,now))engines_save();
   if(!lever_asked())model.gear_seen=now; /* the mode stays as it was */
   if(shown){n57_follow_gear(&model,now);n57_gear_keep(&model);}
  }
  if(in_use(now))closed_ms=now;
  else if((uint32_t)(now-closed_ms)>=(model.logging?LOG_KEEP_MS:KEEP_MS)){
   /* The pop-ups go on reading; a forgotten log still ends. */
   if(!(loaded && n57_watch_mask(&model)))stop_reading();
   else if(model.logging && !client.pending.id)n57_client_command(&model,&client,N57_CMD_LOG);
  }
 }
 if(held && !running && !faults_busy()){if(shown)resume();else held=0;}
 if(shown)draw(now,elapsed);
}
/* Position and speed of the car: for the CSV log, the speed also for the screen; and the units set in the car. */
static void data(uint32_t id,const uint8_t *bytes,unsigned size)
{
 static int told,told_units;char packet[N57_WIRE_MAX];int32_t lat,lon;double speed;
 if(id==239u){
  static unsigned seen=~0u;unsigned car;int bad=n57_place_units(bytes,size,&car);
  if(bad?!told_units:car!=seen){
   char hex[81];unsigned i;
   for(i=0;i<size && i<40u;i++)snprintf(hex+2*i,3,"%02X",bytes[i]);
   hex[2*i]=0;cfw_log("units: %s %s",bad?"unknown":"ok",hex);told_units=1;
  }
  if(bad)return;
  seen=model.car_units=car;
  return;
 }
 if(id==230u){
  if(n57_place_position(bytes,size,&lat,&lon))return; /* also right after the start of the CIC */
  snprintf(packet,sizeof packet,"N57/1 POS %ld %ld",(long)lat,(long)lon);
 }else if(id==231u){
  int bad=n57_place_speed(bytes,size,&speed);
  if(!told && size>=8u){
   told=1;cfw_log("speed: %u bytes %02X%02X%02X%02X%02X%02X%02X%02X %s",size,bytes[0],bytes[1],bytes[2],bytes[3],bytes[4],bytes[5],bytes[6],bytes[7],bad?"unknown":"ok");
  }
  if(bad)return;
  times_mode();
  model.place.speed=speed;model.place.speed_stamp=cfw_time_ms();model.place.speed_known=1;
  if(timing()){
   unsigned before=timer.done;
   n57_timer_feed(&timer,speed,cfw_time_ms());
   if(timer.done!=before)times_save();
  }
  snprintf(packet,sizeof packet,"N57/1 SPEED %.5g",speed);
 }else return;
 if(running && model.logging)n57_link_send(N57_TO_COLLECTOR,packet);
}
static void language(uint32_t id)
{
 cic_code=id;apply_language();show_list();
}
static const CfwApp app={
 .abi=CFW_APP_ABI,.struct_size=sizeof(CfwApp),.flags=CFW_APP_OWN_UI|CFW_APP_BACKGROUND,.contract=CICFW_UI_CONTRACT,
 .data_mask=CICFW_DATA_LOCATION|CICFW_DATA_SPEED|CICFW_DATA_UNITS,.data=data,
 .start=start,.stop=stop,.open=open_screen,.visible=visible,.key=key,.tick=tick,
 .select=select_row,.hmi=hmi,.language=language,
};
const CfwApp *cfw_app_query(void){return &app;}
