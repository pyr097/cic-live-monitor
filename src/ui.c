#include "n57/i18n.h"
#include "n57/timer.h"
#include "n57/ui.h"
#include "n57/check.h"
#include "n57/watch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "text.h"
LV_FONT_DECLARE(n57_font_16)
LV_FONT_DECLARE(n57_font_24)
LV_FONT_DECLARE(n57_font_72) /* digits only */
LV_FONT_DECLARE(n57_font_100)
/* The LVGL fonts, with the Cyrillic letters they do not have (fonts/letters.c). */
#define lv_font_montserrat_14 n57_text_14
#define lv_font_montserrat_20 n57_text_20
#define lv_font_montserrat_28 n57_text_28
#define lv_font_montserrat_40 n57_text_40
#define lv_font_montserrat_48 n57_text_48
LV_FONT_DECLARE(n57_text_14)
LV_FONT_DECLARE(n57_text_20)
LV_FONT_DECLARE(n57_text_28)
LV_FONT_DECLARE(n57_text_40)
LV_FONT_DECLARE(n57_text_48)
/* The renderer owns one LVGL display on its UI thread. */
static unsigned spanish;
#ifdef N57_PRODUCTION
#define SOURCE_LABEL(model,live) (live)
#else
#define SOURCE_LABEL(model,live) ((model)->demo?"DEMO":(live))
#endif
/* Racing: carbon black, white figures, red highlights. Flat fills only: gradients are
   recomputed for every repainted line on the CIC CPU. */
/* Two sets of colours: the usual blue one, and the red one of the Sport mode, for every page and layout. */
typedef struct {unsigned bg,bg2,panel,panel2,edge,line,seg_off,text,muted,red,select,caption,light,row,track,pipe;} Palette;
static const Palette palettes[2]={
 {0x071119,0x0c1c2b,0x0e2233,0x0a1824,0x1d4a66,0x2a5470,0x172f42,0xeafaff,0x8fb4c8,0xff5a3c,0x14384f,0x5fc8f5,0x7fd4ff,0x132b3f,0x102636,0x2f86b5},
 {0x050304,0x070302,0x0b0504,0x070302,0x5a150d,0x5a150d,0x241412,0xfff4f0,0xb98a84,0xff3a18,0x3a0d0a,0xff5a48,0xff7a5c,0x2c120e,0x2e0f0b,0xff5a48}};
