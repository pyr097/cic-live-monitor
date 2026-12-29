#include "n57/i18n.h"
#include "n57/timer.h"
#include "n57/ui.h"
#include "n57/check.h"
#include "n57/watch.h"
#include <stdio.h>
#include <string.h>
#include "text.h"
/* The renderer owns one LVGL display on its UI thread. */
static unsigned spanish;
#ifdef N57_PRODUCTION
#define SOURCE_LABEL(model,live) (live)
#else
#define SOURCE_LABEL(model,live) ((model)->demo?"DEMO":(live))
#endif
/* Racing: carbon black, white figures, red highlights. Flat fills only: gradients are
   recomputed for every repainted line on the CIC CPU. */
#define BG 0x071119
#define BG2 0x0c1c2b
#define PANEL 0x0e2233
#define PANEL2 0x0a1824
#define EDGE 0x1d4a66
#define LINE 0x2a5470
#define HOT 0xff2a2a
#define SEG_OFF 0x172f42
#define TEXT 0xeafaff
#define MUTED 0x8fb4c8
#define AMBER 0xc0453a
#define CYAN 0x8a2219
#define GREEN 0x8a2219
#define RED 0xff5a3c
#define SELECT 0x14384f
/* The Sport displays look, shared by every page. */
#define CAPTION 0x5fc8f5
#define ACCENT 0xc0453a
#define NEEDLE 0xfff3ea
#define TICK 0xff9a8a
#define TRACK 0x2a0806
static const char *pages[]={"Conduccion","Motor","DPF","Graficas","Ajustes"};
/* Petrol engines have no particulate filter: the DPF slot shows mixture, ignition and boost control. */
static const char *page_name(const N57Model *m,unsigned i)
{return i==N57_DRIVE?"Live":i==N57_ENGINE?"Monitor":i==N57_FAULTS?(m->spanish?"Averias":"Faults"):i==N57_DPF && !(m->available&N57_FILTER_MASK)?"Gasolina":pages[i];}
static void boost_ticks(lv_event_t *event)
{
 lv_obj_draw_part_dsc_t *d=lv_event_get_draw_part_dsc(event);
 if(d && d->type==LV_METER_DRAW_PART_TICK && d->text){
  double value=(double)d->value/100.0;
  /* LVGL 8.3 meter owns a 16-byte local label buffer. */
  snprintf(d->text,16,"%.1f",value);
 }
}
/* A string of the app in German, French or Italian; catalog and user text never passes here. */
static const char *tr(const char *s){static char out[192];return n57_translate(s,out,sizeof out);}
static lv_obj_t *label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *font,unsigned color)
{
 char text[192];lv_obj_t *o=lv_label_create(p);lv_label_set_text(o,tr(display_text(s,spanish,text,sizeof text)));lv_obj_set_pos(o,x,y);
 lv_obj_set_width(o,w);lv_label_set_long_mode(o,LV_LABEL_LONG_CLIP);
 lv_obj_set_style_text_font(o,font,0);lv_obj_set_style_text_color(o,lv_color_hex(color),0);return o;
}
static lv_obj_t *panel(lv_obj_t *p,int x,int y,int w,int h)
{
 lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(PANEL),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(o,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(o,1,0);
 lv_obj_set_style_radius(o,4,0);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);return o;
}
static lv_obj_t *bar(lv_obj_t *p,int x,int y,int w,int h,unsigned color)
{
 lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(color),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
 lv_obj_set_style_radius(o,h<w?h/2:w/2,0);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE);return o;
}
/* Captions in capitals, after translation (labels stay in sync with display_text). */
/* A caption wider than its box: first without the letter spacing, then by its short name, and
 * with dots as the last resort. One that fits is left alone. */
static int too_wide(lv_obj_t *o,const char *text)
{
 lv_point_t size;
 lv_txt_get_size(&size,text,lv_obj_get_style_text_font(o,0),lv_obj_get_style_text_letter_space(o,0),0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
 return size.x>lv_obj_get_style_width(o,0);
}
static void fit_caption(lv_obj_t *o)
{
 static const char *const shorter[][2]={
  {"Intake pressure (abs.)","Intake (abs.)"},{"Target boost (abs.)","Boost target"},{"Target rail pressure","Rail target"},
  {"DPF pressure drop","DPF drop"},{"Estimated power","Power"},{"Atmospheric pressure","Ambient"},
  {"Regeneration","Regen"},{"Since regeneration","Since regen"},{"Refrigerante","Agua"},
  {"Saugrohrdruck (abs.)","Saugrohr (abs.)"},{"Soll-Ladedruck (abs.)","Soll-Turbo"},{"Leistung (geschaetzt)","Leistung"},
  {"DPF-Differenzdruck","DPF-Druck"},{"Seit Regeneration","Seit Reg."},{"Kuehlmittel","Wasser"},
  {"Pression admission (abs.)","Admission (abs.)"},{"Pression visee (abs.)","Turbo vise"},{"Pression rampe visee","Rampe visee"},
  {"Pression diff. FAP","Diff. FAP"},{"Depuis regeneration","Depuis reg."},{"Puissance estimee","Puissance"},{"Pression atmosph.","Atmo."},
  {"Pressione aspiraz. (ass.)","Aspiraz. (ass.)"},{"Sovralim. richiesta (ass.)","Turbo rich."},{"Pressione rail richiesta","Rail rich."},
  {"Pressione diff. DPF","Diff. DPF"},{"Contre-pression FAP au ralenti","Contre-pression FAP"},{"Contropressione DPF al minimo","Contropressione DPF"},
  {"Da rigenerazione","Da rigen."},{"Potenza stimata","Potenza"},{"Pressione atmosferica","Atmosfera"}};
 unsigned i,k;char text[64];const char *now=lv_label_get_text(o);
 if(!too_wide(o,now))return;
 lv_obj_set_style_text_letter_space(o,0,0);
 if(!too_wide(o,now))return;
 for(i=0;i<sizeof shorter/sizeof *shorter;i++){
  const char *full=shorter[i][0];int upper=1;
  for(k=0;full[k] && (now[k]|32)==(full[k]|32);k++)if(now[k]>='a' && now[k]<='z')upper=0;
  if(full[k] || now[k])continue;
  snprintf(text,sizeof text,"%s",shorter[i][1]);
  if(upper)for(k=0;text[k];k++)if(text[k]>='a' && text[k]<='z')text[k]=(char)(text[k]-32);
  lv_label_set_text(o,text);
  break;
 }
 if(too_wide(o,lv_label_get_text(o))){
  lv_label_set_long_mode(o,LV_LABEL_LONG_DOT);
  lv_obj_set_height(o,lv_obj_get_style_text_font(o,0)->line_height);
 }
}
static lv_obj_t *caps(lv_obj_t *o)
{
 char t[128];const char *s=lv_label_get_text(o);size_t i;
 for(i=0;s[i] && i<sizeof t-1;i++)t[i]=(char)(s[i]>='a' && s[i]<='z'?s[i]-32:s[i]);t[i]=0;
 lv_label_set_text(o,t);lv_obj_set_style_text_letter_space(o,1,0);fit_caption(o);return o;
}
static unsigned accent(unsigned id){(void)id;return ACCENT;}
static void card(N57Ui *u,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,n57_definition[id].name,14,11,w-28,&lv_font_montserrat_14,CAPTION));
 u->values[id]=label(p,"--",14,h<90?29:(h>130?h/2-12:38),w-30,
                      h<90?&lv_font_montserrat_28:&lv_font_montserrat_40,TEXT);
 u->value_fonts[id]=h<90?&lv_font_montserrat_28:&lv_font_montserrat_40;
}

