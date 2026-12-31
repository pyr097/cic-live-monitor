/* The Faults tab in the Sport displays style. Included by ui.c. */
#include "n57/faults.h"
/* The graphic view's fonts only have ASCII (and the degree sign): spell the rest out. */
static void plain(const char *in,char *out,unsigned cap)
{
 static const struct {const char *from,*to;} map[]={
  {"\xc3\xa4","ae"},{"\xc3\xb6","oe"},{"\xc3\xbc","ue"},{"\xc3\x84","Ae"},{"\xc3\x96","Oe"},{"\xc3\x9c","Ue"},{"\xc3\x9f","ss"},
  {"\xc3\xa1","a"},{"\xc3\xa9","e"},{"\xc3\xad","i"},{"\xc3\xb3","o"},{"\xc3\xba","u"},{"\xc3\xb1","n"},
  {"\xc2\xb7","-"},{"\xe2\x80\xb9","<"},{"\xe2\x97\x82","<"},{"\xe2\x96\xb8",">"},{"\xc2\xb0","\xc2\xb0"}};
 unsigned n=0,i;
 while(*in && n+3<cap){
  if(!((unsigned char)*in&0x80)){out[n++]=*in++;continue;}
  for(i=0;i<sizeof map/sizeof *map;i++)if(!strncmp(in,map[i].from,strlen(map[i].from)))break;
  if(i<sizeof map/sizeof *map){const char *t=map[i].to;while(*t)out[n++]=*t++;in+=strlen(map[i].from);}
  else {out[n++]='?';for(in++;((unsigned char)*in&0xc0)==0x80;in++){}}
 }
 out[n]=0;
}
/* "2100.00 degC" reads better as "2100 °C". */
static void tidy(char *s)
{
 char *p;
 while((p=strstr(s,".00 ")))memmove(p,p+3,strlen(p+3)+1);
 if((p=strstr(s,".00")) && !p[3])*p=0;
 while((p=strstr(s,"degC"))){memcpy(p,"\xc2\xb0""C",3);memmove(p+3,p+4,strlen(p+4)+1);}
}
/* The value of a "name: 45.00 degC" detail line in the units of the settings. The ECU data is metric;
 * a line that needs no conversion is left as it is. */