static const Palette *pal=palettes;
#define IS_RED (pal!=palettes)
#define BG (pal->bg)
#define BG2 (pal->bg2)
#define PANEL (pal->panel)
#define PANEL2 (pal->panel2)
#define EDGE (pal->edge)
#define LINE (pal->line)
#define SEG_OFF (pal->seg_off)
#define TEXT (pal->text)
#define MUTED (pal->muted)
#define RED (pal->red)
#define SELECT (pal->select)
#define CAPTION (pal->caption)
#define LIGHT (pal->light) /* the border of what is chosen */
#define ROW_LINE (pal->row)
/* The same in both. */
#define HOT 0xff2a2a
#define AMBER 0xc0453a
#define CYAN 0x8a2219
#define GREEN 0x8a2219
#define ACCENT 0xc0453a
#define NEEDLE 0xfff3ea
#define TICK 0xff9a8a
#define TRACK 0x2a0806
#define RUN_BEST 0xffc04d
#define COLD 0x3da5ff /* coolant and oil that are not warm yet */
#define TOO_HOT 0xff4040
/* The three lines of a chart. */
static unsigned chart_color(unsigned i){return i==0?RED:i==1?(IS_RED?RUN_BEST:CAPTION):TEXT;}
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
/* CV is written PS in German and English, ch in French, pk in Dutch, KM in Polish, and in Cyrillic in Russian. */
static const char *power_unit(const N57Model *m)
{
 if(m->power==N57_POWER_KW)return "kW";
 if(m->power==N57_POWER_HP)return "hp";
 if(spanish)return "CV";
 switch(n57_language){
 case N57_LANG_IT:return "CV";
 case N57_LANG_FR:return "ch";
 case N57_LANG_NL:return "pk";
 case N57_LANG_PT:return "cv";
 case N57_LANG_PL:return "KM";
 case N57_LANG_RU:return "л.с.";
 default:return "PS";
 }
}
static int in_miles(const N57Model *m){return !strcmp(n57_display_unit(m,N57_REGEN_DISTANCE),"mi");}
static const char *speed_unit(const N57Model *m){return in_miles(m)?"mph":"km/h";}
/* A string of the app in the language of the app; catalog and user text never passes here. */
static const char *tr(const char *s){static char out[192];return n57_translate(s,out,sizeof out);}
/* The short names of the Live tab, where the unit beside a value says the rest. */
static const char *live_name(unsigned id)
{
 return id==N57_BOOST?(spanish?"Turbo":"Boost"):id==N57_POWER?(spanish?"Potencia":"Power"):id==N57_TORQUE?(spanish?"Par motor":"Torque"):n57_definition[id].name;
}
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
static int too_wide(lv_obj_t *o,const char *text);
/* The first of these sizes at which the text fits, or the last one. The text stays centred on the same line. */
static lv_obj_t *fit_size(lv_obj_t *o,const lv_font_t *const font[],unsigned sizes)
{
 unsigned i;int middle=(int)lv_obj_get_style_y(o,0)+lv_obj_get_style_text_font(o,0)->line_height/2;
 for(i=0;i<sizes;i++){lv_obj_set_style_text_font(o,font[i],0);if(!too_wide(o,lv_label_get_text(o)))break;}
 lv_obj_set_y(o,(lv_coord_t)(middle-lv_obj_get_style_text_font(o,0)->line_height/2));return o;
}
/* The line at the top right of a page. */
static lv_obj_t *top_right(lv_obj_t *o)
{
 static const lv_font_t *const font[]={&n57_font_16,&lv_font_montserrat_14};
 lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);return fit_size(o,font,2);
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
  {"Drehmoment","Drehm."},{"Kraftstoffdruck","Kraftstoff"},{"Reinigung vor","Reinigung"},{"Nettoye il y a","Nettoye"},{"Limpiado hace","Limpiado"},{"Echappement","Echapp."},
  {"Intake air","Intake"},{"Regeneration","Regen"},{"Since regeneration","Since regen"},{"Refrigerante","Agua"},
  {"Saugrohrdruck (abs.)","Saugrohr (abs.)"},{"Soll-Ladedruck (abs.)","Soll-Turbo"},{"Leistung (geschaetzt)","Leistung"},
  {"DPF-Differenzdruck","DPF-Druck"},{"Seit Regeneration","Seit Reg."},{"Kuehlmittel","Wasser"},
  {"Pression admission (abs.)","Admission (abs.)"},{"Pression visee (abs.)","Turbo vise"},{"Pression rampe visee","Rampe visee"},
  {"Pression diff. FAP","Diff. FAP"},{"Depuis regeneration","Depuis reg."},{"Puissance estimee","Puissance"},{"Pression atmosph.","Atmo."},
  {"Pressione aspiraz. (ass.)","Aspiraz. (ass.)"},{"Sovralim. richiesta (ass.)","Turbo rich."},{"Pressione rail richiesta","Rail rich."},
  {"Pressione diff. DPF","Diff. DPF"},{"Contre-pression FAP au ralenti","Contre-pression FAP"},{"Contropressione DPF al minimo","Contropressione DPF"},
  {"Da rigenerazione","Da rigen."},
  {"Battery temperature","Battery temp."},{"Temperatura bateria","Temp. bateria"},{"Batterietemperatur","Akku-Temp."},{"Temperature batterie","Temp. batterie"},{"Temperatura batteria","Temp. batteria"},
  {"Soll-Ladespannung","Ladesoll"},{"Tension de charge","Charge"},{"Tensione di carica","Carica"},
 {"Potenza stimata","Potenza"},{"Pressione atmosferica","Atmosfera"},
  {"Давление впуска (абс.)","Впуск (абс.)"},{"Цель наддува (абс.)","Цель наддува"},{"Цель давления в рампе","Цель рампы"},{"Температура ОЖ","Темп. ОЖ"},
  {"Расчётная мощность","Мощность"},{"Крутящий момент","Момент"},{"Расход воздуха","Воздух"},{"Дроссель","Дросс."},{"Угол зажигания","УОЗ"},
  {"Низкое давление топлива","Топливо НД"},{"Атмосферное давление","Атмосф."},{"После регенерации","После рег."},{"Регенерация","Реген."},
  {"Противодавление DPF на холостых","Противодавление DPF"},{"Температура батареи","Темп. батареи"},
  {"Koelvloeistoftemp.","Koelvl.-temp."},{"Koelvloeistof","Koelvl."},{"Turbodruk doel (abs.)","Turbo doel"},{"Laadspanning doel","Laaddoel"},
  {"Geschat vermogen","Vermogen"},{"Luchtmassa","Lucht"},{"Ontstekingstijdstip","Ontsteking"},{"Ontsteking","Ontst."},
  {"Atmosferische druk","Luchtdruk"},{"Luchtdruk","Atmosf."},{"Regeneratie","Regen."},{"Sinds regeneratie","Sinds reg."},
  {"Turbodruk","Turbo"},{"Pressão admissão (abs.)","Admissão (abs.)"},{"Corrente da bateria","Corrente bat."},{"Temperatura da bateria","Temp. bateria"},
  {"Potência estimada","Potência"},{"Fluxo de ar","Ar"},{"Borboleta","Borb."},{"Avanço da ignição","Avanço"},
  {"Pressão atmosférica","Atmosfera"},{"Atmosfera","Atmosf."},{"Pressão rail alvo","Rail alvo"},{"Desde a regeneração","Desde reg."},
  {"Regeneração","Regen."},{"Doładowanie","Doład."},{"Doładowanie (abs.)","Doład. (abs.)"},{"Ciśnienie dolotu (abs.)","Dolot (abs.)"},
  {"Zadane doładowanie (abs.)","Zadane doład."},{"Zadane ciśnienie szyny","Zadana szyna"},{"Zadane ładowanie","Zad. ładow."},{"Przepływ powietrza","Powietrze"},
  {"Powietrze","Pow."},{"Prąd akumulatora","Prąd akum."},{"Temperatura akumulatora","Temp. akum."},{"Temperatura płynu","Temp. płynu"},
  {"Różnica ciśnień DPF","Różnica DPF"},{"Przepustnica","Przep."},{"Kąt zapłonu","Zapłon"},{"Ciśnienie atmosferyczne","Atmosfera"},
  {"Atmosfera","Atmosf."},{"Ciśnienie szyny","Szyna"},{"Moc szacowana","Moc"},{"Regeneracja","Regen."},
  {"Давление тормозов","Тормоза"},{"После охладителя EGR","После EGR"},{"Вихревые заслонки","Вихрь"},{"Drosselklappe","Drossel"},{"Drallklappen","Drall"},
  {"Volets de turbulence","Turbulence"},{"Farfalle turbolenza","Turbolenza"},{"Wervelkleppen","Wervel"},{"Borboletas admissão","Turbulência"},{"Klapy wirowe","Klapy"},
  {"Mariposas de turbulencia","Turbulencia"},{"Turbulencia","Turbul."},{"Caudal aire","Caudal"},{"Portata aria","Portata"},{"Turbulência","Turbul."},{"Turbulence","Turbul."},{"Turbolenza","Turbol."},{"Apres refroid. EGR","Apres EGR"},{"Dopo radiatore EGR","Dopo EGR"},{"Após radiador EGR","Após EGR"},{"Za chłodnicą EGR","Za EGR"},
  {"Ciśnienie hamulców","Hamulce"},{"Pressão de travagem","Travagem"},{"Przepustnica","Przep."},
  {"Od regeneracji","Od reg."},{"Przeciwciśnienie DPF na jałowym","Przeciwciśnienie DPF"},{"Niskie ciśnienie paliwa","Paliwo NC"},{"Мощность","Мощн."}};
 unsigned i;char text[64],big[96];const char *now=lv_label_get_text(o);
 if(!too_wide(o,now))return;
 lv_obj_set_style_text_letter_space(o,0,0);
 if(!too_wide(o,now))return;
 for(i=0;i<sizeof shorter/sizeof *shorter;i++){
  n57_upper(big,shorter[i][0],sizeof big);
  if(strcmp(now,big) && strcmp(now,shorter[i][0]))continue;
  /* "Refrigerante" is also the Italian word; "Agua" is only Spanish. */
  snprintf(text,sizeof text,"%s",!spanish && !strcmp(shorter[i][1],"Agua")?n57_language==N57_LANG_PT?"Líquido":"Liquido":shorter[i][1]);
  if(!strcmp(now,big))n57_upper(text,text,sizeof text);
  lv_label_set_text(o,text);now=lv_label_get_text(o);
  if(!too_wide(o,now))break; /* else a shorter one further down */
 }
 if(too_wide(o,lv_label_get_text(o))){
  lv_label_set_long_mode(o,LV_LABEL_LONG_DOT);
  lv_obj_set_height(o,lv_obj_get_style_text_font(o,0)->line_height);
 }
}
static lv_obj_t *caps(lv_obj_t *o)
{
 char t[128];n57_upper(t,lv_label_get_text(o),sizeof t);
 lv_label_set_text(o,t);lv_obj_set_style_text_letter_space(o,1,0);fit_caption(o);return o;
}
static unsigned accent(unsigned id){(void)id;return ACCENT;}
static void card(N57Ui *u,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,live_name(id),14,11,w-28,&lv_font_montserrat_14,CAPTION));
 u->values[id]=label(p,"--",14,h<90?29:(h>130?h/2-12:38),w-30,
                      h<90?&lv_font_montserrat_28:&lv_font_montserrat_40,TEXT);
 u->value_fonts[id]=h<90?&lv_font_montserrat_28:&lv_font_montserrat_40;
}