static void meter(N57Ui *u,const N57Model *m,unsigned index,unsigned signal,int x,int y,int size);
/* Level bar under a value: 0..1000 of [min,max]; colour zones for RPM. */
static void level(N57Ui *u,lv_obj_t *p,unsigned id,int x,int y,int w,int h,float min,float max)
{
 lv_obj_t *b;
 if(id==N57_RPM){
  /* Shift lights: green, yellow, red segments; only changed segments repaint. */
  unsigned k,n=sizeof u->seg/sizeof *u->seg;int sw=(w-(int)(n-1)*4)/(int)n;
  for(k=0;k<n;k++){
   lv_obj_t *o=lv_obj_create(p);lv_obj_remove_style_all(o);
   lv_obj_set_pos(o,x+(int)k*(sw+4),y-h/2);lv_obj_set_size(o,sw,h*2);
   lv_obj_set_style_bg_color(o,lv_color_hex(SEG_OFF),0);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
   lv_obj_set_style_radius(o,2,0);u->seg[k]=o;
  }
  u->seg_count=n;u->seg_lit=0;u->bar_min[id]=min;u->bar_max[id]=max;return;
 }
 b=lv_bar_create(p);lv_obj_set_pos(b,x,y);lv_obj_set_size(b,w,h);
 lv_obj_set_style_bg_color(b,lv_color_hex(TRACK),LV_PART_MAIN);lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_MAIN);
 lv_obj_set_style_radius(b,1,LV_PART_MAIN);lv_obj_set_style_radius(b,1,LV_PART_INDICATOR);
 lv_obj_set_style_bg_opa(b,LV_OPA_COVER,LV_PART_INDICATOR);
 lv_obj_set_style_bg_color(b,lv_color_hex(accent(id)),LV_PART_INDICATOR);
 lv_bar_set_range(b,0,1000);lv_bar_set_value(b,0,LV_ANIM_OFF);
 u->bars[id]=b;u->bar_min[id]=min;u->bar_max[id]=max;
}
static float rpm_max(const N57Model *m){return !strncmp(m->identity,"DME / ",6)?7500.0f:5000.0f;}
static void bar_card(N57Ui *u,const N57Model *m,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);int bh=h>120?16:10;
 const lv_font_t *f=h>150?&lv_font_montserrat_48:(h>100?&lv_font_montserrat_40:&lv_font_montserrat_28);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,n57_definition[id].name,16,11,w-30,&lv_font_montserrat_14,CAPTION));
 u->values[id]=label(p,"--",16,(h-bh-18-f->line_height)/2+16,w-30,f,TEXT);u->value_fonts[id]=f;
 level(u,p,id,16,h-bh-14,w-32,bh,id==N57_RPM?0.0f:(id==N57_BOOST?0.0f:(float)n57_definition[id].min),
       id==N57_RPM?rpm_max(m):(id==N57_BOOST?2.5f:id==N57_POWER?(m->units_cv?300.0f:220.0f):
       id==N57_TORQUE?(float)(n57_definition[id].max*0.8):id==N57_OIL || id==N57_COOLANT?130.0f:(float)n57_definition[id].max));
 if(id==N57_OIL || id==N57_COOLANT)u->bar_min[id]=40.0f;
}
/* Dial scales. Boost is drawn in hundredths of a bar: LVGL meters are integer. */
typedef struct {int min,max,edge[2];unsigned zone[3];float scale;} Dial;
static void dial_scale(const N57Model *m,unsigned id,Dial *d)
{
 static const Dial boost={0,300,{180,255},{CYAN,AMBER,RED},100.0f};
 static const Dial temperature={40,140,{70,120},{CYAN,GREEN,RED},1.0f};
 if(id==N57_RPM){
  d->min=0;d->max=!strncmp(m->identity,"DME / ",6)?10000:6000;
  d->edge[0]=d->max*60/100;d->edge[1]=d->max*85/100;
  d->zone[0]=GREEN;d->zone[1]=AMBER;d->zone[2]=RED;d->scale=1.0f;
 }else *d=id==N57_BOOST?boost:temperature;
}
static void drive_bars(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 int gap=10,left=24,span=u->width-48;unsigned i,rows=(count+1)/2;
 int cw=(span-gap)/2,ch=(bottom-top-((int)rows-1)*gap)/(int)rows;
 for(i=0;i<count;i++) /* an odd last bar takes the whole row */
  bar_card(u,m,ids[i],left+(int)(i%2)*(cw+gap),top+(int)(i/2)*(ch+gap),i%2==0 && i+1==count?span:cw,ch);
}
static void drive_gauges(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 static const unsigned dials[]={N57_RPM,N57_BOOST,N57_COOLANT,N57_OIL};
 unsigned dial[2],cards[N57_DRIVE_SLOTS],nd=0,nc=0,i,j;int w=u->width,size,under;
 for(i=0;i<4 && nd<2;i++)for(j=0;j<count;j++)if(ids[j]==dials[i]){dial[nd++]=dials[i];break;}
 if(!nd){drive_bars(u,m,ids,count,top,bottom);return;}
 for(j=0;j<count;j++)if(ids[j]!=dial[0] && (nd<2 || ids[j]!=dial[1]))cards[nc++]=ids[j];
 under=nd==2 && nc>2; /* cards below the dials, once the column on the right is full */
 size=bottom-top-(under?86:14);if(size>w*34/100)size=w*34/100;
 if(!nc){
  for(i=0;i<nd;i++)meter(u,m,i,dial[i],w*(int)(2*i+1)/(int)(2*nd)-size/2,top,size);
  return;
 }
 for(i=0;i<nd;i++)meter(u,m,i,dial[i],w*(i?38:4)/100,top,size);
 if(nd==2){
  int half=(bottom-top)/2;
  if(nc==1)card(u,cards[0],w*73/100,top,w*24/100,bottom-top-14);
  else for(i=0;i<2;i++)card(u,cards[i],w*73/100,top+(int)i*half,w*24/100,(bottom-top-14)/2);
  if(nc==3)card(u,cards[2],w*4/100,bottom-72,w*64/100,68);
  else if(nc>3)for(i=2;i<4;i++)card(u,cards[i],w*(i==2?4:38)/100,bottom-72,w*30/100,68);
 }else{ /* one dial: the cards share the rest of the screen */
  unsigned cols=nc>2?2u:1u,rows=(nc+cols-1)/cols;int x=w*40/100,cw=w*57/100/(int)cols,ch=(bottom-top-4)/(int)rows;
  for(i=0;i<nc;i++)card(u,cards[i],x+(int)(i%cols)*cw,top+(int)(i/cols)*ch,
                        cols==2 && i%2==0 && i+1==nc?2*cw-10:cw-10,ch-10);
 }
}
LV_FONT_DECLARE(n57_font_16)
LV_FONT_DECLARE(n57_font_24)
#include "sport.h"
static lv_obj_t *raw_label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *font,unsigned color);
/* The shortest and longest glide: a lone change still moves quickly, a slow car never lags far. */
#define NEEDLE_MIN_MS 100u
#define NEEDLE_MAX_MS 450u
#include "slant.h"
static void drive_layout(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom)
{
 int gap=10,left=24,span=u->width-48,hh=bottom-top;unsigned i;
 switch(m->layout){
 case 1:{ /* Digital: large RPM with shift bar, a second bar, up to four small cards */
  int big=count>2?hh*58/100:hh-gap,first=count>1?span*62/100:span,n=(int)count-2;
  bar_card(u,m,ids[0],left,top,first,big);
  if(count>1)bar_card(u,m,ids[1],left+first+gap,top,span*38/100-gap,big);
  for(i=2;i<count;i++){
   int k=(int)i-2;
   card(u,ids[i],left+span*k/n,top+big+gap,span/n-(k+1<n?gap:0),hh-big-gap);
  }
  break;}
 case 2:drive_slant(u,m,ids,count);break;
 case 3:{ /* Minimal: up to three large numbers */
  int n=count<3?(int)count:3,cw=(span-(n-1)*gap)/n;
  for(i=0;i<(unsigned)n;i++)bar_card(u,m,ids[i],left+(int)i*(cw+gap),top,cw,hh-gap);
  break;}
 default:
  if((m->available&(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))==(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))
   drive_sport(u,m,ids,count);
  else drive_gauges(u,m,ids,count,top,bottom); /* no power or torque: the dials of before */
 }
}
static void meter(N57Ui *u,const N57Model *m,unsigned index,unsigned signal,int x,int y,int size)
{
 Dial d;
 lv_meter_scale_t *scale;lv_obj_t *o=lv_meter_create(u->screen);u->gauge[index]=o;
 dial_scale(m,signal,&d);u->gauge_id[index]=signal;
 u->dial_min[index]=d.min;u->dial_max[index]=d.max;u->dial_scale[index]=d.scale;
 lv_obj_set_pos(o,x,y);lv_obj_set_size(o,size,size);
 lv_obj_set_style_bg_opa(o,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(o,0,0);
 lv_obj_set_style_pad_all(o,10,0);lv_obj_set_style_text_color(o,lv_color_hex(MUTED),0);
 lv_obj_set_style_text_font(o,&lv_font_montserrat_14,0);
 lv_obj_set_style_bg_color(o,lv_color_hex(RED),LV_PART_INDICATOR);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,LV_PART_INDICATOR);
 lv_obj_set_style_size(o,16,LV_PART_INDICATOR);lv_obj_set_style_radius(o,LV_RADIUS_CIRCLE,LV_PART_INDICATOR);
 scale=lv_meter_add_scale(o);lv_meter_set_scale_ticks(o,scale,41,2,8,lv_color_hex(LINE));
 lv_meter_set_scale_major_ticks(o,scale,5,3,14,lv_color_hex(TICK),12);
 lv_meter_set_scale_range(o,scale,d.min,d.max,250,145);
 if(signal==N57_BOOST)lv_obj_add_event_cb(o,boost_ticks,LV_EVENT_DRAW_PART_BEGIN,NULL);
 {
  /* Static colour zones: drawn once, the needle repaints only its own area. */
  int edge[4];unsigned z;
  edge[0]=d.min;edge[1]=d.edge[0];edge[2]=d.edge[1];edge[3]=d.max;
  for(z=0;z<3;z++){
   lv_meter_indicator_t *arc=lv_meter_add_arc(o,scale,8,lv_color_hex(d.zone[z]),0);
   lv_meter_set_indicator_start_value(o,arc,edge[z]);lv_meter_set_indicator_end_value(o,arc,edge[z+1]);
  }
 }
 u->needle[index]=lv_meter_add_needle_line(o,scale,5,lv_color_hex(NEEDLE),-14);
 u->values[signal]=label(u->screen,"--",x+10,y+size*3/5,size-20,&lv_font_montserrat_48,TEXT);
 u->value_fonts[signal]=&lv_font_montserrat_48;
 lv_obj_set_style_text_align(u->values[signal],LV_TEXT_ALIGN_CENTER,0);
 {lv_obj_t *l=label(u->screen,signal==N57_BOOST?"TURBO / BAR":n57_definition[signal].name,x+10,y+size*3/5+49,size-20,&lv_font_montserrat_14,CAPTION);
 if(signal!=N57_RPM && signal!=N57_BOOST)caps(l);
 lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);}
}
static void set_text(lv_obj_t *o,const char *s){char text[192];s=tr(display_text(s,spanish,text,sizeof text));if(strcmp(lv_label_get_text(o),s))lv_label_set_text(o,s);}
static void set_color(lv_obj_t *o,unsigned rgb)
{lv_color_t c=lv_color_hex(rgb);if(lv_obj_get_style_text_color(o,0).full!=c.full)lv_obj_set_style_text_color(o,c,0);}
/* A valid value as text; plain: without the unit. */
static void value_text(const N57Model *m,unsigned i,int plain,char b[128])
{
 double value=n57_display_value(m,i);
 int two=i==N57_BOOST || (i>=N57_CORR1 && i<=N57_CORR6) || i==N57_LAMBDA1 || i==N57_LAMBDA2 || i==N57_FUEL_LOW;
 if(i==N57_REGEN)snprintf(b,128,"%s",value>=0.5?(spanish?"Activa":"Active"):(spanish?"Inactiva":"Inactive"));
 else if(plain)snprintf(b,128,two?"%.2f":i==N57_IGNITION?"%.1f":"%.0f",value);
 else snprintf(b,128,two?"%.2f %s":i==N57_IGNITION?"%.1f %s":"%.0f %s",value,!spanish && i==N57_POWER && m->units_cv?"hp":
               !spanish && !strcmp(n57_display_unit(m,i),"mg/ciclo")?"mg/cycle":n57_display_unit(m,i));
}
/* The largest font up to the given one that fits. Unchanged: no repaint, no refit. */
static void put_value(lv_obj_t *o,const lv_font_t *font,const char *b)
{
 static const lv_font_t *const smaller[]={&lv_font_montserrat_40,&lv_font_montserrat_28,&lv_font_montserrat_20,&lv_font_montserrat_14};
 lv_point_t size;unsigned f;
 b=tr(b);
 if(!strcmp(lv_label_get_text(o),b))return;
 lv_label_set_text(o,b);
 for(f=0;;f++){
  lv_txt_get_size(&size,b,font,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(size.x<=lv_obj_get_width(o) || f==4)break;
  if(smaller[f]->line_height<font->line_height)font=smaller[f];
 }
 if(lv_obj_get_style_text_font(o,0)!=font)lv_obj_set_style_text_font(o,font,0);
}
#define PAGE_TOP 8              /* above it nothing, below it the tabs */
#define PAGE_BOTTOM(height) ((height)-50)
#include "screens_ui.h"
#include "faults_ui.h"
/* The header of the gauges page on the other built-in pages: title, status tab with the ECU, side rails. */
static void frame(N57Ui *u,const N57Model *m,const char *title)
{
 int w=u->width,notch=w>=1100?420:340;lv_obj_t *o;
 if(title)label(u->screen,title,24,10,260,&lv_font_montserrat_20,CAPTION);
 o=raw_label(u->screen,m->edit && m->page==N57_ENGINE?"":m->identity,w-notch+36,13,notch-52,&lv_font_montserrat_14,TEXT);
 lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);
}
#include "monitor_ui.h"
#include "extra_ui.h"
#include "check_ui.h"
static void build_page(N57Ui *u,const N57Model *m)
{
 int w=u->width,h=u->height,top=PAGE_TOP,bottom=PAGE_BOTTOM(h);unsigned i,tabs=0,tab=0,order[N57_TABS],count=n57_page_order(m,order);
 lv_obj_clean(u->screen);memset(u->values,0,sizeof u->values);memset(u->gauge,0,sizeof u->gauge);
 memset(u->needle,0,sizeof u->needle);
 memset(u->value_fonts,0,sizeof u->value_fonts);memset(u->bars,0,sizeof u->bars);
 memset(u->seg,0,sizeof u->seg);u->seg_count=u->seg_lit=0;
 u->timer_time=u->timer_speed=u->timer_note=u->timer_every=NULL;
 u->sport=u->slants=0;u->peak[0]=u->peak[1]=NULL;u->user=NULL;memset(u->widget,0,sizeof u->widget);
 memset(u->series,0,sizeof u->series);u->chart=NULL;u->fps=NULL;u->detail=NULL;u->page=m->page;u->detail_id=m->detail;
 /* No header: the whole screen above the tabs is data. The identity is in Settings. */
 for(i=0;i<count;i++)tabs+=n57_visible(m,order[i]);
 for(i=0;i<count;i++)if(n57_visible(m,order[i])){
  unsigned page=order[i];
  int x=(int)tab++*w/(int)tabs;lv_obj_t *p=panel(u->screen,x+3,h-43,w/(int)tabs-6,39);
  lv_obj_set_style_bg_color(p,lv_color_hex(m->page==page?SELECT:BG),0);
  if(m->page!=page)lv_obj_set_style_border_width(p,0,0);
  {lv_obj_t *t=caps(page>=N57_PAGES?
    raw_label(p,m->screens->page[page-N57_PAGES].title,2,9,w/(int)tabs-10,w/(int)tabs>=150?&n57_font_16:&lv_font_montserrat_14,m->page==page?TEXT:MUTED):
    label(p,page_name(m,page),2,9,w/(int)tabs-10,w/(int)tabs>=150?&n57_font_16:&lv_font_montserrat_14,m->page==page?TEXT:MUTED));
   lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_CENTER,0);}
  if(m->page==page){bar(p,0,36,w/(int)tabs-6,3,HOT);lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);}
 }

 /* The user's own pages keep their whole grid; the Sport dials and Faults draw their own header. */
 if(m->page<N57_PAGES && m->page!=N57_FAULTS && !(m->page==N57_DRIVE && (m->layout==2 || ((m->layout==0 || m->layout>=N57_LAYOUTS) &&
    (m->available&(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))==(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))))){
  frame(u,m,m->page==N57_DRIVE?NULL:m->view_at==1?(m->spanish?"Revisar motor":"Engine check"):
     m->view_at==2?(m->spanish?"Aceleracion":"Pull recorder"):page_name(m,m->page));top=48;
 }
 if(m->page>=N57_PAGES)user_build(u,m);
 else if(m->page==N57_FAULTS)faults_page(u);
 else if(m->page==N57_DRIVE){
  unsigned ids[N57_DRIVE_SLOTS],count=n57_drive_signals(m,ids);
  if(m->layout==N57_TIMER_LAYOUT)timer_page(u,m,top,bottom);
  else if(count)drive_layout(u,m,ids,count,top,bottom);
 }else if(m->page==N57_ENGINE && m->view_at==1){
  check_page(u,m,top,bottom);
 }else if(m->page==N57_CHARTS && m->view_at==2){
  pull_page(u,m,top,bottom);
 }else if(m->page==N57_ENGINE && !m->detail){
  if(m->edit)monitor_editor(u,m,top,bottom);else monitor_cards(u,m,top,bottom);
 }else if(m->page==N57_DPF && m->dpf_history){
  history_page(u,m,top,bottom);
 }else if(m->page<=N57_DPF){
  static const unsigned engine[]={N57_MAP,N57_BOOST_TARGET,N57_RAIL,N57_RAIL_TARGET,N57_IAT,N57_MAF,N57_INJECTION,N57_PEDAL,N57_CORR1,N57_CORR2,N57_CORR3,N57_CORR4,N57_CORR5,N57_CORR6};
  static const unsigned dpf[]={N57_REGEN,N57_SOOT,N57_ASH,N57_DPF_DIFF,N57_EGT,N57_EGT_DPF,N57_REGEN_DISTANCE,
   N57_IGNITION,N57_LAMBDA1,N57_LAMBDA2,N57_THROTTLE,N57_WASTEGATE,N57_FUEL_LOW};
  const unsigned *list=m->page==N57_ENGINE?engine:dpf;
  unsigned ids[14],count=0,n=m->page==N57_ENGINE?14u:13u;
  for(i=0;i<n && count<14u;i++)if(m->available>>list[i]&1u)ids[count++]=list[i];
  if(!count)return;
  {
   unsigned cols=count<=6?3u:(w>=1100?5u:4u),rows=(count+cols-1)/cols;
   int ch=(bottom-top)/(int)rows;
   for(i=0;i<count;i++){
    unsigned left=count-(i/cols)*cols;
    int cw=(w-48)/(int)(left<cols?left:cols);
    card(u,ids[i],24+(int)(i%cols)*cw,top+(int)(i/cols)*ch,cw-8,ch-8);
    if(m->page==N57_DPF && (m->available&N57_FILTER_MASK) && m->dpf_at==i+1){
     lv_obj_t *p=lv_obj_get_child(u->screen,-1);
     lv_obj_set_style_bg_color(p,lv_color_hex(SELECT),0);lv_obj_set_style_border_color(p,lv_color_hex(0x7fd4ff),0);
    }
   }
   if(m->page==N57_DPF && (m->available&N57_FILTER_MASK))
    monitor_chip(u,m->spanish?"Historial":"History",150,m->dpf_at==0);
  }
 }else if(m->page==N57_CHARTS){
  static const unsigned colors[]={RED,CAPTION,TEXT};
  if(n57_has_pull(m) && !m->detail){
   wide_chip(u,m->spanish?"Aceleracion":"Pull recorder",150,190,m->chart_at==0);
   wide_chip(u,m->spanish?"Elegir lineas":"Change lines",350,170,m->chart_at==1);
  }
  u->chart=lv_chart_create(u->screen);lv_obj_set_pos(u->chart,26,top+45);lv_obj_set_size(u->chart,w-52,bottom-top-55);
  lv_obj_set_style_bg_color(u->chart,lv_color_hex(PANEL),0);lv_obj_set_style_border_width(u->chart,0,0);
  /* Explicit styles: this app does not load LVGL's default theme. */
  lv_obj_set_style_bg_opa(u->chart,LV_OPA_COVER,LV_PART_MAIN);
  lv_obj_set_style_line_width(u->chart,1,LV_PART_MAIN);
  lv_obj_set_style_line_opa(u->chart,LV_OPA_COVER,LV_PART_MAIN);
  lv_obj_set_style_line_width(u->chart,2,LV_PART_ITEMS);
  lv_obj_set_style_line_opa(u->chart,LV_OPA_COVER,LV_PART_ITEMS);
  lv_obj_set_style_line_color(u->chart,lv_color_hex(LINE),LV_PART_MAIN);
  lv_obj_set_style_size(u->chart,0,LV_PART_INDICATOR);
  lv_chart_set_point_count(u->chart,N57_HISTORY);lv_chart_set_range(u->chart,LV_CHART_AXIS_PRIMARY_Y,0,1000);
  lv_chart_set_div_line_count(u->chart,5,6);
  for(i=0;i<3;i++){
   if((i && m->favorites[i]==m->favorites[0]) || (i==2 && m->favorites[i]==m->favorites[1]))continue;
   label(u->screen,n57_definition[m->favorites[i]].name,26+(int)i*(w-52)/3,top,(w-52)/3,&lv_font_montserrat_14,colors[i]);
   u->series[i]=lv_chart_add_series(u->chart,lv_color_hex(colors[i]),LV_CHART_AXIS_PRIMARY_Y);
  }
  label(u->screen,"Escala normalizada 0-100%  /  ventana de 5 minutos",26,top+23,w-52,&lv_font_montserrat_14,MUTED);
 }else {
  const char *items[N57_SETTINGS_ITEMS];static const char *layouts[]={"Presentacion: relojes","Presentacion: digital","Presentacion: barras","Presentacion: minima","Presentacion: 0-100"};char limits[3][96],import[128],ecu[160];items[0]=m->units_cv?"Potencia: hp":"Potencia: kW";
  snprintf(import,sizeof import,"%s%s%s","Importar pantallas del USB",m->screens_note[0]?": ":"",m->screens_note);
  items[9]=import;items[10]="Volver a las pantallas de serie";
  char language[48];
  {static const char *names[]={"Auto","English","Espanol","Deutsch","Francais","Italiano"};
   snprintf(language,sizeof language,"%s: %s",spanish?"Idioma":"Language",names[m->lang_choice%N57_LANGS]);items[11]=language;}
  items[8]=layouts[m->layout%N57_LAYOUTS];
  snprintf(ecu,sizeof ecu,"%s: %.95s",m->secondary?(spanish?"Centralita secundaria (13)":"Secondary ECU (13)"):
   (spanish?"Centralita principal (12)":"Primary ECU (12)"),m->identity);
  items[7]=ecu;
  items[1]=m->logging?"Registro CSV: activado":"Registro CSV: desactivado";
  items[2]="Exportar registros a USB";items[3]="Reiniciar maximos de sesion";
  for(i=0;i<3;i++){
   static const char *names[]={"Aviso personal refrigerante","Aviso personal aceite","Aviso personal turbo"};
   if(m->limits[i]>0)snprintf(limits[i],sizeof limits[i],"%s: %.1f %s",names[i],m->limits[i],i==2?"bar":"C");
   else snprintf(limits[i],sizeof limits[i],"%s: desactivado",names[i]);
   items[4+i]=limits[i];
  }
  items[12]=m->popups&N57_POP_DPF?"Aviso y historial DPF: activado":"Aviso y historial DPF: desactivado";
  items[13]=m->popups&N57_POP_WARN?"Avisos emergentes: activados":"Avisos emergentes: desactivados";
  items[14]=m->popups&N57_POP_WARM?"Aviso aceite caliente: activado":"Aviso aceite caliente: desactivado";
  {
  /* Twelve rows fit between header and tabs: the list scrolls with the selection. */
  unsigned shown=0,at=0,first,n=0;int row=(bottom-top)/(int)N57_SETTINGS_ROWS;
  for(i=0;i<N57_SETTINGS_ITEMS;i++)if(n57_setting_visible(m,i)){if(i==m->selected)at=shown;shown++;}
  first=shown>N57_SETTINGS_ROWS && at>=N57_SETTINGS_ROWS?at-N57_SETTINGS_ROWS+1u:0u;
  if(shown>N57_SETTINGS_ROWS){ /* where in the list the window is */
   int high=(int)N57_SETTINGS_ROWS*row-3,thumb=high*(int)N57_SETTINGS_ROWS/(int)shown;
   bar(bar(u->screen,w-16,top,5,high,EDGE),0,(high-thumb)*(int)first/(int)(shown-N57_SETTINGS_ROWS),5,thumb,0x7fd4ff);
  }
  for(i=0;i<N57_SETTINGS_ITEMS;i++)if(n57_setting_visible(m,i)){
   lv_obj_t *p;
   if(n++<first || n>first+N57_SETTINGS_ROWS)continue;
   p=panel(u->screen,24,top+(int)(n-1u-first)*row,w-48,row-3);
   lv_obj_set_style_bg_color(p,lv_color_hex(m->selected==i?SELECT:PANEL),0);
   label(p,items[i],18,(row-3-22)/2,w-84,&lv_font_montserrat_20,TEXT);
   if(m->selected==i){lv_obj_t *mark=bar(p,0,0,5,row-5,HOT);lv_obj_set_style_radius(mark,0,0);}
  }
  }
 }
 if(m->detail){
  lv_obj_t *p=panel(u->screen,24,top,w-48,bottom-top-8);u->detail=p;
  char meta[128];
  label(p,n57_definition[m->selected].name,20,20,w-88,&lv_font_montserrat_28,CAPTION);
  u->values[m->selected]=label(p,"--",20,78,w-88,&lv_font_montserrat_48,TEXT);
  u->value_fonts[m->selected]=&lv_font_montserrat_48;
  if(m->peak_valid[m->selected])snprintf(meta,sizeof meta,"Maximo de sesion: %.2f %s",m->peaks[m->selected]*
   (m->selected==N57_POWER && m->units_cv?N57_HP_PER_KW:1.0),n57_display_unit(m,m->selected));
  else strcpy(meta,"Sin maximo registrado");
  label(p,meta,20,144,w-88,&lv_font_montserrat_20,MUTED);
  snprintf(meta,sizeof meta,"Origen: %s  /  favorito %u de 3",SOURCE_LABEL(m,m->sample[m->selected].source==N57_CIC?"CIC":"Diagnosis"),m->favorite_slot+1);
  label(p,meta,20,182,w-88,&lv_font_montserrat_14,MUTED);
  label(p,"Arriba/abajo: indicador   Der: asignar favorito   Izq: cambiar hueco",20,bottom-top-67,w-88,&lv_font_montserrat_14,MUTED);
 }
}
/* build_page may return early; the status pill always exists, n57_ui_update relies on it. */
static void build(N57Ui *u,const N57Model *m)
{
 build_page(u,m);
 /* Status pill above the tabs: only for alerts and missing data. */
 u->status=label(u->screen,m->status,u->width/2-320,u->height-84,640,&lv_font_montserrat_14,TEXT);
 lv_obj_set_style_text_align(u->status,LV_TEXT_ALIGN_CENTER,0);
 lv_obj_set_style_bg_color(u->status,lv_color_hex(PANEL2),0);lv_obj_set_style_bg_opa(u->status,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(u->status,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(u->status,1,0);
 lv_obj_set_style_pad_ver(u->status,5,0);lv_obj_set_style_radius(u->status,4,0);
 lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);
}
/* FNV-1a over everything build() draws that is not refreshed in place. */
static unsigned long mix(unsigned long h,const void *p,size_t n)
{const unsigned char *b=p;while(n--){h^=*b++;h*=16777619UL;h&=0xffffffffUL;}return h;}
static unsigned long build_key(const N57Model *m)
{
 unsigned long h=2166136261UL;
 h=mix(h,&m->secondary,sizeof m->secondary);
 h=mix(h,&m->screens_serial,sizeof m->screens_serial);h=mix(h,m->screens_note,strlen(m->screens_note));
 h=mix(h,&m->available,sizeof m->available);
 h=mix(h,&m->spanish,sizeof m->spanish);
 h=mix(h,&m->page,sizeof m->page);h=mix(h,&m->detail,sizeof m->detail);
 h=mix(h,&m->popups,sizeof m->popups);h=mix(h,&m->dpf_at,sizeof m->dpf_at);h=mix(h,&m->dpf_history,sizeof m->dpf_history);
 h=mix(h,&m->times_armed,sizeof m->times_armed);
 h=mix(h,&m->view_at,sizeof m->view_at);h=mix(h,&m->view_button,sizeof m->view_button);h=mix(h,&m->chart_at,sizeof m->chart_at);
 if(m->view_at==1 && m->check){
  int coolant=(int)m->check->coolant;
  h=mix(h,&m->check->serial,sizeof m->check->serial);h=mix(h,&coolant,sizeof coolant);
 }
 if(m->view_at==2 && m->pull)h=mix(h,&m->pull->serial,sizeof m->pull->serial);
 if(m->dpf_history && m->dpf)h=mix(h,&m->dpf->serial,sizeof m->dpf->serial);
 if(m->page==N57_DRIVE && m->layout==N57_TIMER_LAYOUT && m->timer)h=mix(h,&m->timer->serial,sizeof m->timer->serial);
 h=mix(h,&m->selected,sizeof m->selected);h=mix(h,&m->demo,sizeof m->demo);
 h=mix(h,m->favorites,sizeof m->favorites);h=mix(h,&m->favorite_slot,sizeof m->favorite_slot);
 h=mix(h,&m->units_cv,sizeof m->units_cv);h=mix(h,&m->layout,sizeof m->layout);h=mix(h,&m->logging,sizeof m->logging);
 h=mix(h,m->limits,sizeof m->limits);h=mix(h,m->identity,strlen(m->identity));
 if(m->detail && m->selected<N57_SIGNALS){
  h=mix(h,&m->peak_valid[m->selected],sizeof(unsigned));h=mix(h,&m->peaks[m->selected],sizeof(double));
  h=mix(h,&m->sample[m->selected].source,sizeof(unsigned));
 }
 return h;
}
int n57_ui_init(N57Ui *u,int w,int h)
{
 memset(u,0,sizeof *u);if(w<640 || h<400 || w>2048 || h>1024)return -1;
 u->width=w;u->height=h;u->ease=1;u->page=999;u->detail_id=999;
 u->screen=lv_obj_create(NULL);lv_obj_set_style_bg_color(u->screen,lv_color_hex(BG),0);

 lv_obj_set_style_bg_opa(u->screen,LV_OPA_COVER,0);lv_obj_clear_flag(u->screen,LV_OBJ_FLAG_SCROLLABLE);
 lv_scr_load(u->screen);return 0;
}
static int slant_bar(const N57Ui *u,unsigned id)
{
 unsigned i;
 for(i=0;i<u->slants;i++)if(u->slant[i].id==id)return 1;
 return 0;
}
/* A number of the Bars layout without its unit, which stands beside it. */
static int slant_plain(const N57Ui *u,unsigned id){return u->slants && (id==N57_RPM || slant_bar(u,id));}
void n57_ui_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned i;char b[128];
 spanish=m->spanish;
 /* Settings and detail contain selection/identity text: rebuild on update. */
 {
  /* Rebuilding repaints the whole 1280x480 overlay: only when its content changed. */
  unsigned long key=build_key(m)^(n57_language*97003UL)^(m->lang_choice*7919UL)^(m->edit_serial*40503UL)^(m->page==N57_FAULTS?faults_serial()*2654435761UL:0);
  if(u->page!=m->page || u->detail_id!=m->detail || u->key!=key){
   build(u,m);u->key=key;u->chart_key=0;u->needle_value[0]=u->needle_value[1]=-1;
   /* Resolve newly built geometry before fitting text or updating chart points. */
   lv_obj_update_layout(u->screen);
  }
 }
 {
  unsigned alert=n57_alert(m,now);
  set_text(u->status,alert?(alert&1u?"AVISO PERSONAL / refrigerante":(alert&2u?"AVISO PERSONAL / aceite":"AVISO PERSONAL / turbo")):m->status);
  set_color(u->status,alert?TEXT:MUTED);
  {lv_color_t bg=lv_color_hex(alert?HOT:PANEL2);
   if(lv_obj_get_style_bg_color(u->status,0).full!=bg.full)lv_obj_set_style_bg_color(u->status,bg,0);}
  /* Clearing or setting the flag repaints even when it does not change. */
  {int hide=!(alert || (!m->available && m->page!=N57_FAULTS));
   if(hide!=(int)lv_obj_has_flag(u->status,LV_OBJ_FLAG_HIDDEN)){
    if(hide)lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);else lv_obj_clear_flag(u->status,LV_OBJ_FLAG_HIDDEN);
   }}
 }
 if(u->sport || u->slants)sport_update(u,m);
 if(u->timer_time)timer_update(u,m,now);
 for(i=0;i<N57_SIGNALS;i++)if(u->values[i]){
  if(n57_valid(m,i,now)){
   value_text(m,i,(m->page==N57_ENGINE && !m->detail) || slant_plain(u,i) || (u->gauge[0] && (u->sport?i==N57_POWER || i==N57_TORQUE || i==N57_RPM: i==N57_RPM || i==N57_BOOST)),b);
   /* The Sport dials start at zero: braking torque reads 0, as their needles do. */
   if((u->sport || u->slants) && (i==N57_POWER || i==N57_TORQUE) && n57_display_value(m,i)<0.5)strcpy(b,"0");
   else if(b[0]=='-' && slant_bar(u,i))strcpy(b,i==N57_BOOST?"0.00":"0"); /* a bar ends at zero */
   set_color(u->values[i],i==N57_OIL && oil_cold(m,now)?COLD:TEXT);
  }else {strcpy(b,"--");set_color(u->values[i],MUTED);}
  put_value(u->values[i],u->value_fonts[i],b);
 }
 if(u->slants)slant_update(u,m,now);
 user_trace(u,m,now);
 if(u->user)user_update(u,m,now);
 for(i=0;i<N57_SIGNALS;i++)if(u->bars[i]){
  float v=n57_valid(m,i,now)?(float)n57_display_value(m,i):u->bar_min[i];
  float f=(v-u->bar_min[i])/(u->bar_max[i]-u->bar_min[i]);
  int pos=f<0?0:(f>1?1000:(int)(f*1000.0f));
  if(lv_bar_get_value(u->bars[i])!=pos)lv_bar_set_value(u->bars[i],pos,LV_ANIM_OFF);
 }
 if(u->seg_count){
  float v=n57_valid(m,N57_RPM,now)?(float)m->sample[N57_RPM].value:0.0f;
  float f=(v-u->bar_min[N57_RPM])/(u->bar_max[N57_RPM]-u->bar_min[N57_RPM]);
  unsigned lit=f<=0?0u:(f>=1?u->seg_count:(unsigned)(f*(float)u->seg_count+0.5f)),k;
  if(lit!=u->seg_lit){
   for(k=0;k<u->seg_count;k++)if((k<lit)!=(k<u->seg_lit)){
    unsigned c=k<lit?(k*100u<u->seg_count*60u?ACCENT:(k*100u<u->seg_count*85u?RED:NEEDLE)):SEG_OFF;
    lv_obj_set_style_bg_color(u->seg[k],lv_color_hex(c),0);
   }
   u->seg_lit=lit;
  }
 }
 if(u->gauge[0]){
  unsigned g;
  for(g=0;g<2 && u->gauge[g];g++){
   unsigned id=u->gauge_id[g];int valid=n57_valid(m,id,now),value,cached;
   float target=valid?(float)m->sample[id].value*u->dial_scale[g]:0.0f;
   if(target<(float)u->dial_min[g])target=(float)u->dial_min[g];
   if(target>(float)u->dial_max[g])target=(float)u->dial_max[g];
   /* Move at a steady speed from where the needle is to the latest sample, taking about as long
    * as the samples are apart: it is still travelling when the next one arrives. */
   if(u->needle_value[g]<0 || !valid || !u->ease){
    u->needle_shown[g]=u->needle_from[g]=u->needle_to[g]=target;u->needle_at[g]=now;u->needle_for[g]=1;
   }else{
    uint32_t gone;
    if(target!=u->needle_to[g]){
     uint32_t apart=now-u->needle_at[g];
     u->needle_for[g]=apart<NEEDLE_MIN_MS?NEEDLE_MIN_MS:(apart>NEEDLE_MAX_MS?NEEDLE_MAX_MS:apart);
     u->needle_from[g]=u->needle_shown[g];u->needle_to[g]=target;u->needle_at[g]=now;
    }
    gone=now-u->needle_at[g];
    u->needle_shown[g]=gone>=u->needle_for[g]?target:
      u->needle_from[g]+(target-u->needle_from[g])*(float)gone/(float)u->needle_for[g];
   }
   value=(int)(u->needle_shown[g]+0.5f);cached=valid?value:-2;
   if(u->needle_value[g]==cached)continue;
   if((u->needle_value[g]==-2)!=(cached==-2) || u->needle_value[g]==-1){
    /* visibility change: the indicator opacity is not part of the needle's own invalidation */
    u->needle[g]->opa=valid?LV_OPA_COVER:LV_OPA_TRANSP;lv_obj_invalidate(u->gauge[g]);
   }
   u->needle_value[g]=cached;
   lv_meter_set_indicator_value(u->gauge[g],u->needle[g],value); /* invalidates old+new needle only */
  }
 }
 if(u->chart){
  unsigned long ck=mix(mix(2166136261UL,&m->history_stamp,sizeof m->history_stamp),&m->history_count,sizeof m->history_count);
  ck=mix(ck,m->favorites,sizeof m->favorites);
  if(ck==u->chart_key)return;
  u->chart_key=ck;
 }
 if(u->chart){
  unsigned series,j;
  for(series=0;series<3;series++){
   const N57Definition *def=&n57_definition[m->favorites[series]];
   lv_coord_t *points;
   if(!u->series[series])continue;
   points=lv_chart_get_y_array(u->chart,u->series[series]);
   for(j=0;j<N57_HISTORY;j++){
    if(j<N57_HISTORY-m->history_count)points[j]=LV_CHART_POINT_NONE;
    else {
     unsigned index=(m->history_head+N57_HISTORY-m->history_count+j-(N57_HISTORY-m->history_count))%N57_HISTORY;
     const N57Point *p=&m->history[index];
     points[j]=(p->valid&(1u<<series))?(lv_coord_t)((p->value[series]-def->min)*1000.0/(def->max-def->min)):LV_CHART_POINT_NONE;
    }
   }
  }
  lv_chart_refresh(u->chart);
 }
}
void n57_ui_fps(N57Ui *u,unsigned tenths)
{
 snprintf(u->fps_text,sizeof u->fps_text,"%u.%u fps",tenths/10u,tenths%10u);
 if(u->fps)lv_label_set_text(u->fps,u->fps_text);
}
void n57_ui_finish(N57Ui *u)
{
 if(u->screen){
  if(lv_scr_act()==u->screen)lv_scr_load(lv_obj_create(NULL));
  lv_obj_del(u->screen);u->screen=NULL;
 }
}