static void in_units(const N57Model *m,char *value,size_t size)
{
 static const struct {const char *unit;unsigned id;} of[]={
  {"degC",N57_COOLANT},{"C",N57_COOLANT},{"Grad C",N57_COOLANT},{"Grd C",N57_COOLANT},{"deg C",N57_COOLANT},
  {"GradC",N57_COOLANT},{"Grad Celsius",N57_COOLANT},{"km",N57_REGEN_DISTANCE},{"km/h",N57_REGEN_DISTANCE},
  {"hPa",N57_MAP},{"mbar",N57_MAP},{"bar",N57_FUEL_LOW},{"Nm",N57_TORQUE}};
 char *unit;double v=strtod(value,&unit);unsigned i;
 if(unit==value || *unit!=' ')return;
 unit++;
 for(i=0;i<sizeof of/sizeof *of;i++)if(!strcmp(unit,of[i].unit)){
  unsigned id=of[i].id;const char *to=n57_display_unit(m,id);
  if(!strcmp(to,n57_definition[id].unit))return;
  if(!strcmp(unit,"km/h"))to="mph";
  v=n57_convert(m,id,v);
  snprintf(value,size,"%.*f %s",v>=1000 || v<=-1000?0:n57_decimals(m,id),v,
    !strcmp(to,"F")?"\xc2\xb0""F":to);
  return;
 }
}
static lv_obj_t *right_label(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *f,unsigned color)
{
 lv_obj_t *o=raw_label(p,s,x,y,w,f,color);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);return o;
}
/* A card that can be chosen; the chosen one has the red mark of the tabs. */
static lv_obj_t *choice(N57Ui *u,int x,int y,int w,int h,int on,unsigned fill)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h);
 lv_obj_set_style_bg_color(p,lv_color_hex(on?SELECT:fill),0);
 lv_obj_set_style_border_color(p,lv_color_hex(on?0x7fd4ff:EDGE),0);
 if(on){lv_obj_t *mark=bar(p,0,0,5,h-2,HOT);lv_obj_set_style_radius(mark,0,0);}
 return p;
}
static void fault_row(N57Ui *u,const N57Model *m,const FaultRow *r,int page,int y,int x,int width)
{
 char text[160],note[160],*p;
 int on=r->cursor,h=38;
 lv_obj_t *card;
 plain(r->text,text,sizeof text);plain(r->note,note,sizeof note);
 if(!r->kind && page==2 && (p=strstr(text,": ")))in_units(m,p+2,sizeof text-(size_t)(p+2-text));
 tidy(text);
 if(r->kind){
  card=choice(u,x,y,width,h,on,PANEL);
  if(page==0 && text[0]=='(' && (p=strchr(text,')'))){ /* "(2) SGBD name": count, unit, what it is */
   char *name,*count=text+1;lv_obj_t *badge;int faults;
   *p=0;p+=2;name=strchr(p,' ');if(name)*name++=0;
   faults=count[0]>='1' && count[0]<='9';
   badge=bar(card,14,5,48,26,faults?ACCENT:PANEL2);
   centered(badge,count,24,2,48,&lv_font_montserrat_20,faults?NEEDLE:MUTED);
   raw_label(card,p,78,7,170,&lv_font_montserrat_20,TEXT);
   raw_label(card,name?name:"",260,9,width-276,&n57_font_16,MUTED);
  }else if(page==1 && (p=strstr(text,"  "))){ /* "480A  Stored  MIL": code, description, state */
   *p=0;p+=2;
   raw_label(card,text,18,7,90,&lv_font_montserrat_20,TEXT);
   raw_label(card,note,116,9,width-116-220,&n57_font_16,TEXT);
   right_label(card,tr(p),width-204,9,186,&n57_font_16,strstr(p,"MIL")?AMBER:MUTED);
  }else raw_label(card,text,18,7,width-36,&lv_font_montserrat_20,TEXT);
  return;
 }
 bar(u->screen,x,y+h+1,width,1,0x132b3f); /* a line under each row of text */
 if(page==2 && (p=strstr(text,": "))){ /* label and value in two columns */
  *p=0;p+=2;
  raw_label(u->screen,n57_translate_exact(text),x+18,y+10,width*2/3,&n57_font_16,MUTED);
  right_label(u->screen,tr(p),x+width*2/3,y+7,width/3-18,&lv_font_montserrat_20,TEXT);
 }else{
  const char *shown=n57_translate_exact(text);
  /* The question before clearing and the fault's own heading are the app's words; the rest is catalog. */
  if(page==3 || (page==2 && strlen(text)>6 && text[4]==' ' && text[5]==' '))shown=tr(text);
  raw_label(u->screen,shown,x+18,y+7,width-36,&lv_font_montserrat_20,page==3?MUTED:TEXT);
 }
}
static void faults_page(N57Ui *u,const N57Model *m)
{
 static FaultScreen s; /* too large for the stack of the app thread */
 int w=u->width,wide=w>=1100,notch=wide?560:520,x=24,width=w-48,bw;
 unsigned i;
 faults_screen(&s);
 label(u->screen,spanish?"Averias":"Fault codes",24,10,220,&lv_font_montserrat_20,CAPTION);
 top_right(right_label(u->screen,tr(s.refused?(spanish?"Detenga primero el registro CSV":"Stop the CSV log first"):
   faults_busy()?(spanish?"Leyendo... motor en pausa":"Working... live values paused"):
   s.focus?(spanish?"Pulsar: elegir   Atras: volver":"Press: select   Back: go back"):
   (spanish?"Pulsar para entrar en la lista":"Press to enter the list")),
   w-notch+36,13,notch-60,&n57_font_16,s.refused?0xff6a5c:TEXT));
 bw=(width-(FAULTS_BUTTONS-1)*8)/FAULTS_BUTTONS;
 for(i=0;i<s.buttons;i++){
  const FaultRow *r=&s.button[i];char text[160];lv_obj_t *card;
  int danger=r->kind==3 || r->kind==4;
  plain(r->text,text,sizeof text);
  card=choice(u,x+(int)i*(bw+8),50,bw,42,r->cursor,danger?0x2a1416:PANEL);
  {lv_point_t size;lv_txt_get_size(&size,tr(text),&lv_font_montserrat_20,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   const lv_font_t *f=size.x>bw-16?&n57_font_16:&lv_font_montserrat_20; /* a long one, on a narrow screen */
   centered(card,text,bw/2,f==&n57_font_16?11:9,bw-12,f,danger?0xff6a5c:TEXT);}
 }
 {char text[256];plain(s.status,text,sizeof text);raw_label(u->screen,tr(text),x+2,101,width-4,&n57_font_16,CAPTION);}
 for(i=0;i<s.rows;i++)fault_row(u,m,&s.row[i],s.page,126+(int)i*42,x,width);
 if(!s.rows && !faults_busy() && s.page==0)
  centered(u->screen,spanish?"La diagnosis automatica lee todas las unidades":"Automatic diagnosis reads every control unit",
    w/2,230,width,&lv_font_montserrat_20,MUTED);
 if(s.total>FAULTS_VISIBLE){
  int track=FAULTS_VISIBLE*42-4,thumb=track*FAULTS_VISIBLE/(int)s.total;
  art(bar(u->screen,w-16,126,4,track,0x172f42));
  art(bar(u->screen,w-16,126+(track-thumb)*(int)s.top/((int)s.total-FAULTS_VISIBLE),4,thumb,0x7fd4ff));
 }
}