static void meter(N57Ui *u,const N57Model *m,unsigned index,unsigned signal,int x,int y,int size);
/* Moves a bar and repaints only the strip between the old end and the new one: lv_bar_set_value() paints all of it. */
static void move_bar(lv_obj_t *o,int value)
{
 lv_bar_t *b=(lv_bar_t *)o;lv_area_t a;int was=b->cur_value,wide,from,to;
 if(value==was)return;
 lv_obj_get_coords(o,&a);wide=lv_area_get_width(&a);
 from=wide*(value<was?value:was)/1000;to=wide*(value<was?was:value)/1000;
 b->cur_value=value;
 if(from==to)return; /* less than a pixel */
 a.x2=(lv_coord_t)(a.x1+to+3);a.x1=(lv_coord_t)(a.x1+from-4);
 lv_obj_invalidate_area(o,&a);
}
/* A bar of a temperature takes its colour too. */
static void bar_color(lv_obj_t *b,unsigned rgb)
{
 lv_color_t c=lv_color_hex(rgb);
 if(lv_obj_get_style_bg_color(b,LV_PART_INDICATOR).full!=c.full)lv_obj_set_style_bg_color(b,c,LV_PART_INDICATOR);
}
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
static float rpm_max(const N57Model *m){return (float)n57_top_rpm(m,0);}
static void bar_card(N57Ui *u,const N57Model *m,unsigned id,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);int bh=h>120?16:10;
 const lv_font_t *f=h>150?&lv_font_montserrat_48:(h>100?&lv_font_montserrat_40:&lv_font_montserrat_28);
 bar(p,0,0,w,3,accent(id));lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);
 caps(label(p,live_name(id),16,11,w-30,&lv_font_montserrat_14,CAPTION));
 u->values[id]=label(p,"--",16,(h-bh-18-f->line_height)/2+16,w-30,f,TEXT);u->value_fonts[id]=f;
 level(u,p,id,16,h-bh-14,w-32,bh,id==N57_RPM?0.0f:(id==N57_BOOST?0.0f:(float)n57_definition[id].min),
       id==N57_RPM?rpm_max(m):(id==N57_BOOST?2.5f:id==N57_OIL || id==N57_COOLANT?130.0f:(float)n57_definition[id].max));
 if(id==N57_OIL || id==N57_COOLANT)u->bar_min[id]=40.0f;
 u->bar_min[id]=(float)n57_convert(m,id,u->bar_min[id]);u->bar_max[id]=(float)n57_convert(m,id,u->bar_max[id]);
 if(id==N57_POWER || id==N57_TORQUE){u->bar_min[id]=0;u->bar_max[id]=(float)n57_top(m,id);} /* as the Sport dials */
}
/* Dial scales. Boost is drawn in hundredths of a bar: LVGL meters are integer. */
typedef struct {int min,max,edge[2];unsigned zone[3];float scale;} Dial;
static void dial_scale(const N57Model *m,unsigned id,Dial *d)
{
 const Dial boost={0,300,{180,255},{CYAN,AMBER,RED},100.0f};
 const Dial boost_psi={0,40,{26,37},{CYAN,AMBER,RED},1.0f},boost_kpa={0,320,{180,255},{CYAN,AMBER,RED},1.0f};
 const Dial temperature={40,140,{70,120},{CYAN,GREEN,RED},1.0f},fahrenheit={120,280,{158,248},{CYAN,GREEN,RED},1.0f};
 const char *unit=n57_display_unit(m,id);
 if(id==N57_RPM){
  d->min=0;d->max=n57_top_rpm(m,1);
  d->edge[0]=d->max*60/100;d->edge[1]=d->max*85/100;
  d->zone[0]=GREEN;d->zone[1]=AMBER;d->zone[2]=RED;d->scale=1.0f;
 }else if(id==N57_BOOST)*d=!strcmp(unit,"psi")?boost_psi:!strcmp(unit,"kPa")?boost_kpa:boost;
 else *d=strchr(unit,'F')?fahrenheit:temperature;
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
static lv_obj_t *raw_label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *font,unsigned color);
static const char *say(const N57Model *m,const char *en,const char *es); /* extra_ui.h */
#include "corner.h"
#include "sport.h"
/* The shortest and longest glide: a lone change still moves quickly, a slow car never lags far. */
#define NEEDLE_MIN_MS 100u
#define NEEDLE_MAX_MS 450u
/* The same steady speed as the needles of the Sport dials, for everything else that moves. Without a value,
 * or while frames are slow (ease 0), it jumps; the first value after that is shown at once. */
