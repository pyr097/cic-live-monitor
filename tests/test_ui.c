#include "n57/faults.h"
#include "n57/i18n.h"
#include "n57/ui.h"
#include "n57/check.h"
#include <math.h>
#include "n57/diag.h"
#include "n57/screens.h"
#include "n57/timer.h"
#include "n57/watch.h"
#include <cicfw/app.h>
#include "cicfw/lvgl.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/engine.h"
static unsigned char *pixels;static unsigned width,height,presents;static unsigned long sent;
static void flush(lv_disp_drv_t *d,const lv_area_t *a,lv_color_t *c){
 /* Direct mode, as CFW does: LVGL drew into pixels already. */
 assert(a->x1>=0 && a->y1>=0 && a->x2<(int)width && a->y2<(int)height && (unsigned char *)c==pixels);
 if(!lv_disp_flush_is_last(d)){lv_disp_flush_ready(d);return;}
 {lv_disp_t *display=_lv_refr_get_disp_refreshing();unsigned k;assert(display->inv_p);
  for(k=0;k<display->inv_p;k++)if(!display->inv_area_joined[k])sent+=lv_area_get_size(&display->inv_areas[k]);}
 ++presents;lv_disp_flush_ready(d);
}
static void opaque(void){unsigned i;for(i=0;i<width*height;i++)assert(pixels[i*4+3]==0xff);}
static int has_text(lv_obj_t *o,const char *wanted){
 unsigned i;if(lv_obj_check_type(o,&lv_label_class) && !strcmp(lv_label_get_text(o),wanted))return 1;
 for(i=0;i<lv_obj_get_child_cnt(o);i++)if(has_text(lv_obj_get_child(o,(int)i),wanted))return 1;
 return 0;
}
static int has_part(lv_obj_t *o,const char *wanted){ /* any label that contains it */
 unsigned i;if(lv_obj_check_type(o,&lv_label_class) && strstr(lv_label_get_text(o),wanted))return 1;
 for(i=0;i<lv_obj_get_child_cnt(o);i++)if(has_part(lv_obj_get_child(o,(int)i),wanted))return 1;
 return 0;
}
static void image(const char *path){
 opaque();
 FILE *f=fopen(path,"wb");unsigned i;assert(f);fprintf(f,"P6\n%u %u\n255\n",width,height);
 for(i=0;i<width*height;i++){unsigned char rgb[3]={pixels[i*4+2],pixels[i*4+1],pixels[i*4]};assert(fwrite(rgb,1,3,f)==3);}
 assert(!fclose(f));
}
/* Every letter of every text is in its font, and no letter was cut in two. */
static void letters(lv_obj_t *o){
 unsigned i;
 if(lv_obj_check_type(o,&lv_label_class)){
  const char *s=lv_label_get_text(o);uint32_t at=0;lv_font_glyph_dsc_t g;
  while(s[at]){
   unsigned c=(unsigned char)s[at];uint32_t from=at,code=_lv_txt_encoded_next(s,&at);
   if(c>=0x80 && (!code || at-from<2 || at>strlen(s))){printf("half a letter: %s\n",s);assert(0);}
   if(code!='\n' && !lv_font_get_glyph_dsc(lv_obj_get_style_text_font(o,0),&g,code,0)){printf("no letter U+%04X: %s\n",(unsigned)code,s);assert(0);}
  }
 }
 for(i=0;i<lv_obj_get_child_cnt(o);i++)letters(lv_obj_get_child(o,(int)i));
}
/* Every control inside its parent, and no two panels or dials on top of each other. */
static void fits(lv_obj_t *screen){
 unsigned i,j,n=lv_obj_get_child_cnt(screen);
 letters(screen);
 for(i=0;i<n;i++){
  lv_area_t a,b,x;lv_obj_t *o=lv_obj_get_child(screen,(int)i);lv_obj_get_coords(o,&a);
  if(!(a.x1>=0 && a.y1>=0 && a.x2<(int)width && a.y2<(int)height))fprintf(stderr,"outside: %d %d %d %d %s\n",a.x1,a.y1,a.x2,a.y2,lv_obj_check_type(o,&lv_label_class)?lv_label_get_text(o):"");
  assert(a.x1>=0 && a.y1>=0 && a.x2<(int)width && a.y2<(int)height);
  if(lv_obj_check_type(o,&lv_label_class))continue; /* dial captions sit on their dial */
  if(a.y1>(int)height-50)continue; /* tabs */
  if(lv_obj_has_flag(o,LV_OBJ_FLAG_USER_1))continue; /* art of the Sport dials */
  for(j=0;j<lv_obj_get_child_cnt(o);j++){
   lv_obj_get_coords(lv_obj_get_child(o,(int)j),&b); assert(b.x1>=a.x1 && b.x2<=a.x2+1 && b.y1>=a.y1 && b.y2<=a.y2+1); /* accents run under the border */
  }
  for(j=0;j<i;j++){
   lv_obj_t *q=lv_obj_get_child(screen,(int)j);if(lv_obj_check_type(q,&lv_label_class) || lv_obj_has_flag(q,LV_OBJ_FLAG_USER_1))continue;
   lv_obj_get_coords(q,&b);assert(!_lv_area_intersect(&x,&a,&b));
  }
 }
}
/* Driving page of every bundled engine in the four layouts. */
static void engines_drive(lv_disp_t *display,N57Ui *ui){
 static N57Profile p;static N57Model m;unsigned i,k,l,shown=0;(void)engine_select;(void)engine_ident_profile;
 for(i=0;i<sizeof engines/sizeof engines[0];i++){
  const EngineDef *e=engines+i;unsigned ids[N57_DRIVE_SLOTS],count,j;N57Mask all;char name[128];unsigned long hash[N57_LAYOUTS];
  for(j=0;j<i;j++)if(!strcmp(engines[j].name,e->name))break;
  if(j<i)continue;
  assert(!n57_profile_builtin(e->definition,&p) && p.count);
  n57_init(&m,0);n57_available(&m,engine_signals(&p,e));
  snprintf(m.identity,sizeof m.identity,"%s / %s",e->diesel?"DDE":"DME",e->name);
  if(!n57_visible(&m,N57_DRIVE)){printf("no Driving page: %s\n",e->name);continue;}
  m.page=N57_DRIVE;count=n57_drive_signals(&m,ids);assert(count);
  for(k=0;k<N57_SIGNALS;k++){
   const N57Definition *d=&n57_definition[k];
   if(m.available&N57_BIT(k))assert(!n57_sample(&m,k,d->min+(d->max-d->min)*0.55,1000,N57_DIAG));
  }
  if((m.available&N57_DRIVE_MASK)==N57_DRIVE_MASK){
   static const unsigned usual[]={N57_RPM,N57_BOOST,N57_POWER,N57_TORQUE,N57_OIL,N57_COOLANT};
   assert(count==6 && !memcmp(ids,usual,sizeof usual));
  }
  all=n57_needed(&m);
  for(k=0;k<count;k++)assert(m.available&N57_BIT(ids[k]) && (ids[k]>=N57_BOOST || all&N57_BIT(ids[k])));
  for(l=0;l<N57_OVERVIEW;l++){
   unsigned drawn=0;unsigned long h=2166136261UL;
   m.layout=l;n57_ui_update(ui,&m,1000);lv_refr_now(display);opaque();fits(ui->screen);
   for(k=0;k<N57_SIGNALS;k++)if(ui->values[k]){
    ++drawn;assert(m.available&N57_BIT(k) && strcmp(lv_label_get_text(ui->values[k]),"--"));
   }
   assert(drawn==count);
   for(k=0;k<width*height*4;k++)h=(h^pixels[k])*16777619UL&0xffffffffUL;
   hash[l]=h;
   /* Up/down must show something else (one signal alone: dial or bar). */
   if(l && count>1)assert(hash[l]!=hash[l-1]);
   if(!l && count<=1)assert(ui->gauge[0]);
   if(!strcmp(e->name,"N62_TUE2") || !strcmp(e->name,"D50M47A") || !strcmp(e->name,"MSS60") || !strcmp(e->name,"ME9K_NG4") || !strcmp(e->name,"MSD85")){
    snprintf(name,sizeof name,"out/preview/partial-%s-%u-%u.ppm",e->name,l,width);image(name);
   }
  }
  for(l=N57_GSERIES;l<N57_GFORCE+1u;l++){ /* Sport also with a gearbox to read */
   unsigned lang,was=n57_language;
   m.layout=l<N57_SPORT?l:N57_SPORT;memset(&m.gear,0,sizeof m.gear);
   if(l==N57_GFORCE){m.gear.known=m.gear.sport=m.gear.has_oil=1;m.gear.place='D';m.gear.gear=6;m.gear.mode=N57_GEAR_M;m.gear.converter=2;m.gear.oil=104;m.gear.stamp=1000;}
   for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){
    n57_language=lang;m.spanish=lang==N57_LANG_ES;m.screens_serial++;n57_ui_update(ui,&m,1000);lv_refr_now(display);opaque();fits(ui->screen);
    if(i%9==0 || lang==N57_LANG_EN){snprintf(name,sizeof name,"out/preview/%s-%u-%s-%u-%u.ppm",l==N57_GSERIES?"gs":l==N57_SPORT?"race":"gear",i,"l",lang,width);image(name);}
   }
   n57_language=was;m.spanish=0;
   assert((ui->gear_label!=NULL)==(l==N57_GFORCE));
  }
  if(i%9==0){ /* The Gearbox page and its card. */
   unsigned lang,was=n57_language,v;
   m.gear.known=m.gear.has_oil=1;m.gear.place='D';m.gear.gear=5;m.gear.converter=1;m.gear.oil=131;m.gear.stamp=1000;m.gear.turbine=5344;m.gear.engine=5504;
   for(v=1;v<9;v++)m.book.ms[v]=v*v*(v<7 || i%2?31000u:0u);
   m.book.changes=128;m.book.has_oil=1;m.book.oil=131;
   for(lang=N57_LANG_EN;lang<N57_LANGS;lang++)for(v=0;v<2;v++){
    n57_language=lang;m.spanish=lang==N57_LANG_ES;m.screens_serial++;m.page=N57_ENGINE;m.view_at=v==0?N57_VIEW_GEARBOX:N57_VIEW_TESTS;
    n57_ui_update(ui,&m,1000);lv_refr_now(display);opaque();fits(ui->screen);
    snprintf(name,sizeof name,"out/preview/%s-%u-l-%u-%u.ppm",v==0?"gearbox":"cards",i,lang,width);image(name);
    if(!v)assert(has_text(ui->screen,"160 rpm") && has_text(ui->screen,"128"));
   }
   n57_language=was;m.spanish=0;m.page=N57_DRIVE;m.view_at=0;memset(&m.book,0,sizeof m.book);
  }
  memset(&m.gear,0,sizeof m.gear);
  m.layout=N57_OVERVIEW;if(m.available&N57_BIT(N57_REGEN))n57_sample(&m,N57_REGEN,0,1000,N57_DIAG);
  m.layout=N57_OVERVIEW;n57_ui_update(ui,&m,1000);lv_refr_now(display);opaque();fits(ui->screen);
  {N57Overview o;N57Mask seen=0;unsigned id;n57_overview(&m,&o);all=n57_needed(&m);
   for(k=0;k<10;k++){id=k<6?o.box[k]:o.corner[k-6];if(id==N57_SIGNALS)continue;
    assert((m.available>>id&1u) && !(seen>>id&1u) && ui->values[id] && strcmp(lv_label_get_text(ui->values[id]),"--") && (id>=N57_BOOST && id<=N57_POWER?1:(int)(all>>id&1u)));seen|=N57_BIT(id);}}
  ++shown;
 }
 printf("driving: %u engines x %u layouts at %u\n",shown,(unsigned)N57_LAYOUTS,width);assert(shown>=80);
}
/* Pages of the screens file: every widget at usual and smallest sizes. */
static void user_pages(lv_disp_t *display){
 static const char text[]=
  "LIVESCREENS 1\n"
  "page \"Track\"\ngauge rpm 0 0 4 5 min=0 max=5000 z1=3500 z2=4500\ngauge boost 4 0 4 5\nnumber oil 8 0 2 2 color=ff5a5a\n"
  "number coolant 10 0 2 2\nbar power 8 2 4 2\ntext \"My car\" 8 4 4 1\nshift rpm 0 5 12 1 max=5000\n"
  "page \"Trace\"\nchart rpm,boost,oil 0 0 8 6\nnumber torque 8 0 4 3\nbar rail 8 3 4 3 min=0 max=2000\n"
  "page \"Small\"\ngauge coolant 0 0 3 3\ngauge oil 3 0 3 3\nnumber iat 6 0 2 1\nbar maf 8 0 2 1\nshift rpm 6 1 3 1\ntext \"A\" 10 0 1 1\n"
  "chart coolant 6 2 4 2\nnumber regen 0 3 2 1\nnumber power 2 3 2 1\nnumber baro 4 3 2 1\n"
  "stock engine\n";
 static N57Screens s;static N57Model m;static N57Ui ui;unsigned line=0,i,j,step;char name[128];int rc;
 rc=n57_screens_parse(text,sizeof text-1,&s,&line);if(rc)printf("line %u: %s\n",line,n57_screens_error(rc));
 assert(!rc && s.pages==4);
 assert(!n57_ui_init(&ui,(int)width,(int)height));
 n57_init(&m,1);strcpy(m.identity,"DDE / D73N57B0 N57");m.screens=&s;m.page=N57_PAGES;
 for(i=0;i<150;i++){n57_demo(&m,i*1000u);n57_tick(&m,i*1000u);n57_ui_update(&ui,&m,i*1000u);}
 for(i=0;i<3;i++){
  m.page=N57_PAGES+i;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
  snprintf(name,sizeof name,"out/preview/user-%u-%u.ppm",i,width);image(name);
  fits(ui.screen);
  assert(ui.user==&s.page[i] && has_text(ui.screen,"--")==0);
  for(j=0;j<s.page[i].count;j++)if(ui.widget[j].value){
   lv_point_t size;lv_obj_t *o=ui.widget[j].value;
   lv_txt_get_size(&size,lv_label_get_text(o),lv_obj_get_style_text_font(o,0),0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   assert(size.x<=lv_obj_get_width(o));
  }
 }
 m.page=N57_PAGES;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
 assert(ui.widget[0].needle->opa==LV_OPA_COVER && ui.widget[6].lit);
 sent=presents=0; /* nothing new, nothing painted */
 for(i=0;i<20;i++){n57_ui_update(&ui,&m,149000);lv_refr_now(display);}
 assert(!presents && !sent);
 /* A value that is late: -- . A value of another engine: the box says so, at every size and in every language. */
 m.demo=0;n57_available(&m,N57_BIT(N57_OIL));n57_ui_update(&ui,&m,900000);lv_refr_now(display);
 assert(!ui.widget[0].value && !ui.widget[0].gauge && !ui.widget[6].segments);
 assert(!strcmp(lv_label_get_text(ui.widget[2].value),"--"));
 {unsigned was=n57_language,spanish=m.spanish,language;
  for(language=0;language<9;language++){
   n57_language=language<2?N57_LANG_EN:N57_LANG_DE+language-2;m.spanish=language==1;
   for(i=0;i<3;i++){
    m.page=N57_PAGES+i;m.screens_serial++;n57_ui_update(&ui,&m,900000);lv_refr_now(display);
    fits(ui.screen);
    snprintf(name,sizeof name,"out/preview/user-missing-%u-%u-%u.ppm",language,i,width);image(name);
   }
  }
  n57_language=was;m.spanish=spanish;
 }
 m.page=N57_PAGES;n57_ui_update(&ui,&m,900000);
 /* The usual pages come back, also from a page of the user. */
 for(step=0;step<3;step++){
  m.screens=step&1?&s:NULL;m.screens_serial++;m.page=step&1?N57_PAGES+1:N57_ENGINE;
  n57_ui_update(&ui,&m,149000);lv_refr_now(display);assert((ui.user!=NULL)==(step&1));
 }
 n57_ui_finish(&ui);
}
LV_FONT_DECLARE(n57_text_28)
int main(int argc,char **argv){
 lv_disp_draw_buf_t buffer;lv_disp_drv_t drv;lv_disp_t *display;lv_color_t *draw;
 N57Ui ui;N57Model m;unsigned i,page;char name[128];
 static const char *names[]={"drive","engine","dpf","charts","settings","faults-first"};
 assert(!strcmp(cicfw_lvgl_contract(),CICFW_LVGL_CONTRACT));
 width=argc>1?(unsigned)atoi(argv[1]):1280;height=480;
 pixels=calloc(width*height,4);draw=(lv_color_t *)pixels;assert(pixels);
 {extern char fake_folder[3][400];snprintf(fake_folder[CFW_ASSET],400,"out/assets");}
 lv_init();lv_disp_draw_buf_init(&buffer,draw,NULL,width*height);
 lv_disp_drv_init(&drv);drv.hor_res=(lv_coord_t)width;drv.ver_res=(lv_coord_t)height;
 drv.flush_cb=flush;drv.draw_buf=&buffer;drv.direct_mode=1;display=lv_disp_drv_register(&drv);assert(display);
 assert(n57_ui_init(&ui,(int)width,(int)height)==0);
 n57_init(&m,1);strcpy(m.identity,"DDE / D73N57B0 N57");for(i=0;i<150;i++){n57_demo(&m,i*1000u);n57_tick(&m,i*1000u);}
 for(page=0;page<N57_PAGES;page++){
  m.page=page;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
  assert(!strncmp(lv_label_get_text(ui.status),"DEMO",4) && lv_obj_has_flag(ui.status,LV_OBJ_FLAG_HIDDEN));assert(presents);
  if(page==N57_DRIVE)assert(ui.sport && ui.dial_at[0]>0 && ui.dial_peak[1]>0);
  if(page==N57_CHARTS){
   unsigned x,y,series_pixels=0;
   assert(lv_obj_get_width(ui.chart)>500 && lv_obj_get_height(ui.chart)>100);
   for(y=140;y<400;y++)for(x=30;x<width-30;x++){
    const unsigned char *p=pixels+(y*width+x)*4;
    if((p[2]==0xff && p[1]==0x5a && p[0]==0x3c) ||
       (p[2]==0x5f && p[1]==0xc8 && p[0]==0xf5))++series_pixels;
   }
   assert(series_pixels>100);
  }
  for(i=0;i<N57_SIGNALS;i++)if(ui.values[i]){
   lv_point_t size;lv_obj_t *o=ui.values[i];
   lv_txt_get_size(&size,lv_label_get_text(o),lv_obj_get_style_text_font(o,0),
     lv_obj_get_style_text_letter_space(o,0),lv_obj_get_style_text_line_space(o,0),LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   assert(size.x<=lv_obj_get_width(o));
  }
  snprintf(name,sizeof name,"out/preview/%s-%u.ppm",names[page],width);image(name);
 }
 {/* Driving presentations */
  static const char *lname[]={"gauges","digital","bars"};unsigned l;
  m.page=N57_DRIVE;
  for(l=0;l<N57_OVERVIEW;l++){
   m.layout=l;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
   assert(ui.values[N57_RPM] && ui.values[N57_BOOST] && ui.values[N57_POWER]);
   assert(l==0?ui.gauge[0]!=NULL:l==2?ui.slants==4:ui.seg_count>0);
   snprintf(name,sizeof name,"out/preview/drive-%s-%u.ppm",lname[l],width);image(name);
  }
  m.layout=0;assert(n57_key(&m,10,1,1)==N57_CMD_NONE && m.layout==1 && m.page==N57_DRIVE);
  n57_key(&m,9,1,1);n57_key(&m,9,1,1);assert(m.layout==N57_GFORCE);n57_key(&m,9,1,1);assert(m.layout==N57_SPORT);m.layout=0;
  for(l=N57_GSERIES;l<N57_GFORCE;l++){m.layout=l;n57_ui_update(&ui,&m,149000);lv_refr_now(display);assert(l==N57_SPORT?ui.sport && ui.gear_label!=NULL:ui.wings);
   snprintf(name,sizeof name,"out/preview/drive-%s-%u.ppm",l==N57_SPORT?"sport":"gseries",width);image(name);}
  m.layout=0;
 }
 {/* Oil pressure in the middle of G series and Sport, only once there has been some. */
  unsigned l,lang,was=n57_language;N57Gear gear=m.gear;
  m.available|=N57_BIT(N57_OIL_BAR);m.peak_valid[N57_OIL_BAR]=0;n57_sample(&m,N57_OIL_BAR,0,149000,N57_DEMO);m.page=N57_DRIVE;
  for(l=N57_GSERIES;l<N57_GFORCE;l++){m.layout=l;n57_ui_update(&ui,&m,149000);assert(!ui.values[N57_OIL_BAR] && ui.values[N57_RPM] && ui.values[N57_BOOST] && ui.gauge_id[0]==N57_POWER && ui.gauge_id[1]==N57_TORQUE);if(l==N57_GSERIES){char max[24];snprintf(max,sizeof max,"max %.0f",m.peaks[N57_TORQUE]);assert(m.peak_valid[N57_TORQUE] && !strcmp(lv_label_get_text(ui.peak[1]),max) && !strncmp(lv_label_get_text(ui.peak[0]),"max ",4) && ui.dial_peak[1]<0);}}
  n57_sample(&m,N57_OIL_BAR,3.4,149000,N57_DEMO);
  for(l=N57_GSERIES;l<N57_GFORCE+1u;l++)for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){
   m.layout=l<N57_SPORT?l:N57_SPORT;if(l==N57_GFORCE)memset(&m.gear,0,sizeof m.gear);
   n57_language=lang;m.spanish=lang==N57_LANG_ES;n57_ui_update(&ui,&m,149000);lv_refr_now(display);opaque();fits(ui.screen);
   assert(has_text(ui.screen,"3.4") && !has_part(ui.screen,"..."));
   snprintf(name,sizeof name,"out/preview/oil-%u-%u-%u.ppm",l,lang,width);image(name);
  }
  n57_language=was;m.spanish=0;m.gear=gear;m.layout=0;m.available&=~N57_BIT(N57_OIL_BAR);m.peak_valid[N57_OIL_BAR]=0;
 }
 engines_drive(display,&ui);
 {/* Petrol: the DPF slot becomes the petrol page */
  N57Model g;n57_init(&g,1);strcpy(g.identity,"DME / MSD80 N53/N54");
  for(i=0;i<20;i++){n57_demo(&g,i*1000u);n57_tick(&g,i*1000u);}
  n57_available(&g,N57_RANGE(N57_RPM,N57_RAIL_TARGET)|N57_BIT(N57_IAT)|N57_BIT(N57_MAF)|N57_PETROL_MASK);
  g.page=N57_DPF;assert(n57_visible(&g,N57_DPF));n57_ui_update(&ui,&g,19000);lv_refr_now(display);
  assert(has_text(ui.screen,"PETROL") && has_text(ui.screen,"LAMBDA BANK 1") && ui.values[N57_WASTEGATE]);
  snprintf(name,sizeof name,"out/preview/petrol-page-%u.ppm",width);image(name);
 }
 /* No page of faults; Settings tells which ECU answers, and the page comes back after it was lost. */
 m.page=N57_SETTINGS;m.selected=7;n57_ui_update(&ui,&m,149000);assert(!has_text(ui.screen,"DIAGNOSTICS") && !has_text(ui.screen,"DIAGNOSIS"));
 assert(has_text(ui.screen,"Primary: DDE / D73N57B0 N57"));
 {N57Mask mask=m.available;
  m.page=N57_ENGINE;n57_available(&m,0);assert(m.page==N57_SETTINGS);n57_available(&m,mask);assert(m.page==N57_DRIVE);
  m.page=N57_ENGINE;n57_available(&m,0);n57_key(&m,13,1,1);n57_available(&m,mask);assert(m.page==N57_FAULTS);
  m.selected=0;strcpy(m.status,"ECU identificada / valores de solo lectura");}
 m.page=N57_DPF;n57_sample(&m,N57_REGEN,1,149000,N57_DEMO);
 n57_ui_update(&ui,&m,149000);lv_refr_now(display);assert(has_text(ui.screen,"Active"));
 m.spanish=1;n57_ui_update(&ui,&m,149000);assert(has_text(ui.screen,"Activa"));
 snprintf(name,sizeof name,"out/preview/dpf-active-%u.ppm",width);image(name);
 n57_sample(&m,N57_REGEN,0,149000,N57_DEMO);n57_ui_update(&ui,&m,149000);
 assert(has_text(ui.screen,"Inactiva"));
 {/* US units: dials, limits and the settings page. */
  unsigned l;m.spanish=0;m.units=N57_UNITS_US;m.power=N57_POWER_HP;m.limits[1]=120;
  n57_sample(&m,N57_RPM,2600,149000,N57_DEMO);n57_sample(&m,N57_MAP,2300,149000,N57_DEMO);n57_sample(&m,N57_BARO,1000,149000,N57_DEMO);
  n57_sample(&m,N57_OIL,100,149000,N57_DEMO);n57_sample(&m,N57_COOLANT,90,149000,N57_DEMO);n57_sample(&m,N57_TORQUE,400,149000,N57_DEMO);n57_derive(&m,149000);
  m.page=N57_DRIVE;
  for(l=0;l<N57_LAYOUTS;l++){m.layout=l;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
   if(!l)assert(has_text(ui.screen,"18.9 psi") && has_text(ui.screen,"lb-ft") && ui.dial_max[1]==440);
   snprintf(name,sizeof name,"out/preview/us-%u-%u.ppm",l,width);image(name);}
  m.layout=0;m.page=N57_SETTINGS;m.selected=5;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
  assert(has_part(ui.screen,"248.0 \xc2\xb0""F"));m.selected=15;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
  assert(has_text(ui.screen,"Units") && has_text(ui.screen,"\xc2\xb0""F, psi, mi") && has_text(ui.screen,"hp"));m.selected=5;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
  snprintf(name,sizeof name,"out/preview/us-settings-%u.ppm",width);image(name);
  m.units=0;m.power=N57_POWER_CV;m.limits[1]=0;
 }
 m.spanish=0;strcpy(m.identity,"DME / MSD80 N53/N54");
 n57_available(&m,N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT)|N57_BIT(N57_OIL)|N57_BIT(N57_MAP)|
    N57_BIT(N57_BARO)|N57_BIT(N57_TORQUE)|N57_BIT(N57_BOOST_TARGET)|N57_BIT(N57_RAIL)|
    N57_BIT(N57_IAT)|N57_BIT(N57_MAF));
 n57_sample(&m,N57_RAIL,132,149000,N57_DEMO);
 m.page=N57_ENGINE;n57_ui_update(&ui,&m,149000);lv_refr_now(display);
 assert(!has_text(ui.screen,"DPF") && !ui.values[N57_CORR1]);
 snprintf(name,sizeof name,"out/preview/petrol-%u.ppm",width);image(name);
 n57_init(&m,0);m.spanish=1;n57_sample(&m,N57_RPM,3000,0,N57_DIAG);n57_sample(&m,N57_TORQUE,200,0,N57_DIAG); /* the Sport dials show power and torque */
 n57_ui_update(&ui,&m,0);lv_refr_now(display);assert(has_text(ui.screen,"3000"));
 assert(ui.dial_at[1]>=0);
 n57_ui_update(&ui,&m,3u*n57_definition[N57_RPM].ttl);lv_refr_now(display);assert(has_text(ui.screen,"--"));
 assert(ui.dial_at[1]<0);
 snprintf(name,sizeof name,"out/preview/missing-%u.ppm",width);image(name);
 n57_available(&m,N57_BIT(N57_RPM)|N57_BIT(N57_IAT));
 n57_ui_update(&ui,&m,0);assert(!has_text(ui.screen,"DPF"));
 assert(ui.values[N57_RPM] && !ui.values[N57_BOOST]);
 m.page=N57_ENGINE;n57_ui_update(&ui,&m,0);
 assert(ui.values[N57_IAT] && !ui.values[N57_CORR6]);
 m.page=N57_CHARTS;n57_available(&m,N57_BIT(N57_RPM));
 n57_ui_update(&ui,&m,0);assert(ui.series[0] && !ui.series[1] && !ui.series[2]);
 {/* Idle screens send nothing; a changed value sends only its own area. */
  N57Ui quiet;unsigned known;
  for(known=0;known<2;known++){
   assert(n57_ui_init(&quiet,(int)width,(int)height)==0);
   n57_init(&m,0);n57_available(&m,known?N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT)|N57_BIT(N57_OIL):0);
   if(known){m.page=N57_DRIVE;n57_sample(&m,N57_RPM,2400,1000,N57_DIAG);} /* the first value shows the needle: whole dial */
   n57_ui_update(&quiet,&m,1000);lv_refr_now(display);sent=presents=0;
   for(i=0;i<20;i++){n57_ui_update(&quiet,&m,1000+i*33u);lv_refr_now(display);}
   assert(!presents && !sent);
   if(known)n57_sample(&m,N57_RPM,2500,2000,N57_DIAG);else strcpy(m.status,"Identificando ECU / FA");
   n57_ui_update(&quiet,&m,2000);lv_refr_now(display);
   assert(presents==1 && sent && sent<(unsigned long)width*height/8);
   n57_ui_finish(&quiet);
  }
 }
 {/* As the renderer starts: a new screen with no ECU identified yet, then identified and lost again. */
  N57Ui fresh;unsigned es,stage,l;
  static const N57Mask masks[]={0,N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT),0};
  for(es=0;es<2;es++)for(page=0;page<N57_PAGES;page++){
   assert(n57_ui_init(&fresh,(int)width,(int)height)==0);
   n57_init(&m,0);n57_available(&m,0);m.spanish=es;
   if(page)m.page=page;             /* page 0: whatever page the model starts on */
   strcpy(m.status,"Identificando ECU");
   for(stage=0;stage<3;stage++)for(l=0;l<N57_LAYOUTS;l++){
    n57_available(&m,masks[stage]);m.layout=l;if(page)m.page=page;
    n57_ui_update(&fresh,&m,1000);lv_refr_now(display);
    assert(fresh.status && lv_obj_get_screen(fresh.status)==fresh.screen);
    assert(has_text(fresh.screen,es?"Identificando ECU":"Identifying ECU"));
   }
   if(!page && es==0){snprintf(name,sizeof name,"out/preview/start-%u.ppm",width);image(name);}
   n57_ui_finish(&fresh);
  }
 }
 { static N57Ui pu;static N57Model p;char name[96];unsigned k;
  for(k=0;k<2;k++){
   n57_init(&p,1);p.power=N57_POWER_HP;n57_demo(&p,1000);n57_tick(&p,1000);
   n57_sample(&p,N57_OIL,k?96:46,1000,N57_DEMO);p.page=N57_DRIVE;
   assert(!n57_ui_init(&pu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
   n57_ui_update(&pu,&p,1000);lv_refr_now(display);
   assert(pu.sport && !has_text(pu.screen,"OIL COLD"));
   assert(!strncmp(lv_label_get_text(pu.peak[0]),"max ",4) && !strncmp(lv_label_get_text(pu.peak[1]),"max ",4));
   snprintf(name,sizeof name,"out/preview/cold-%u-%u.ppm",k,width);image(name);
   memset(p.peak_valid,0,sizeof p.peak_valid);n57_ui_update(&pu,&p,1000);
   assert(!*lv_label_get_text(pu.peak[0])); /* reset from Settings */
   n57_ui_finish(&pu);
  }
 }
 { static N57Ui mu;static N57Model mm;char name[96];unsigned ids[N57_PAGE_SLOTS],n,first,second,i;
#define KEY(k) n57_key(&mm,k,1,1)
#define SHOT(what) do{n57_ui_update(&mu,&mm,1000);lv_obj_update_layout(mu.screen);lv_refr_now(display);snprintf(name,sizeof name,"out/preview/%s-%u.ppm",what,width);image(name);}while(0)
  n57_init(&mm,1);mm.power=N57_POWER_HP;n57_demo(&mm,1000);n57_tick(&mm,1000);mm.page=N57_ENGINE;
  assert(!n57_ui_init(&mu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  n=n57_page_signals(&mm,N57_ENGINE,ids);first=ids[0];second=ids[1];SHOT("monitor");
  KEY(8);assert(mm.edit && mm.arr_shown==n && mm.edit_at==2);
  KEY(8);KEY(10);assert(mm.arr[0]==second && mm.arr[1]==first);SHOT("monitor-editing"); /* move */
  for(i=0;i<N57_SIGNALS && mm.edit_at-2<mm.arr_shown;i++)KEY(10);
  assert(mm.arr_shown==n-1 && mm.arr[n-1]==first); /* past the last shown one: hidden */
  KEY(8);assert(!mm.edit_held);assert(KEY(2)==N57_CMD_MONITOR && !mm.edit && mm.mon_count==n-1);
  assert(n57_page_signals(&mm,N57_ENGINE,ids)==n-1 && ids[0]==second);
  assert(!(n57_needed(&mm)&N57_BIT(first)) || first==N57_MAP); /* a hidden value is not read */
  SHOT("monitor-changed");
  KEY(8);assert(mm.edit);KEY(9);assert(mm.edit_at==1);KEY(8);assert(mm.arr_shown==n && mm.arr[0]==first);
  KEY(9);KEY(8);assert(!mm.edit);
  KEY(10);KEY(10);KEY(8);assert(mm.detail);KEY(2);assert(!mm.detail); /* a card still opens its chart */
  KEY(13);assert(mm.page!=N57_ENGINE);                        /* and turning still changes tab */
  n57_ui_finish(&mu);
#undef KEY
#undef SHOT
 }
 { /* The Bars layout; cold oil is blue up to 74 degrees on every page that shows it. */
  static N57Ui bu;static N57Model b;char name[96];unsigned k,t;
#define PUT(id,v,at) n57_sample(&b,id,v,at,N57_DEMO)
#define BLUE() (lv_obj_get_style_text_color(bu.values[N57_OIL],0).full==lv_color_hex(0x3da5ff).full)
  n57_init(&b,1);b.power=N57_POWER_HP;n57_demo(&b,1000);n57_tick(&b,1000);b.page=N57_DRIVE;
  assert(!n57_ui_init(&bu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  for(k=0;k<2;k++){
   b.layout=2;PUT(N57_TORQUE,k?545:410,1000);PUT(N57_TORQUE,k?520:235,1000);PUT(N57_POWER,k?205:150,1000);PUT(N57_POWER,k?190:52,1000);
   PUT(N57_BOOST,k?2.05:.63,1000);PUT(N57_OIL,k?101:46,1000);PUT(N57_RPM,k?3150:2147,1000);PUT(N57_COOLANT,k?90:71,1000);
   n57_ui_update(&bu,&b,1000);n57_ui_update(&bu,&b,2000);lv_refr_now(display);assert(bu.slants==4 && bu.slant[0].id==N57_TORQUE && bu.slant[3].id==N57_OIL);
   snprintf(name,sizeof name,"out/preview/bars-%u-%u.ppm",k,width);image(name);
  }
  assert(!strcmp(lv_label_get_text(bu.peak[1]),"max 545"));
  /* The marker glides, and ends where a fresh drawing puts it. */
  PUT(N57_TORQUE,520,2100);n57_ui_update(&bu,&b,2100);
  k=(unsigned)bu.slant[0].pos;PUT(N57_TORQUE,200,2200); /* 100 ms after the one before: 120 ms to get there */
  for(t=0;t<=6;t++){
   unsigned last=k;n57_ui_update(&bu,&b,2200+t*20);lv_refr_now(display);k=(unsigned)bu.slant[0].pos;
   if(t)assert(k-last>=166 && k-last<=169); /* the same step every frame: 1007 eighths in six */
  }
  assert(k==(unsigned)((1-200.0/600)*236*8+.5));
  PUT(N57_TORQUE,-30,2700);n57_ui_update(&bu,&b,2700);n57_ui_update(&bu,&b,3400);assert(bu.slant[0].pos==236*8 && !strcmp(lv_label_get_text(bu.values[N57_TORQUE]),"0"));
  PUT(N57_BOOST,-.08,3400);PUT(N57_POWER,-5,3400);n57_ui_update(&bu,&b,3400);n57_ui_update(&bu,&b,4000);
  assert(!strcmp(lv_label_get_text(bu.values[N57_BOOST]),"0.00") && !strcmp(lv_label_get_text(bu.values[N57_POWER]),"0") && bu.slant[2].pos==236*8);
  {unsigned char *kept=malloc((size_t)width*height*4);assert(kept);lv_refr_now(display);memcpy(kept,pixels,(size_t)width*height*4);
   lv_obj_invalidate(bu.screen);lv_refr_now(display);assert(!memcmp(kept,pixels,(size_t)width*height*4));free(kept);}
  for(k=0;k<N57_LAYOUTS;k++){
   b.layout=k;PUT(N57_OIL,74,3400);n57_ui_update(&bu,&b,3400);if(!bu.values[N57_OIL])continue;
   assert(BLUE());PUT(N57_OIL,75,3400);n57_ui_update(&bu,&b,3400);assert(!BLUE());
   if(k==2)assert(!bu.slant[3].cold);
  }
  b.page=N57_ENGINE;b.mon[0]=N57_OIL;b.mon[1]=N57_RAIL;b.mon_count=2;PUT(N57_OIL,60,3400);n57_ui_update(&bu,&b,3400);assert(BLUE());
  n57_ui_finish(&bu);
#undef PUT
#undef BLUE
 }
 { /* The acceleration times, the history of the filter and the settings that scroll. */
  static N57Ui xu;static N57Model x;static N57Dpf d;static N57Timer t;char name[96];unsigned l,k;uint32_t at=1000;
  static const N57Regen regens[]={{1798300000u,412,14,28.5f,4.1f,N57_REGEN_DONE},{1797900000u,188,6,27.0f,19.2f,N57_REGEN_STOPPED},
   {1797500000u,455,13,29.1f,3.8f,N57_REGEN_DONE},{0,390,-1,-1,-1,N57_REGEN_UNSEEN}};
#define SHOT(what) do{n57_ui_update(&xu,&x,at);lv_obj_update_layout(xu.screen);lv_refr_now(display);opaque();fits(xu.screen);snprintf(name,sizeof name,"out/preview/%s-%u.ppm",what,width);image(name);}while(0)
  n57_init(&x,1);x.power=N57_POWER_HP;n57_demo(&x,1000);n57_tick(&x,1000);strcpy(x.identity,"DDE / D73N57B0 N57");
  x.dpf=&d;x.timer=&t;n57_dpf_clear(&d);
  assert(!n57_ui_init(&xu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  x.page=N57_DPF;SHOT("dpf-chip");assert(has_text(xu.screen,"History"));
  n57_key(&x,8,1,1);assert(x.dpf_view);SHOT("dpf-history-empty");
  n57_key(&x,2,1,1);assert(!x.dpf_view && x.page==N57_DPF);
  memcpy(d.regen,regens,sizeof regens);d.count=4;d.km=212;d.soots=5;d.serial++;
  for(k=0;k<5;k++)d.soot[k]=(float)(21-3*k);
  n57_key(&x,8,1,1);SHOT("dpf-history");assert(has_text(xu.screen,"Interrupted"));
  n57_key(&x,2,1,1);n57_key(&x,10,1,1);assert(x.dpf_at==1);n57_key(&x,10,1,1);assert(x.dpf_at==2);SHOT("dpf-selected");
  n57_key(&x,8,1,1);assert(x.detail);n57_key(&x,2,1,1);assert(!x.detail && x.page==N57_DPF);
  /* The Tests page and the times behind it. */
#define PRESS(k) n57_key(&x,k,1,1)
#define GO(from,to) do{for(l=1;l<=80;l++){double v=from+((to)-(from))*l/80.0;n57_timer_feed(&t,v,at+l*250u);if(l==52){at+=l*250u;SHOT("times-run");at-=l*250u;}}at+=80u*250u;}while(0)
  x.page=N57_ENGINE;x.mon_at=1;assert(PRESS(8)==N57_CMD_NONE && x.view_at==N57_VIEW_TESTS && !x.view_button);SHOT("tests-empty");
  assert(PRESS(8)==N57_CMD_NONE && x.view_at==N57_VIEW_TIMES);SHOT("times-none");assert(has_text(xu.screen,"No speed from the car yet") && has_text(xu.screen,"No runs yet"));
  n57_timer_feed(&t,0,at);SHOT("times-ready");assert(has_text(xu.screen,"Ready: drive off") && has_text(xu.screen,"Starts by itself at 100 km/h"));
  GO(0.0,220.0);SHOT("times-first");assert(t.run[0].count==1 && t.run[1].count==1 && has_text(xu.screen,"For a new run, slow down below 100 km/h"));
  at+=5000;n57_timer_feed(&t,0,at);GO(0.0,230.0);assert(t.run[0].count==2 && t.run[1].count==2);
  at+=5000;n57_timer_feed(&t,0,at);
  for(l=1;l<=10;l++)n57_timer_feed(&t,11.8*l,at+l*500u);
  at+=5000;SHOT("times-second");n57_timer_pause(&t);assert(!t.run[1].running);
  {static const float a[]={6.2f,6.3f,6.5f,6.6f,6.8f},b[]={19.4f,19.9f,20.3f,21.0f},c[]={2.9f,6.4f,10.4f,14.7f,19.4f};
   memcpy(t.run[0].best,a,sizeof a);t.run[0].count=5;t.run[0].last=6.5f;memcpy(t.run[1].best,b,sizeof b);t.run[1].count=4;t.run[1].last=20.3f;
   memcpy(t.run[1].best_split,c,sizeof c);t.serial++;}
  at+=1000;x.place.speed=0;x.place.speed_known=1;x.place.speed_stamp=at;n57_timer_feed(&t,0,at);t.every=500;SHOT("times");
  assert(has_text(xu.screen,"6.2") && has_text(xu.screen,"19.4") && has_text(xu.screen,"0 km/h"));
  x.book.has_oil=1;x.book.changes=42;x.book.oil=88;
  assert(PRESS(8)==N57_CMD_NONE && x.view_at==N57_VIEW_TESTS);SHOT("tests");assert(has_text(xu.screen,"Gearbox") && has_text(xu.screen,"42"));PRESS(8);
  n57_timer_feed(&t,96,at+=1000);
  for(l=1;l<=8;l++){n57_timer_feed(&t,96+7.6*l,at+=1000);x.place.speed_stamp=at;}
  assert(n57_timer_running(&t)==N57_RUN_ROLLING && t.run[1].passed==2);at+=400;n57_sample(&x,N57_RPM,3640,at,N57_DEMO);SHOT("times-running");assert(has_part(xu.screen," of your best") && has_text(xu.screen,"SPLITS"));
  n57_language=N57_LANG_DE;t.serial++;SHOT("times-running-de");n57_language=N57_LANG_EN;
  n57_timer_pause(&t);PRESS(10);PRESS(8);assert(x.times_armed);SHOT("times-clear");
  assert(PRESS(8)==N57_CMD_TIMES && !x.times_armed);
  /* Miles: other speeds, and the history counts miles. */
  x.units=N57_UNITS_US;n57_timer_mode(&t,1);n57_timer_feed(&t,0,at);
  for(l=1;l<=16;l++)n57_timer_feed(&t,7.5*l,at+l*500u);
  at+=8000u;SHOT("times-running-mph");assert(has_text(xu.screen,"60-130 MPH") && has_text(xu.screen,"75 mph") && t.run[0].count==1 && t.run[0].best[0]>6.3f && t.run[0].best[0]<6.6f);
  n57_timer_pause(&t);SHOT("times-mph");assert(has_text(xu.screen,"0-60 MPH"));
  x.view_at=0;x.page=N57_DPF;x.dpf_at=0;n57_key(&x,8,1,1);SHOT("dpf-history-us");assert(has_text(xu.screen,"224 mi") && has_text(xu.screen,"256 mi") && !has_part(xu.screen," km"));
  n57_key(&x,2,1,1);x.units=0;n57_timer_mode(&t,0);
#undef PRESS
#undef GO
  x.page=N57_SETTINGS;x.selected=0;SHOT("settings-top");
  for(k=0;k<N57_SETTINGS_ITEMS;k++)n57_key(&x,10,1,1);
  x.selected=14;SHOT("settings-end");assert(has_text(xu.screen,"Engine oil warm"));x.selected=4;n57_ui_update(&xu,&x,at);assert(has_part(xu.screen,"Usual (109 °C)"));x.selected=14;
  k=x.popups;n57_key(&x,8,1,1);assert(x.popups==(k^N57_POP_WARM));
  x.spanish=0;n57_language=N57_LANG_DE;x.selected=14;SHOT("settings-de");
  x.page=N57_DPF;x.dpf_at=0;n57_key(&x,8,1,1);SHOT("dpf-history-de");n57_key(&x,2,1,1);
  n57_language=N57_LANG_FR;x.page=N57_DPF;SHOT("dpf-chip-fr");
  n57_language=N57_LANG_IT;x.page=N57_SETTINGS;SHOT("settings-it");
  n57_demo(&x,at);n57_tick(&x,at);x.edit_serial++;
  n57_language=N57_LANG_RU;x.lang_choice=N57_LANG_RU;t.serial++;SHOT("settings-ru");assert(has_text(xu.screen,"Русский") && has_text(xu.screen,"Настройки"));
  x.page=N57_DRIVE;x.layout=0;SHOT("drive-ru");assert(has_text(xu.screen,"МОЩНОСТЬ"));
  x.power=N57_POWER_CV;SHOT("drive-ru-ps");assert(has_text(xu.screen,"л.с."));x.power=N57_POWER_HP;
  x.page=N57_DPF;SHOT("dpf-ru");x.page=N57_ENGINE;SHOT("monitor-ru");
  {static const struct{unsigned lang;const char *code,*own,*power;}more[]={{N57_LANG_NL,"nl","Nederlands","Vermogen"},{N57_LANG_PT,"pt","Português","Potência"},{N57_LANG_PL,"pl","Polski","Moc"},{N57_LANG_DE,"de","Deutsch","Leistung"}};
   char shot[32];
   for(k=0;k<4;k++){
    n57_language=x.lang_choice=more[k].lang;x.page=N57_SETTINGS;t.serial++;
    snprintf(shot,sizeof shot,"settings-%s",more[k].code);SHOT(shot);assert(has_text(xu.screen,more[k].own));
    x.page=N57_DRIVE;snprintf(shot,sizeof shot,"drive-%s",more[k].code);SHOT(shot);assert((n57_upper(name,more[k].power,sizeof name),has_text(xu.screen,name)));
   }}
  x.spanish=0;
  for(k=N57_LANG_EN;k<N57_LANGS;k++){
   char shot[32];
   n57_language=k;x.spanish=k==N57_LANG_ES;n57_demo(&x,at);n57_tick(&x,at);x.page=N57_ENGINE;x.view_at=N57_VIEW_TESTS;x.view_button=0;t.serial++;snprintf(shot,sizeof shot,"tests-%u",k);SHOT(shot);
   x.view_at=N57_VIEW_TIMES;n57_timer_feed(&t,0,at);snprintf(shot,sizeof shot,"times-%u",k);SHOT(shot);
   x.view_at=0;snprintf(shot,sizeof shot,"monitor-%u",k);SHOT(shot);
   x.page=N57_DRIVE;x.layout=N57_OVERVIEW;snprintf(shot,sizeof shot,"overview-%u",k);SHOT(shot);
   n57_sample(&x,N57_REGEN,1,at,N57_DEMO);x.edit_serial++;snprintf(shot,sizeof shot,"overview-regen-%u",k);SHOT(shot);n57_sample(&x,N57_REGEN,0,at,N57_DEMO);
   for(l=0;l<4;l++){x.tyre[l].bar=l==2?1.7f:2.4f;x.tyre[l].has=N57_TYRE_BAR;x.tyre[l].stamp=at;}
   x.edit_serial++;snprintf(shot,sizeof shot,"overview-tyre-%u",k);SHOT(shot);memset(x.tyre,0,sizeof x.tyre);
  }
  x.spanish=0;x.layout=0;
  x.lang_choice=0;x.page=N57_SETTINGS;
  n57_language=N57_LANG_EN;n57_ui_finish(&xu);
#undef SHOT
 }
 { /* The engine check and the pull recorder. */
  static N57Ui cu;static N57Model c;static N57Check ck;static N57Pull pl;char name[96];unsigned k,lang;uint32_t at=1000;
  static const unsigned looks[]={0,1u<<N57_ITEM_DPF,0,0};static const uint32_t when[]={1798300000u,1795900000u,1793500000u,1791100000u};
#define SHOT(what) do{n57_ui_update(&cu,&c,at);lv_obj_update_layout(cu.screen);lv_refr_now(display);opaque();fits(cu.screen);snprintf(name,sizeof name,"out/preview/%s-%u.ppm",what,width);image(name);}while(0)
#define PUT(id,v) assert(!n57_sample(&c,id,v,at,N57_DEMO))
  n57_init(&c,1);c.power=N57_POWER_HP;n57_demo(&c,1000);n57_tick(&c,1000);strcpy(c.identity,"DDE / D73N57B0 N57");
  c.check=&ck;c.pull=&pl;
  assert(!n57_ui_init(&cu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  c.page=N57_ENGINE;c.mon_at=1;SHOT("monitor-tests-button");assert(has_text(cu.screen,"Tests"));
  n57_key(&c,8,1,1);n57_key(&c,10,1,1);assert(c.view_at==N57_VIEW_TESTS && c.view_button==1);
  assert(n57_key(&c,8,1,1)==N57_CMD_NONE && c.view_at==N57_VIEW_CHECK);SHOT("engine-check-start");assert(has_text(cu.screen,"Press Run check at idle"));
  assert(n57_key(&c,8,1,1)==N57_CMD_CHECK);n57_check_start(&ck);
  at=2000;PUT(N57_RPM,750);PUT(N57_COOLANT,88);PUT(N57_PEDAL,0);PUT(N57_REGEN,0);PUT(N57_RAIL,795);PUT(N57_RAIL_TARGET,815);
  n57_check_feed(&ck,&c,20,at,0);SHOT("engine-check-wait");
  for(k=0;k<=110 && ck.state;k++){
   unsigned i;at=3000+k*200;
   PUT(N57_RPM,750);PUT(N57_COOLANT,88);PUT(N57_PEDAL,0);PUT(N57_REGEN,0);PUT(N57_RAIL,795);PUT(N57_RAIL_TARGET,815);
   PUT(N57_MAP,1012);PUT(N57_BOOST_TARGET,1030);PUT(N57_DPF_DIFF,34);PUT(N57_ASH,33);
   for(i=0;i<6;i++)PUT(N57_CORR1+i,((int)i-2)*0.12);
   n57_check_coolant(&ck,&c,at);n57_check_feed(&ck,&c,0,at,when[0]);
   if(k==40)SHOT("engine-check-running");
  }
  assert(ck.done && ck.verdict[N57_ITEM_DPF]==N57_LOOK);
  for(k=1;k<4;k++){ck.record[k].time=when[k];ck.record[k].look=looks[k];}ck.count=4;ck.serial++;
  SHOT("engine-check");assert(has_text(cu.screen,"Take a look") && has_text(cu.screen,"All good"));
  for(lang=N57_LANG_DE;lang<N57_LANGS;lang++){
   if(lang==N57_LANG_ES)continue;
   n57_language=lang;ck.serial++;snprintf(name,sizeof name,"engine-check-%u",lang);
   {char what[32];snprintf(what,sizeof what,"engine-check-%u",lang);SHOT(what);}
  }
  c.spanish=1;n57_language=N57_LANG_ES;ck.serial++;SHOT("engine-check-es");c.spanish=0;n57_language=N57_LANG_EN;
  c.units=N57_UNITS_US;ck.serial++;SHOT("engine-check-us");assert(has_part(cu.screen," psi, target ") && has_part(cu.screen,"190 \xc2\xb0""F") && !has_part(cu.screen,"hPa"));
  c.units=0;ck.serial++;
  n57_key(&c,10,1,1);n57_key(&c,8,1,1);assert(c.view_at==N57_VIEW_TESTS && c.view_button==1);SHOT("tests-checked");
  c.view_at=0;c.page=N57_CHARTS;for(k=0;k<150;k++){at=200000+k*1000;n57_demo(&c,at);n57_tick(&c,at);}
  SHOT("charts");assert(!has_text(cu.screen,"Pull recorder") && has_text(cu.screen,"Change lines"));
  n57_key(&c,8,1,1);assert(c.detail);n57_key(&c,2,1,1);assert(!c.detail);
  c.page=N57_ENGINE;c.view_at=N57_VIEW_TESTS;c.view_button=0;n57_key(&c,10,2,1);n57_key(&c,8,1,1);assert(c.view_at==N57_VIEW_PULL);SHOT("pull-start");assert(has_text(cu.screen,"Press Record, then accelerate hard"));
  assert(n57_key(&c,8,1,1)==N57_CMD_PULL);n57_pull_arm(&pl);SHOT("pull-armed");
  for(k=0;k<=50;k++){
   double s=k*0.2;at=400000+k*200;
   PUT(N57_PEDAL,100);PUT(N57_MAP,1050+1680*(1-exp(-(s>0.4?s-0.4:0)/1.5)));PUT(N57_BOOST_TARGET,1100+1700*(1-exp(-s/1.2)));
   PUT(N57_RAIL,430+1140*(1-exp(-(s>0.2?s-0.2:0))));PUT(N57_RAIL_TARGET,450+1150*(1-exp(-s/0.9)));
   PUT(N57_RPM,1600+260*s);PUT(N57_EGT,380+262*(1-exp(-s/3)));
   n57_pull_feed(&pl,&c,at);
   if(k==20)SHOT("pull-recording");
  }
  assert(pl.state==N57_PULL_DONE);SHOT("pull-recorder");
  c.units=N57_UNITS_US;pl.serial++;SHOT("pull-recorder-us");assert(has_part(cu.screen," psi") && !has_part(cu.screen,"hPa"));
  c.units=0;pl.serial++;
  n57_language=N57_LANG_DE;pl.serial++;SHOT("pull-recorder-de");n57_language=N57_LANG_FR;pl.serial++;SHOT("pull-recorder-fr");
  n57_language=N57_LANG_EN;
  n57_key(&c,2,1,1);assert(c.view_at==N57_VIEW_TESTS && c.view_button==2);SHOT("tests-all");
  n57_key(&c,10,2,1);SHOT("tests-back");n57_key(&c,8,1,1);assert(!c.view_at && c.page==N57_ENGINE && c.mon_at==1);
  n57_key(&c,8,1,1);n57_key(&c,13,1,1);assert(c.view_at==N57_VIEW_TESTS && c.view_button==1);n57_key(&c,2,1,1);n57_key(&c,13,1,1);assert(!c.view_at && c.page!=N57_ENGINE);
  n57_ui_finish(&cu);
#undef PUT
#undef SHOT
 }
{ /* The Overview layout: a diesel with and without tyre pressures, a regeneration, a petrol engine, few values. */
  static N57Ui ou;static N57Model o;char name[96];unsigned k;uint32_t at=20000;
#define SHOT(what) do{n57_ui_update(&ou,&o,at);lv_obj_update_layout(ou.screen);lv_refr_now(display);opaque();fits(ou.screen);snprintf(name,sizeof name,"out/preview/%s-%u.ppm",what,width);image(name);}while(0)
#define PUT(id,v) assert(!n57_sample(&o,id,v,at,N57_DEMO))
  n57_init(&o,1);n57_demo(&o,at);n57_tick(&o,at);strcpy(o.identity,"DDE / D73N57B0 N57");o.layout=N57_OVERVIEW;o.page=N57_DRIVE;
  assert(!n57_ui_init(&ou,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  PUT(N57_RPM,2147);PUT(N57_TORQUE,235);PUT(N57_OIL,96);PUT(N57_COOLANT,90);PUT(N57_SOOT,18);PUT(N57_RAIL,843);PUT(N57_REGEN,0);PUT(N57_REGEN_DISTANCE,246);PUT(N57_EGT,346);
  PUT(N57_IAT,35);PUT(N57_BATTERY,14.2);PUT(N57_MAP,1635);PUT(N57_BARO,1005);n57_derive(&o,at);
  o.place.speed=87;o.place.speed_known=1;o.place.speed_stamp=at;SHOT("overview");
  assert(has_text(ou.screen,"FUEL PRESSURE") && ou.values[N57_RAIL] && has_text(ou.screen,"CLEANED") && has_text(ou.screen,"km ago") && has_text(ou.screen,"87 km/h") && ou.values[N57_RPM]);
#define RED_IS(id,rgb) (lv_obj_get_style_text_color(ou.values[id],0).full==lv_color_hex(rgb).full)
  PUT(N57_REGEN,1);PUT(N57_SOOT,11);PUT(N57_EGT,604);SHOT("overview-regen");assert(has_text(ou.screen,"DPF cleaning: keep driving") && ou.values[N57_SOOT] && ou.puff[0] && RED_IS(N57_EGT,0xffc04d));
  {int y=lv_obj_get_style_y(ou.puff[0],0);n57_ui_update(&ou,&o,at+300);assert(lv_obj_get_style_y(ou.puff[0],0)!=y);}
  PUT(N57_REGEN,0);PUT(N57_SOOT,18);PUT(N57_EGT,346);PUT(N57_OIL,41);SHOT("overview-cold");assert(!ou.puff[0]);PUT(N57_OIL,96);
  PUT(N57_COOLANT,118);SHOT("overview-hot");assert(has_text(ou.screen,"Coolant too hot") && RED_IS(N57_COOLANT,0xff4040));
  PUT(N57_BATTERY,11.4);SHOT("overview-hot-more");assert(has_text(ou.screen,"Coolant too hot   +1"));PUT(N57_COOLANT,90);
  SHOT("overview-battery");assert(has_text(ou.screen,"Battery not charging"));PUT(N57_BATTERY,14.2);
  o.limits[1]=90;SHOT("overview-own-limit");assert(has_text(ou.screen,"Oil too hot") && lv_obj_has_flag(ou.status,LV_OBJ_FLAG_HIDDEN));o.limits[1]=0;
  {static const float bar[]={2.4f,2.4f,2.6f,2.6f},temp[]={24,24,26,25};
   for(k=0;k<4;k++){o.tyre[k].bar=bar[k];o.tyre[k].temp=temp[k];o.tyre[k].has=3;o.tyre[k].stamp=at;}}
  SHOT("overview-tyres");assert(has_text(ou.screen,"2.4 bar") && has_text(ou.screen,"25 \xc2\xb0""C") && !ou.values[N57_TORQUE]);
  o.tyre[2].bar=1.8f;SHOT("overview-tyre-low");assert(has_text(ou.screen,"Low") && has_text(ou.screen,"Low tyre: rear left"));
  o.units=N57_UNITS_US;SHOT("overview-us");assert(has_text(ou.screen,"35 psi") && has_text(ou.screen,"54 mph"));o.units=0;
  for(k=0;k<4;k++)o.tyre[k].has=N57_TYRE_TEMP;
  SHOT("overview-tyre-temps");assert(has_text(ou.screen,"24 \xc2\xb0""C") && !has_text(ou.screen,"Low"));
  at+=N57_TYRE_MS;o.place.speed=0;SHOT("overview-late");assert(has_text(ou.screen,"0 km/h"));o.place.speed=87;assert(has_text(ou.screen,"--"));memset(o.tyre,0,sizeof o.tyre);
  /* The message and the colours of the temperatures on every layout of the Live tab. */
  {unsigned l;char what[32];
   o.page=N57_DRIVE;
   for(l=0;l<N57_LAYOUTS;l++){
    o.layout=l;PUT(N57_COOLANT,118);PUT(N57_OIL,60);PUT(N57_REGEN,1);snprintf(what,sizeof what,"notice-%u",l);SHOT(what);
    assert(has_text(ou.screen,"Coolant too hot   +1") && lv_obj_has_flag(ou.status,LV_OBJ_FLAG_HIDDEN));
    if(ou.values[N57_COOLANT])assert(RED_IS(N57_COOLANT,0xff4040) && RED_IS(N57_OIL,0x3da5ff));
    PUT(N57_COOLANT,60);PUT(N57_REGEN,0);snprintf(what,sizeof what,"cold-layout-%u",l);SHOT(what);assert(!ou.notice);
    if(ou.values[N57_COOLANT])assert(RED_IS(N57_COOLANT,0x3da5ff));
   }
   o.page=N57_ENGINE;o.mon[0]=N57_COOLANT;o.mon[1]=N57_OIL;o.mon_count=2;PUT(N57_COOLANT,118);PUT(N57_OIL,96);SHOT("monitor-hot");
   assert(RED_IS(N57_COOLANT,0xff4040) && RED_IS(N57_OIL,0xeafaff) && !lv_obj_has_flag(ou.status,LV_OBJ_FLAG_HIDDEN) && has_text(ou.screen,"Coolant too hot"));
   o.mon_count=0;o.page=N57_DRIVE;o.layout=N57_OVERVIEW;PUT(N57_COOLANT,90);n57_ui_update(&ou,&o,at);lv_refr_now(display);}
  /* The same picture painted again: nothing is left behind. */
  {unsigned char *kept=malloc((size_t)width*height*4);assert(kept);memcpy(kept,pixels,(size_t)width*height*4);
   lv_obj_invalidate(ou.screen);lv_refr_now(display);assert(!memcmp(kept,pixels,(size_t)width*height*4));free(kept);}
  strcpy(o.identity,"DME / MSD80 N53/N54");n57_available(&o,N57_RANGE(N57_RPM,N57_RAIL_TARGET)|N57_BIT(N57_IAT)|N57_BIT(N57_MAF)|N57_PETROL_MASK|N57_BIT(N57_BATTERY));
  PUT(N57_RPM,2147);PUT(N57_TORQUE,235);PUT(N57_OIL,101);PUT(N57_COOLANT,96);PUT(N57_FUEL_LOW,5.1);PUT(N57_THROTTLE,22);PUT(N57_IGNITION,14.5);
  PUT(N57_IAT,35);PUT(N57_BATTERY,14.2);PUT(N57_MAP,1635);PUT(N57_BARO,1005);n57_derive(&o,at);o.place.speed_stamp=at;
  SHOT("overview-petrol");assert(has_text(ou.screen,"FUEL PRESSURE") && ou.values[N57_IGNITION] && ou.values[N57_THROTTLE] && has_text(ou.screen,"22"));
  /* The first oil pressure takes the place of the fuel pressure; the other pages with everything a petrol engine gives. */
  o.available|=N57_BIT(N57_OIL_BAR)|N57_BIT(N57_BOOST_TARGET)|N57_BIT(N57_PEDAL)|N57_BATT_MASK;o.peak_valid[N57_OIL_BAR]=0;PUT(N57_OIL_BAR,0);SHOT("overview-no-oil-sensor");assert(has_text(ou.screen,"FUEL PRESSURE"));
  PUT(N57_OIL_BAR,3.4);SHOT("overview-oil");assert(has_text(ou.screen,"OIL PRESSURE") && has_text(ou.screen,"3.4") && !has_text(ou.screen,"FUEL PRESSURE"));
  PUT(N57_RAIL,148);PUT(N57_RAIL_TARGET,150);PUT(N57_BOOST_TARGET,1640);PUT(N57_MAF,88);PUT(N57_PEDAL,34);PUT(N57_WASTEGATE,41);PUT(N57_LAMBDA1,0.94);PUT(N57_LAMBDA2,0.95);PUT(N57_BATT_A,12);PUT(N57_BATT_T,27);PUT(N57_CHARGE,14.6);
  o.page=N57_ENGINE;SHOT("monitor-petrol");o.page=N57_DPF;SHOT("page-petrol");
  o.page=N57_DRIVE;o.layout=0;PUT(N57_TORQUE,590);PUT(N57_RPM,5197);n57_derive(&o,at);SHOT("gauges-n54");assert(ou.dial_max[0]==240 && ou.dial_max[1]==600);
  {static N57Pull pp;o.pull=&pp;o.page=N57_ENGINE;o.view_at=N57_VIEW_PULL;assert(n57_has_pull(&o) && !n57_has_check(&o));n57_pull_arm(&pp);
   for(k=0;k<=50;k++){double s=k*0.2;at+=200;PUT(N57_PEDAL,100);PUT(N57_MAP,1010+700*(1-exp(-s/1.2)));PUT(N57_BOOST_TARGET,1050+700*(1-exp(-s)));PUT(N57_RAIL,60+90*(1-exp(-s)));
    PUT(N57_RAIL_TARGET,65+90*(1-exp(-s/0.9)));PUT(N57_RPM,2000+300*s);n57_pull_feed(&pp,&o,at);}
   assert(pp.state==N57_PULL_DONE);SHOT("pull-petrol");assert(has_text(ou.screen,"200"));o.pull=NULL;o.view_at=0;o.page=N57_DRIVE;at+=1000;
   PUT(N57_RPM,2147);PUT(N57_TORQUE,235);PUT(N57_OIL,101);PUT(N57_COOLANT,96);PUT(N57_MAP,1635);PUT(N57_BARO,1005);n57_derive(&o,at);}
o.layout=N57_OVERVIEW;
  n57_available(&o,N57_BIT(N57_RPM)|N57_BIT(N57_COOLANT)|N57_BIT(N57_IAT));SHOT("overview-few");
  n57_ui_finish(&ou);
#undef PUT
#undef SHOT
#undef RED_IS
 }
{ /* The G-force layout, the Intake and EGR page, and every page in the red colours. */
  static N57Ui fu;static N57Model f;char name[96];unsigned k,lang,was=n57_language;uint32_t at=20000;N57Dyn d;
#define SHOT(what) do{n57_ui_update(&fu,&f,at);lv_obj_update_layout(fu.screen);lv_refr_now(display);opaque();fits(fu.screen);snprintf(name,sizeof name,"out/preview/%s-%u.ppm",what,width);image(name);}while(0)
#define PUT(id,v) assert(!n57_sample(&f,id,v,at,N57_DEMO))
  n57_init(&f,1);n57_demo(&f,at);n57_tick(&f,at);strcpy(f.identity,"DDE / D73N57B0 N57");f.page=N57_DRIVE;f.layout=N57_GFORCE;
  PUT(N57_RPM,2147);PUT(N57_OIL,96);PUT(N57_COOLANT,90);f.place.speed=87;f.place.speed_known=1;f.place.speed_stamp=at;
  assert(!n57_ui_init(&fu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  memset(&f.dyn,0,sizeof f.dyn);memset(f.g_top,0,sizeof f.g_top);memset(&d,0,sizeof d);d.has=31;d.stamp=at-100;
  d.lat=-0.58f;d.lon=0.38f;n57_dyn_take(&f,&d);n57_dyn_take(&f,&d);assert(f.g_top[N57_TOP_RIGHT]==0.58f && f.g_top[N57_TOP_ACCEL]==0.38f && f.g_top[N57_TOP_LEFT]==0);
  d.lat=0.67f;d.lon=-0.66f;n57_dyn_take(&f,&d);assert(f.g_top[N57_TOP_LEFT]==0);d.lat=0.33f;d.lon=-0.42f; /* once is not enough */
  d.steer=24;d.brake=18;d.wheel[0]=86;d.wheel[1]=88;d.wheel[2]=87;d.wheel[3]=88;d.stamp=at;n57_dyn_take(&f,&d);assert(f.g_top[N57_TOP_LEFT]==0.33f);
  SHOT("gforce");assert(has_text(fu.screen,"0.53") && has_part(fu.screen,"left") && has_text(fu.screen,"18 bar") && has_text(fu.screen,"0.42") && has_text(fu.screen,"2147"));
  assert(fu.force.dot && lv_obj_get_style_x(fu.force.dot,0)>fu.force.cx-9 && lv_obj_get_style_y(fu.force.dot,0)<fu.force.cy-9); /* braking in a left bend: up and to the right */
  assert(n57_needed(&f)&N57_BIT(N57_RPM) && !(n57_needed(&f)&N57_BIT(N57_TORQUE)));
  f.units=N57_UNITS_US;SHOT("gforce-us");assert(has_text(fu.screen,"261 psi") && has_text(fu.screen,"55"));f.units=0;
  PUT(N57_COOLANT,118);SHOT("gforce-hot");PUT(N57_COOLANT,90);
  f.sporty=1;SHOT("gforce-red");f.sporty=0;
  for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){n57_language=lang;f.spanish=lang==N57_LANG_ES;{char w[32];snprintf(w,sizeof w,"gforce-lang-%u",lang);SHOT(w);}if(width>=1100)assert(!has_part(fu.screen,"..."));}
  n57_language=was;f.spanish=0;
  f.dyn.stamp=at-5000;SHOT("gforce-late");assert(has_text(fu.screen,"--") && lv_obj_get_style_x(fu.force.dot,0)+lv_obj_get_style_width(fu.force.dot,0)/2==fu.force.cx && lv_obj_get_style_y(fu.force.dot,0)+lv_obj_get_style_width(fu.force.dot,0)/2==fu.force.cy);
  strcpy(f.dyn_note,"0BC6 29 2102: 7F 12");SHOT("gforce-none");assert(has_text(fu.screen,"No data  0BC6 29 2102: 7F 12"));
  for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){char w[32];n57_language=lang;f.spanish=lang==N57_LANG_ES;snprintf(w,sizeof w,"gforce-none-%u",lang);SHOT(w);}n57_language=was;f.spanish=0;
 f.dyn_note[0]=0;
  /* The buttons of the DPF tab and the way through them. */
  f.page=N57_DPF;f.dpf_at=0;SHOT("dpf-buttons");assert(has_text(fu.screen,"History") && has_text(fu.screen,"Intake and EGR"));
  n57_key(&f,10,1,1);assert(f.dpf_at==1);SHOT("dpf-buttons-air");n57_key(&f,10,1,1);assert(f.dpf_at==2);n57_key(&f,9,2,1);assert(!f.dpf_at);n57_key(&f,9,1,1);assert(f.dpf_at==8);n57_key(&f,10,1,1);assert(!f.dpf_at);
  n57_key(&f,10,1,1);n57_key(&f,8,1,1);assert(f.dpf_view==N57_DPF_AIR && n57_needed(&f)&N57_BIT(N57_EGR));
  PUT(N57_MAF,41);PUT(N57_EGR,26);PUT(N57_EGR_TARGET,25);PUT(N57_FLAP,94);PUT(N57_FLAP_TARGET,95);PUT(N57_SWIRL,63);PUT(N57_SWIRL_TARGET,64);PUT(N57_VANES,53);PUT(N57_VANES_TARGET,54);PUT(N57_EGR_T,128);
  PUT(N57_MAP,1635);PUT(N57_BARO,1005);PUT(N57_BOOST_TARGET,1655);PUT(N57_IAT,35);PUT(N57_EGT,346);n57_derive(&f,at);
  SHOT("air");assert(has_text(fu.screen,"Target 95 %") && has_text(fu.screen,"Target 0.65 bar") && has_text(fu.screen,"Coolant 90 \xc2\xb0""C") && fu.values[N57_EGR]);
  f.units=N57_UNITS_US;SHOT("air-us");f.units=0;
  f.sporty=1;SHOT("air-red");f.sporty=0;
  for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){char w[32];n57_language=lang;f.spanish=lang==N57_LANG_ES;snprintf(w,sizeof w,"air-lang-%u",lang);SHOT(w);assert(!has_part(fu.screen,"..."));}
  n57_language=was;f.spanish=0;
  n57_key(&f,9,1,1);assert(f.dpf_view==N57_DPF_AIR);n57_key(&f,2,1,1);assert(!f.dpf_view && f.page==N57_DPF && f.dpf_at==1);
  n57_key(&f,8,1,1);n57_key(&f,8,1,1);assert(!f.dpf_view);n57_key(&f,8,1,1);n57_key(&f,12,1,1);assert(!f.dpf_view && f.page==N57_CHARTS);
  /* Without the sensor behind the cooler its card is not there; without the valve the button is not. */
  f.page=N57_DPF;f.available&=~N57_BIT(N57_EGR_T);f.dpf_view=N57_DPF_AIR;SHOT("air-no-sensor");assert(!has_text(fu.screen,"AFTER EGR COOLER") && has_text(fu.screen,"EGR VALVE"));
  f.available|=N57_BIT(N57_EGR_T);f.dpf_view=f.dpf_at=0;
  {N57Mask all=f.available;f.available&=~N57_BIT(N57_EGR);SHOT("dpf-one-button");assert(!has_text(fu.screen,"Intake and EGR"));f.available=all;}
  /* Every layout in blue, and in red in the Sport mode: the layout itself changes no colour. */
  f.page=N57_DRIVE;f.gear.sport=0;
  for(k=0;k<N57_LAYOUTS;k++){char w[32];f.layout=k;assert(!n57_red(&f));snprintf(w,sizeof w,"blue-layout-%u",k);f.place.speed_stamp=at;d.stamp=at;n57_dyn_take(&f,&d);SHOT(w);if(k==N57_GSERIES)assert(has_text(fu.screen,"87") && has_text(fu.screen,"km/h"));}
  f.sporty=1;assert(n57_red(&f));SHOT("sport-again");
  for(k=0;k<N57_LAYOUTS;k++){char w[32];f.layout=k;snprintf(w,sizeof w,"red-layout-%u",k);SHOT(w);PUT(N57_COOLANT,118);snprintf(w,sizeof w,"red-hot-%u",k);SHOT(w);assert(has_text(fu.screen,"Coolant too hot"));PUT(N57_COOLANT,90);}
  f.layout=N57_OVERVIEW;PUT(N57_REGEN,1);SHOT("red-regen");PUT(N57_REGEN,0);PUT(N57_OIL,41);SHOT("red-cold");PUT(N57_OIL,96);
  for(k=N57_ENGINE;k<=N57_FAULTS;k++){char w[32];f.page=k;f.detail=0;f.selected=k==N57_SETTINGS?8:0;snprintf(w,sizeof w,"red-page-%u",k);SHOT(w);}
  f.page=N57_SETTINGS;f.selected=8;f.layout=N57_SPORT;f.layout_other=1;SHOT("red-settings");assert(has_text(fu.screen,"Sport") && !has_text(fu.screen,"Digital") && has_text(fu.screen,"Red style") && has_text(fu.screen,"Auto (D/S)"));
  n57_key(&f,8,1,1);assert(f.layout==N57_GFORCE && f.layout_other==1); /* only the mode in front */
  f.sporty=0;f.layout=1;f.layout_other=N57_GFORCE;n57_key(&f,8,1,1);assert(f.layout==2 && f.layout_other==N57_GFORCE);SHOT("blue-settings");
  f.selected=16;n57_key(&f,8,1,1);assert(f.red_style==N57_RED_ON && n57_red(&f) && f.layout==N57_GFORCE);SHOT("red-style-on");assert(has_text(fu.screen,"On"));
  for(lang=N57_LANG_EN;lang<N57_LANGS;lang++){char w[32];n57_language=lang;f.spanish=lang==N57_LANG_ES;snprintf(w,sizeof w,"settings-lang-%u",lang);SHOT(w);}n57_language=was;f.spanish=0;
  n57_key(&f,8,1,1);assert(f.red_style==N57_RED_OFF && !n57_red(&f) && f.layout==2);n57_key(&f,8,1,1);assert(f.red_style==N57_RED_AUTO && !n57_red(&f));
  n57_ui_finish(&fu);
#undef SHOT
#undef PUT
 }
 user_pages(display);
 { /* Faults tab: scan, open a unit, ask to clear, cancel, then clear all of it. */
  extern int fake_clears;extern char fake_folder[3][400];static const struct {const char *name;unsigned keys[8];} shot[]={
   {"faults-start",{0}},{"faults-scan",{8,8}},{"faults-unit",{10,10,10,8}},{"faults-detail",{8}},{"faults-back",{2}},{"faults-confirm",{9,8}},
   {"faults-cancelled",{8}},{"faults-cleared",{9,8,10,8}}};
  static N57Ui fu;char name[96];unsigned s,k;static FaultScreen fs;
  n57_init(&m,1);m.screens=NULL;m.page=N57_FAULTS;m.detail=0;
  assert(!n57_ui_init(&fu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  for(s=0;s<sizeof shot/sizeof *shot;s++){
   for(k=0;k<8 && shot[s].keys[k];k++){int used=faults_key(shot[s].keys[k],1);if(used==2){extern void fake_run_job(void);faults_run();fake_run_job();}}
   n57_ui_update(&fu,&m,1000);lv_obj_update_layout(fu.screen);lv_refr_now(NULL);
   faults_screen(&fs);
   for(k=0;k<fs.buttons;k++)printf("%s|button %d%d %s\n",shot[s].name,fs.button[k].kind,fs.button[k].cursor,fs.button[k].text);
   for(k=0;k<fs.rows;k++)printf("%s|%d%d %s\n",shot[s].name,fs.row[k].kind,fs.row[k].cursor,fs.row[k].text);
   snprintf(name,sizeof name,"out/preview/%s-%u.ppm",shot[s].name,width);image(name);
   if(s<7)assert(!fake_clears);
   if(s==3){ /* the same freeze frame in miles and Fahrenheit */
#define DRAW do{n57_ui_update(&fu,&m,1000);lv_obj_update_layout(fu.screen);lv_refr_now(NULL);}while(0)
    assert(has_part(fu.screen,"98760 km"));
    m.units=N57_UNITS_US;DRAW;
    assert(has_part(fu.screen,"61367 mi") && !has_part(fu.screen," km"));
    for(k=0;k<3;k++)faults_key(10,1); /* down to the temperatures */
    DRAW;snprintf(name,sizeof name,"out/preview/faults-detail-us-%u.ppm",width);image(name);
    assert(has_part(fu.screen,"\xc2\xb0""F") && !has_part(fu.screen,"\xc2\xb0""C"));
    m.units=0;DRAW;assert(has_part(fu.screen,"\xc2\xb0""C"));
    for(k=0;k<3;k++)faults_key(9,1);
#undef DRAW
   }
  }
  assert(fake_clears==1);n57_ui_finish(&fu);
 }
 { static N57Ui nu;static N57Model n;
  n57_init(&n,1);n.power=N57_POWER_HP;n57_demo(&n,1000);n57_tick(&n,1000);
  n57_sample(&n,N57_TORQUE,-40,1000,N57_DEMO);n57_derive(&n,1000);n.page=N57_DRIVE;
  assert(!n57_ui_init(&nu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  n57_ui_update(&nu,&n,1000);assert(nu.sport && !strcmp(lv_label_get_text(nu.values[N57_TORQUE]),"0") &&
    !strcmp(lv_label_get_text(nu.values[N57_POWER]),"0") && has_text(nu.screen,"300") && has_text(nu.screen,"hp"));
  n57_ui_finish(&nu);
 }
{ /* Power and torque have the same scale on every layout and on the pages of the user, and it grows with the engine. */
  static N57Ui gu;static N57Model g;static N57Screens s;unsigned step,l,k,line=0;uint32_t t=1000;char name[96];
  static const char text[]="LIVESCREENS 1\npage \"Mine\"\ngauge power 0 0 4 5\nbar torque 4 0 4 2\ngauge torque 8 0 4 5\nbar power 4 3 4 2 min=0 max=500\n";
  assert(!n57_screens_parse(text,sizeof text-1,&s,&line));
  n57_init(&g,0);strcpy(g.identity,"DDE / D73N57B0 N57");g.power=N57_POWER_HP;g.screens=&s;
  n57_available(&g,N57_DRIVE_MASK|N57_BIT(N57_BARO));assert(!n57_ui_init(&gu,(int)width,(int)height));
  for(step=0;step<3;step++){
   int hp=step==0?300:step==1?400:500,nm=step==0?600:800;
   for(k=0;k<4;k++){t+=200;n57_sample(&g,N57_RPM,4000,t,N57_DIAG);n57_sample(&g,N57_TORQUE,step==0?500:step==1?640:790,t,N57_DIAG);
    n57_sample(&g,N57_COOLANT,90,t,N57_DIAG);n57_sample(&g,N57_OIL,99,t,N57_DIAG);n57_sample(&g,N57_MAP,2300,t,N57_DIAG);n57_sample(&g,N57_BARO,1000,t,N57_DIAG);
    n57_derive(&g,t);n57_learn(&g,t);}
   for(l=0;l<4;l++){
    if(l<3){g.page=N57_DRIVE;g.layout=l;}else g.page=N57_PAGES;
    n57_ui_update(&gu,&g,t);n57_ui_update(&gu,&g,t+600);lv_refr_now(display);opaque();fits(gu.screen);
    if(l==0)assert(gu.dial_max[0]==hp && gu.dial_max[1]==nm);
    else if(l==1)for(k=0;k<N57_SIGNALS;k++){if(gu.bars[k] && (k==N57_POWER || k==N57_TORQUE))assert(gu.bar_min[k]==0 && gu.bar_max[k]==(k==N57_POWER?hp:nm));}
    else if(l==2){for(k=0;k<gu.slants;k++){if(gu.slant[k].id==N57_POWER)assert(gu.slant[k].max==hp);if(gu.slant[k].id==N57_TORQUE)assert(gu.slant[k].max==nm && gu.slant[k].pos>0);}}
    else {assert(gu.widget[0].max==hp && gu.widget[1].max==nm && gu.widget[2].max==nm);assert(gu.widget[3].max>670 && gu.widget[3].max<671);} /* 500 kW, chosen */
    snprintf(name,sizeof name,"out/preview/scale-%u-%u-%u.ppm",step,l,width);image(name);
   }
  }
  n57_ui_finish(&gu);
 }
 { /* Only what moved is painted: after a drive every page must look as if it had been painted anew. */
  static N57Ui du;static N57Model dm;unsigned page,step;unsigned char *kept=malloc((size_t)width*height*4);assert(kept);
  assert(!n57_ui_init(&du,(int)width,(int)height));
  for(page=0;page<N57_LAYOUTS+2;page++){unsigned long painted=0;
   n57_init(&dm,1);dm.power=N57_POWER_HP;dm.page=page<N57_LAYOUTS?N57_DRIVE:page==N57_LAYOUTS?N57_ENGINE:N57_DPF;dm.layout=page<N57_LAYOUTS?page:0;dm.place.speed_known=1;
   for(step=0;step<360;step++){
    uint32_t t=1000+step*33u;
    if(step%6==0)n57_demo(&dm,t*3u),n57_demo(&dm,t);
    if(step%90==40)n57_sample(&dm,N57_COOLANT,119,t,N57_DEMO);
    if(step%90==70)n57_sample(&dm,N57_OIL,40,t,N57_DEMO);
    n57_sample(&dm,N57_REGEN,step>200 && step<300,t,N57_DEMO);
    dm.place.speed=step/2.0;dm.place.speed_stamp=t;n57_tick(&dm,t);n57_ui_update(&du,&dm,t);sent=0;lv_refr_now(display);painted+=sent;
    if(step%45==44){
     memcpy(kept,pixels,(size_t)width*height*4);lv_obj_invalidate(du.screen);lv_refr_now(display);
     if(memcmp(kept,pixels,(size_t)width*height*4)){fprintf(stderr,"left behind: page %u step %u\n",page,step);assert(0);}
    }
   }
   printf("page %u: %lu pixels a frame at %u\n",page,painted/360u,width);
  }
  free(kept);n57_ui_finish(&du);
 }
 { /* The language follows the CIC; anything else is English; a choice in Settings wins. */
  static const unsigned cic[]={0,1,2,3,4,5,6,7,8,9,10,14,15,16,17,18,19,240},want[]={1,3,1,1,2,5,4,6,6,1,1,7,4,2,9,8,1,1};unsigned i;char out[64];
  for(i=0;i<sizeof cic/sizeof *cic;i++)assert(n57_language_for(N57_LANG_AUTO,cic[i])==want[i]);
  assert(n57_language_for(N57_LANG_IT,1)==N57_LANG_IT);
  n57_language=N57_LANG_DE;assert(!strcmp(n57_translate("Oil warning: off",out,sizeof out),"Warnung Oel: aus"));
  n57_language=N57_LANG_RU;assert(!strcmp(n57_translate("Oil warning: off",out,sizeof out),"Предел масла: выкл."));
  assert(!strcmp(n57_translate("Oil warning",out,10),"Пред")); /* no half letter at the end */
  n57_upper(out,"Ёлка, Oil: яр",sizeof out);assert(!strcmp(out,"ЁЛКА, OIL: ЯР"));
  n57_upper(out,"Żółć gęś, ação è",sizeof out);assert(!strcmp(out,"ŻÓŁĆ GĘŚ, AÇÃO È"));
  n57_upper(out,"ёр",4);assert(!strcmp(out,"Ё"));
  assert(n57_language_for(N57_LANG_RU,1)==N57_LANG_RU);
  n57_language=N57_LANG_EN;
 }
 { /* A needle crosses from one sample to the next at a steady speed. */
  static N57Ui gu;static N57Model g;unsigned t;float at[5];
  n57_init(&g,1);n57_demo(&g,1000);n57_tick(&g,1000);g.page=N57_DRIVE;
  assert(!n57_ui_init(&gu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  n57_sample(&g,N57_TORQUE,100,1000,N57_DEMO);n57_ui_update(&gu,&g,1000);
  n57_sample(&g,N57_TORQUE,300,1200,N57_DEMO);
  for(t=0;t<5;t++){n57_ui_update(&gu,&g,1200+t*50);at[t]=gu.needle_glide[1].shown;}
  assert(at[0]==100 && at[1]==150 && at[2]==200 && at[3]==250 && at[4]==300);
  n57_ui_finish(&gu);
 }
 { /* Bars, shift lights and dials of an own page cross from one sample to the next at a steady speed. */
  static const char text[]="LIVESCREENS 1\npage \"G\"\ngauge rpm 0 0 4 5 min=0 max=1000\nbar rpm 4 0 4 2 min=0 max=1000\nshift rpm 0 5 12 1 max=1000\n";
  static N57Screens own;static N57Ui gu;static N57Model g;unsigned t,line,lit[5];int bar[5];
  assert(!n57_screens_parse(text,sizeof text-1,&own,&line));
  n57_init(&g,1);n57_demo(&g,1000);n57_tick(&g,1000);g.screens=&own;g.page=N57_PAGES;
  assert(!n57_ui_init(&gu,(int)lv_disp_get_hor_res(display),(int)lv_disp_get_ver_res(display)));
  n57_sample(&g,N57_RPM,200,1000,N57_DEMO);n57_ui_update(&gu,&g,1000);
  assert(lv_bar_get_value(gu.widget[1].bar)==200);
  n57_sample(&g,N57_RPM,1000,1200,N57_DEMO);
  for(t=0;t<5;t++){n57_ui_update(&gu,&g,1200+t*50);bar[t]=lv_bar_get_value(gu.widget[1].bar);lit[t]=gu.widget[2].lit;}
  for(t=1;t<5;t++)assert(bar[t]>bar[t-1] && lit[t]>lit[t-1]);
  assert(bar[4]==1000 && lit[4]==gu.widget[2].segments && gu.widget[0].cached==1000);
  gu.ease=0;n57_sample(&g,N57_RPM,100,1500,N57_DEMO);n57_ui_update(&gu,&g,1500);
  assert(lv_bar_get_value(gu.widget[1].bar)==100); /* slow frames: no glide */
  n57_ui_finish(&gu);
 }
 n57_ui_finish(&ui);lv_disp_remove(display);free(pixels);
 puts("ui: real LVGL, five views, demo label, current/stale data, bounds OK");return 0;
}