static float glide(N57Glide *g,float target,int valid,unsigned ease,uint32_t now)
{
 uint32_t gone;
 if(!valid || !ease || !g->ms){
  g->shown=g->from=g->to=target;g->at=now;g->ms=valid?NEEDLE_MIN_MS:0;return target;
 }
 if(target!=g->to){
  uint32_t apart=now-g->at;
  g->ms=apart<NEEDLE_MIN_MS?NEEDLE_MIN_MS:(apart>NEEDLE_MAX_MS?NEEDLE_MAX_MS:apart);
  g->from=g->shown;g->to=target;g->at=now;
 }
 gone=now-g->at;
 return g->shown=gone>=g->ms?target:g->from+(target-g->from)*(float)gone/(float)g->ms;
}
#include "slant.h"
#include "gseries.h"
static void drive_layout(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,int top,int bottom,uint32_t now)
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
 case N57_GSERIES:drive_wings(u,m,ids,count);break;
 case N57_SPORT:drive_race(u,m,ids,count,now);break;
 default:
  if((m->available&(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))==(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))
   drive_round(u,m,ids,count);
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
 if(d.scale>1.0f)lv_obj_add_event_cb(o,boost_ticks,LV_EVENT_DRAW_PART_BEGIN,NULL);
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
 {lv_obj_t *l=label(u->screen,signal==N57_BOOST?(d.scale>1.0f?"TURBO / BAR":!strcmp(n57_display_unit(m,signal),"psi")?"TURBO / PSI":"TURBO / KPA"):n57_definition[signal].name,x+10,y+size*3/5+49,size-20,&lv_font_montserrat_14,CAPTION);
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
 int decimals=n57_decimals(m,i);
 if(i==N57_REGEN)snprintf(b,128,"%s",value>=0.5?(spanish?"Activa":"Active"):(spanish?"Inactiva":"Inactive"));
 else if(plain)snprintf(b,128,"%.*f",decimals,value);
 else snprintf(b,128,"%.*f %s",decimals,value,i==N57_POWER?power_unit(m):
               !spanish && !strcmp(n57_display_unit(m,i),"mg/ciclo")?"mg/cycle":n57_display_unit(m,i));
}
/* A temperature that is still low or already too high, on every page: blue, red, or 0. */
static unsigned temperature_color(const N57Ui *u,const N57Model *m,unsigned id,uint32_t now)
{
 if((id==N57_COOLANT && (u->warnings&N57_WARN_COOLANT)) || (id==N57_OIL && (u->warnings&N57_WARN_OIL)))return TOO_HOT;
 return n57_cold(m,id,now)?COLD:0;
}
/* The largest font up to the given one that fits. Unchanged: no repaint, no refit. */
static void put_raw(lv_obj_t *o,const lv_font_t *font,const char *b)
{
 static const lv_font_t *const smaller[]={&lv_font_montserrat_40,&lv_font_montserrat_28,&lv_font_montserrat_20,&lv_font_montserrat_14};
 lv_point_t size;unsigned f;int most=(int)(intptr_t)lv_obj_get_user_data(o); /* the room there is */
 if(!strcmp(lv_label_get_text(o),b))return;
 if(!most){most=lv_obj_get_style_width(o,0);lv_obj_set_user_data(o,(void *)(intptr_t)most);}
 lv_label_set_text(o,b);
 for(f=0;;f++){
  lv_txt_get_size(&size,b,font,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(size.x<=most || f==4)break;
  if(smaller[f]->line_height<font->line_height)font=smaller[f];
 }
 if(lv_obj_get_style_text_font(o,0)!=font)lv_obj_set_style_text_font(o,font,0);
 /* A new number repaints its label: only as wide as the number, not the whole row. */
 if(lv_obj_get_style_text_align(o,0)==LV_TEXT_ALIGN_AUTO){
  int wide=(size.x+17)/16*16;if(wide>most)wide=most;
  if(wide!=(int)lv_obj_get_style_width(o,0))lv_obj_set_width(o,(lv_coord_t)wide);
 }
}
static void put_value(lv_obj_t *o,const lv_font_t *font,const char *b){put_raw(o,font,tr(b));}
#define PAGE_TOP 8              /* above it nothing, below it the tabs */
#define PAGE_BOTTOM(height) ((height)-50)
#include "screens_ui.h"
#include "faults_ui.h"
/* The header of the gauges page on the other built-in pages: title, status tab with the ECU, side rails. */
static void frame(N57Ui *u,const N57Model *m,const char *title)
{
 int w=u->width,notch=w>=1100?420:340;lv_obj_t *o;
 if(title)label(u->screen,title,24,10,260,&lv_font_montserrat_20,CAPTION);
 o=raw_label(u->screen,m->edit && m->page==N57_ENGINE?"":m->identity,w-notch+36,13,notch-60,&n57_font_16,TEXT);
 top_right(o);
}
#include "monitor_ui.h"
#include "extra_ui.h"
#include "notice.h"
#include "check_ui.h"
#include "tests_ui.h"
#include "gearbox_ui.h"
#include "overview_ui.h"
#include "force_ui.h"
#include "air_ui.h"
#include "settings_ui.h"
/* The largest size at which every tab of the bottom bar fits, so that all of them look the same. */
static const lv_font_t *tab_font(const N57Model *m,const unsigned *order,unsigned count,int wide)
{
 static const lv_font_t *const font[]={&lv_font_montserrat_20,&n57_font_16,&lv_font_montserrat_14};unsigned f,i;char text[192],big[192];
 for(f=0;f<2;f++){
  for(i=0;i<count;i++)if(n57_visible(m,order[i])){
   lv_point_t size;
   n57_upper(big,order[i]>=N57_PAGES?m->screens->page[order[i]-N57_PAGES].title:tr(display_text(page_name(m,order[i]),spanish,text,sizeof text)),sizeof big);
   lv_txt_get_size(&size,big,font[f],1,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   if(size.x>wide)break;
  }
  if(i==count)break;
 }
 return font[f];
}
static void build_page(N57Ui *u,const N57Model *m,uint32_t now)
{
 int w=u->width,h=u->height,top=PAGE_TOP,bottom=PAGE_BOTTOM(h);unsigned i,tabs=0,tab=0,order[N57_TABS],count=n57_page_order(m,order);
 const lv_font_t *tab_text=&lv_font_montserrat_14;
 lv_obj_clean(u->screen);memset(u->values,0,sizeof u->values);memset(u->gauge,0,sizeof u->gauge);
 memset(u->needle,0,sizeof u->needle);
 memset(u->value_fonts,0,sizeof u->value_fonts);memset(u->bars,0,sizeof u->bars);
 memset(u->seg,0,sizeof u->seg);u->seg_count=u->seg_lit=0;
 memset(u->needle_glide,0,sizeof u->needle_glide);memset(u->bar_glide,0,sizeof u->bar_glide);memset(&u->seg_glide,0,sizeof u->seg_glide);
 u->speed_bare=0;u->speed=u->run_time=u->run_unit=u->run_speed=u->run_bar=u->run_every=u->run_note[0]=u->run_note[1]=NULL;
 u->overview=u->tails=0;u->notice=NULL;u->noticed=0;memset(u->drawn,0,sizeof u->drawn);memset(u->tyre,0,sizeof u->tyre);u->puff[0]=NULL;
 u->cornered=0;u->sport=u->slants=u->wings=u->pairs=u->marks[0]=u->marks[1]=0;u->dial_top[0]=u->dial_top[1]=NULL;u->dial_at[0]=u->dial_at[1]=u->dial_peak[0]=u->dial_peak[1]=-1;
 memset(&u->force,0,sizeof u->force);memset(u->flow,0,sizeof u->flow);u->air=0;
 memset(u->box_bar,0,sizeof u->box_bar);memset(u->box_time,0,sizeof u->box_time);
 u->gear_label=u->gear_mode=u->gear_oil=u->box=u->lamp=u->sweep=NULL;
 skin=&skins[IS_RED];
 {lv_color_t back=lv_color_hex(skin->bg);if(lv_obj_get_style_bg_color(u->screen,0).full!=back.full)lv_obj_set_style_bg_color(u->screen,back,0);}
u->peak[0]=u->peak[1]=NULL;u->user=NULL;memset(u->widget,0,sizeof u->widget);
 memset(u->series,0,sizeof u->series);u->chart=NULL;u->fps=NULL;u->detail=NULL;u->page=m->page;u->detail_id=m->detail;
 /* No header: the whole screen above the tabs is data. The identity is in Settings. */
 for(i=0;i<count;i++)tabs+=n57_visible(m,order[i]);
 if(tabs)tab_text=tab_font(m,order,count,w/(int)tabs-34);
 for(i=0;i<count;i++)if(n57_visible(m,order[i])){
  unsigned page=order[i];int ty=(35-tab_text->line_height)/2+(tab_text==&lv_font_montserrat_20?1:0);
  int x=(int)tab++*w/(int)tabs;lv_obj_t *p=panel(u->screen,x+3,h-43,w/(int)tabs-6,39);
  lv_obj_set_style_bg_color(p,lv_color_hex(m->page==page?skin->select:skin->bg),0);
  if(m->page!=page)lv_obj_set_style_border_width(p,0,0);else lv_obj_set_style_border_color(p,lv_color_hex(skin->edge),0);
  {lv_obj_t *t=caps(page>=N57_PAGES?
    raw_label(p,m->screens->page[page-N57_PAGES].title,2,ty,w/(int)tabs-10,tab_text,m->page==page?skin->text:skin->unit):
    label(p,page_name(m,page),2,ty,w/(int)tabs-10,tab_text,m->page==page?skin->text:skin->unit));
   lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_CENTER,0);}
  if(m->page==page){bar(p,0,36,w/(int)tabs-6,3,HOT);lv_obj_set_style_radius(lv_obj_get_child(p,-1),0,0);}
 }

 /* The user's own pages keep their whole grid; the Sport dials and Faults draw their own header. */
 if(m->page<N57_PAGES && m->page!=N57_FAULTS && !(m->page==N57_DRIVE && (m->layout==2 || (m->layout>=N57_GSERIES && m->layout!=N57_GFORCE) || (m->layout==0 &&
    (m->available&(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))==(N57_BIT(N57_POWER)|N57_BIT(N57_TORQUE)))))){
  static const char *const view[][2]={{NULL,NULL},{"Engine check","Revisar motor"},{"Pull recorder","Registro a fondo"},{"Acceleration","Aceleracion"},{"Tests","Pruebas"},{"Gearbox","Caja de cambios"}};
  if(m->page==N57_DRIVE && (m->layout==N57_OVERVIEW || m->layout==N57_GFORCE)){} /* its own header */
  else if(m->view_at==N57_VIEW_TIMES)fit_caption(label(u->screen,m->spanish?view[3][1]:view[3][0],24,10,w>=1100?180:162,&lv_font_montserrat_20,CAPTION));
  else frame(u,m,m->page==N57_DRIVE?NULL:m->page==N57_DPF && m->dpf_view==N57_DPF_AIR?say(m,"Intake and EGR","Admision y EGR"):m->view_at?view[m->view_at][m->spanish!=0]:page_name(m,m->page));
  top=48;
 }
 if(m->page>=N57_PAGES)user_build(u,m);
 else if(m->page==N57_FAULTS)faults_page(u,m);
 else if(m->page==N57_DRIVE){
  unsigned ids[N57_DRIVE_SLOTS],count=n57_drive_signals(m,ids);
  if(m->layout==N57_OVERVIEW)overview_page(u,m,now,top,bottom);
  else if(m->layout==N57_GFORCE)force_page(u,m,now,top,bottom);
  else if(count)drive_layout(u,m,ids,count,top,bottom,now);
 }else if(m->page==N57_ENGINE && m->view_at){
  if(m->view_at==N57_VIEW_CHECK)check_page(u,m,top,bottom);
  else if(m->view_at==N57_VIEW_PULL)pull_page(u,m,top,bottom);
  else if(m->view_at==N57_VIEW_GEARBOX)gearbox_page(u,m,top,bottom,now);
  else if(m->view_at==N57_VIEW_TIMES)times_page(u,m,top,bottom);
  else tests_page(u,m,top,bottom);
 }else if(m->page==N57_ENGINE && !m->detail){
  if(m->edit)monitor_editor(u,m,top,bottom);else monitor_cards(u,m,top,bottom);
 }else if(m->page==N57_DPF && m->dpf_view==N57_DPF_AIR){
  air_page(u,m,top,bottom);
 }else if(m->page==N57_DPF && m->dpf_view){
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
   unsigned views[2],buttons=m->page==N57_DPF?n57_dpf_buttons(m,views):0;int x=150;
   unsigned cols=count<=6?3u:(w>=1100?5u:4u),rows=(count+cols-1)/cols;
   int ch=(bottom-top)/(int)rows;
   for(i=0;i<count;i++){
    unsigned left=count-(i/cols)*cols;
    int cw=(w-40)/(int)(left<cols?left:cols);
    card(u,ids[i],24+(int)(i%cols)*cw,top+(int)(i/cols)*ch,cw-8,ch-8);
    if(buttons && m->dpf_at==i+buttons){
     lv_obj_t *p=lv_obj_get_child(u->screen,-1);
     lv_obj_set_style_bg_color(p,lv_color_hex(SELECT),0);lv_obj_set_style_border_color(p,lv_color_hex(LIGHT),0);
    }
   }
   for(i=0;i<buttons;i++){
    int wide=views[i]==N57_DPF_AIR?170:104;
    wide_chip(u,views[i]==N57_DPF_AIR?say(m,"Intake and EGR","Admision y EGR"):m->spanish?"Historial":"History",x,wide,m->dpf_at==i);x+=wide+10;
   }
  }
 }else if(m->page==N57_CHARTS){
  if(!m->detail)wide_chip(u,m->spanish?"Elegir lineas":"Change lines",150,170,1);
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
   label(u->screen,n57_definition[m->favorites[i]].name,26+(int)i*(w-52)/3,top,(w-52)/3,&lv_font_montserrat_14,chart_color(i));
   u->series[i]=lv_chart_add_series(u->chart,lv_color_hex(chart_color(i)),LV_CHART_AXIS_PRIMARY_Y);
  }
  label(u->screen,"Escala normalizada 0-100%  /  ventana de 5 minutos",26,top+23,w-52,&lv_font_montserrat_14,MUTED);
 }else settings_page(u,m,top,bottom);
 if(m->detail){
  lv_obj_t *p=panel(u->screen,24,top,w-48,bottom-top-8);u->detail=p;
  char meta[128];
  label(p,n57_definition[m->selected].name,20,20,w-88,&lv_font_montserrat_28,CAPTION);
  u->values[m->selected]=label(p,"--",20,78,w-88,&lv_font_montserrat_48,TEXT);
  u->value_fonts[m->selected]=&lv_font_montserrat_48;
  if(m->peak_valid[m->selected])snprintf(meta,sizeof meta,"Maximo de sesion: %.2f %s",n57_convert(m,m->selected,m->peaks[m->selected]),
   n57_display_unit(m,m->selected));
  else strcpy(meta,"Sin maximo registrado");
  label(p,meta,20,144,w-88,&lv_font_montserrat_20,MUTED);
  snprintf(meta,sizeof meta,"Origen: %s  /  favorito %u de 3",SOURCE_LABEL(m,m->sample[m->selected].source==N57_CIC?"CIC":"Diagnosis"),m->favorite_slot+1);
  label(p,meta,20,182,w-88,&lv_font_montserrat_14,MUTED);
  label(p,"Arriba/abajo: indicador   Der: asignar favorito   Izq: cambiar hueco",20,bottom-top-67,w-88,&lv_font_montserrat_14,MUTED);
 }
}
/* build_page may return early; the status pill always exists, n57_ui_update relies on it. */
static void build(N57Ui *u,const N57Model *m,uint32_t now)
{
 build_page(u,m,now);
 /* Status pill above the tabs: only for alerts and missing data. */
 u->status=label(u->screen,m->status,u->width/2-320,u->height-84,640,&lv_font_montserrat_14,TEXT);
 lv_obj_set_style_text_align(u->status,LV_TEXT_ALIGN_CENTER,0);
 lv_obj_set_style_bg_color(u->status,lv_color_hex(PANEL2),0);lv_obj_set_style_bg_opa(u->status,LV_OPA_COVER,0);
 lv_obj_set_style_border_color(u->status,lv_color_hex(EDGE),0);lv_obj_set_style_border_width(u->status,1,0);
 lv_obj_set_style_pad_ver(u->status,5,0);lv_obj_set_style_radius(u->status,4,0);
 lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);
}
/* A red line runs across the top once when the Sport mode begins. */
#define SWEEP_MS 400u
static void sweep_update(N57Ui *u,uint32_t now)
{
 int w;
 if(!u->sweep)return;
 w=(int)((uint32_t)(now-u->sweep_at)*(uint32_t)(u->width*3/4)/SWEEP_MS);
 if(w>=u->width*3/4 || !u->ease){lv_obj_del(u->sweep);u->sweep=NULL;return;}
 lv_obj_set_x(u->sweep,(lv_coord_t)w);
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
 h=mix(h,&m->popups,sizeof m->popups);h=mix(h,&m->dpf_at,sizeof m->dpf_at);h=mix(h,&m->dpf_view,sizeof m->dpf_view);h=mix(h,&m->sporty,sizeof m->sporty);h=mix(h,&m->red_style,sizeof m->red_style);h=mix(h,&m->layout_other,sizeof m->layout_other);
 h=mix(h,&m->times_armed,sizeof m->times_armed);
 h=mix(h,&m->view_at,sizeof m->view_at);h=mix(h,&m->view_button,sizeof m->view_button);
 {int oil=m->page==N57_DRIVE && (m->layout==N57_GSERIES || m->layout==N57_SPORT) && n57_oil_pressure(m);h=mix(h,&oil,sizeof oil);}
 if(m->view_at==N57_VIEW_TESTS)h=mix(h,&m->gear.known,sizeof m->gear.known);
 if(m->view_at==N57_VIEW_TESTS && m->check)h=mix(h,&m->check->count,sizeof m->check->count);
 if(m->view_at==N57_VIEW_CHECK && m->check){
  int coolant=(int)m->check->coolant;
  h=mix(h,&m->check->serial,sizeof m->check->serial);h=mix(h,&coolant,sizeof coolant);
 }
 if((m->view_at==N57_VIEW_PULL || m->view_at==N57_VIEW_TESTS) && m->pull)h=mix(h,&m->pull->serial,sizeof m->pull->serial);
 if(m->dpf_view==N57_DPF_HISTORY && m->dpf)h=mix(h,&m->dpf->serial,sizeof m->dpf->serial);
 if((m->view_at==N57_VIEW_TIMES || m->view_at==N57_VIEW_TESTS) && m->timer)h=mix(h,&m->timer->serial,sizeof m->timer->serial);
 h=mix(h,&m->selected,sizeof m->selected);h=mix(h,&m->demo,sizeof m->demo);
 h=mix(h,m->favorites,sizeof m->favorites);h=mix(h,&m->favorite_slot,sizeof m->favorite_slot);
 h=mix(h,&m->power,sizeof m->power);h=mix(h,&m->units,sizeof m->units);h=mix(h,&m->car_units,sizeof m->car_units);h=mix(h,&m->layout,sizeof m->layout);h=mix(h,&m->logging,sizeof m->logging);
 {int top[2];top[0]=n57_top(m,N57_POWER);top[1]=n57_top(m,N57_TORQUE);h=mix(h,top,sizeof top);}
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
 unsigned i,moved=0;char b[128];
 pal=&palettes[n57_red(m)];spanish=m->spanish;u->warnings=n57_warnings(m,now,u->warnings);
 /* Settings and detail contain selection/identity text: rebuild on update. */
 {
  /* Rebuilding repaints the whole 1280x480 overlay: only when its content changed. */
  unsigned long key=build_key(m)^(n57_language*97003UL)^(m->lang_choice*7919UL)^(m->edit_serial*40503UL)^(m->page==N57_FAULTS?faults_serial()*2654435761UL:0)^((overview_state(u,m,now)+gear_state(m,now)+force_state(u,m,now))*2246822519UL);
  if(u->page!=m->page || u->detail_id!=m->detail || u->key!=key){
   {int came=IS_RED && !u->red && u->page==N57_DRIVE && m->page==N57_DRIVE;
    build(u,m,now);u->red=IS_RED;
    if(came && u->ease){u->sweep=bar(u->screen,0,0,u->width/4,4,skin->hot);art(u->sweep);u->sweep_at=now;}}
   u->key=key;u->chart_key=0;u->needle_value[0]=u->needle_value[1]=-1;
   /* Resolve newly built geometry before fitting text or updating chart points. */
   lv_obj_update_layout(u->screen);
  }
 }
 if(m->page==N57_DRIVE){
  notice_update(u,m);
  if(m->red_style==N57_RED_AUTO && m->gear.known && m->layout!=N57_SPORT && m->layout_other==N57_SPORT)sport_ready(u->width,6,!m->sporty);
 }
 {
  /* The line above the tabs: what the Live tab says at its top left, for the other tabs; and what is missing. */
  int high=n57_boost_high(m,now),hot=m->page!=N57_DRIVE && (u->warnings&(N57_WARN_COOLANT|N57_WARN_OIL));
  int hide=!(high || hot || (!m->available && m->page!=N57_FAULTS));lv_color_t bg=lv_color_hex(high || hot?HOT:PANEL2);
  set_text(u->status,hot?warning_text(m,n57_first_warning(u->warnings)):high?"AVISO PERSONAL / turbo":m->status);
  set_color(u->status,high || hot?TEXT:MUTED);
  if(lv_obj_get_style_bg_color(u->status,0).full!=bg.full)lv_obj_set_style_bg_color(u->status,bg,0);
  /* Clearing or setting the flag repaints even when it does not change. */
  if(hide!=(int)lv_obj_has_flag(u->status,LV_OBJ_FLAG_HIDDEN)){
   if(hide)lv_obj_add_flag(u->status,LV_OBJ_FLAG_HIDDEN);else lv_obj_clear_flag(u->status,LV_OBJ_FLAG_HIDDEN);
  }
 }
 if(u->sport || u->slants || u->wings)sport_update(u,m);
 gear_update(u,m);if(u->box)gearbox_update(u,m,now);sweep_update(u,now);
 if(u->speed)speed_update(u,m,now);
 if(u->run_time || u->run_note[0])times_update(u,m,now);
 if(u->overview){tyres_update(u,m,now);puffs_update(u,u->ease?now:0);}
 for(i=0;i<N57_SIGNALS;i++)if(u->values[i]){
  int valid=n57_valid(m,i,now);unsigned color=MUTED;double value=valid?m->sample[i].value:0;
  if(valid){color=temperature_color(u,m,i,now);if(!color && u->overview)color=overview_mark(u->warnings,i);if(!color)color=skin->text;}
  /* The same number in the same colour is not written again. Anything else that changes it builds the page anew. */
  if(u->drawn[i].color==color && u->drawn[i].value==value)continue;
  u->drawn[i].color=color;u->drawn[i].value=value;moved=1;
  if(valid){
   value_text(m,i,(m->page==N57_ENGINE && !m->detail) || u->overview || u->air || u->force.ring || (u->pairs && !(u->cornered>>i&1u)) || slant_plain(u,i) || (u->gauge[0] && (u->sport?i==N57_POWER || i==N57_TORQUE || i==N57_RPM: i==N57_RPM || i==N57_BOOST)),b);
   /* The Sport dials start at zero: braking torque reads 0, as their needles do. */
   if((u->sport || u->slants || u->wings) && (i==N57_POWER || i==N57_TORQUE) && n57_display_value(m,i)<0.5)strcpy(b,"0");
   else if(b[0]=='-' && slant_bar(u,i))snprintf(b,sizeof b,"%.*f",n57_decimals(m,i),0.0); /* a bar ends at zero */
  }else strcpy(b,"--");
  set_color(u->values[i],color);put_value(u->values[i],u->value_fonts[i],b);
 }
 if(u->tails && moved)tails_update(u);
 if(u->force.ring)force_update(u,m,now);
 if(u->air)air_update(u,m,now);
 if(u->pairs)pairs_update(u);
 if(u->slants)slant_update(u,m,now);
 user_trace(u,m,now);
 if(u->user)user_update(u,m,now);
 for(i=0;i<N57_SIGNALS;i++)if(u->bars[i]){
  int valid=n57_valid(m,i,now),pos;
  float v=valid?(float)n57_display_value(m,i):u->bar_min[i];
  float f=(v-u->bar_min[i])/(u->bar_max[i]-u->bar_min[i]);
  f=glide(&u->bar_glide[i],f<0?0:(f>1?1:f),valid,u->ease,now);pos=(int)(f*1000.0f);
  move_bar(u->bars[i],pos);
  if(i==N57_OIL || i==N57_COOLANT){unsigned c=temperature_color(u,m,i,now);bar_color(u->bars[i],c?c:u->overview?RED:accent(i));}
 }
 if(u->seg_count){
  int valid=n57_valid(m,N57_RPM,now);
  float v=valid?(float)m->sample[N57_RPM].value:0.0f;
  float f=(v-u->bar_min[N57_RPM])/(u->bar_max[N57_RPM]-u->bar_min[N57_RPM]);
  unsigned lit,k;
  f=glide(&u->seg_glide,f<0?0:(f>1?1:f),valid,u->ease,now);lit=(unsigned)(f*(float)u->seg_count+0.5f);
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
   float target=valid?(float)n57_display_value(m,id)*u->dial_scale[g]:0.0f;
   if(target<(float)u->dial_min[g])target=(float)u->dial_min[g];
   if(target>(float)u->dial_max[g])target=(float)u->dial_max[g];
   target=glide(&u->needle_glide[g],target,valid,u->ease,now);
   if(u->sport || u->wings){
    int at=valid?(int)((target-(float)u->dial_min[g])*(float)(u->sport?ROUND_SPAN:WING_ONE)/(float)(u->dial_max[g]-u->dial_min[g])+0.5f):-1;
    if(u->sport)round_turn(u,g,at);else wing_turn(u,g,at);
    continue;
   }
   value=(int)(target+0.5f);cached=valid?value:-2;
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
