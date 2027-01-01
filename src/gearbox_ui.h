/* The Gearbox page behind the Tests page, Included by ui.c. */
static void clock_text(uint32_t ms,char b[16]){unsigned s=ms/1000u;if(s<3600u)snprintf(b,16,"%u:%02u",s/60u%60u,s%60u);else snprintf(b,16,"%u:%02u:%02u",s/3600u%1000u,s/60u%60u,s%60u);}
static void gearbox_page(N57Ui *u,const N57Model *m,int top,int bottom,uint32_t now)
{
 int w=u->width,wide=w>=1100,high=bottom-top-8,left=w*(wide?56:54)/100,from=wide?210:190,gears=m->gear.gear>6u || m->book.ms[7] || m->book.ms[8]?8:6,i;
 const char *caption[6];lv_obj_t *p;int row=(high-52)/gears;
 wide_chip(u,say(m,"Back","Volver"),from,104,m->view_button==0);
 wide_chip(u,say(m,"Start over","Empezar de cero"),from+114,wide?190:150,m->view_button==1);
 p=u->box=card_box(u,say(m,"Time in each gear","Tiempo en cada marcha"),24,top,left,high);lv_obj_set_width(lv_obj_get_child(p,-1),left-32);
 for(i=0;i<gears;i++){
  int y=44+i*row+(row-26)/2;char b[4];
  snprintf(b,sizeof b,"%d",i+1);raw_label(p,b,20,y,24,&lv_font_montserrat_20,CAPTION);
  bar(p,52,y+4,left-52-120,16,SEG_OFF);
  u->box_bar[i]=bar(p,52,y+4,2,16,ACCENT);lv_obj_add_flag(u->box_bar[i],LV_OBJ_FLAG_HIDDEN);
  u->box_time[i]=righted(raw_label(p,"",left-112,y,92,&lv_font_montserrat_20,TEXT));
 }
 caption[0]=say(m,"Gear","Marcha");caption[1]=say(m,"Gear changes","Cambios");caption[2]=say(m,"Converter slip","Patinaje");
 caption[3]=say(m,"Converter","Convertidor");caption[4]=say(m,"Gearbox oil","Aceite de caja");caption[5]=say(m,"Hottest oil","Aceite max.");
 {int x=24+left+10,cw=(w-24-x-10)/2,ch=(high-20)/3;
  for(i=0;i<6;i++){
   p=panel(u->screen,x+(i%2)*(cw+10),top+(i/2)*(ch+10),cw,ch);
   {lv_obj_t *o=bar(p,0,0,cw,3,ACCENT);lv_obj_set_style_radius(o,0,0);}
   caps(label(p,caption[i],14,14,cw-28,&lv_font_montserrat_14,CAPTION));
   u->box_value[i]=raw_label(p,"--",14,ch/2-4,cw-26,wide?&lv_font_montserrat_40:&lv_font_montserrat_28,TEXT);
  }}
 (void)now;
}
static void gearbox_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 const N57Gear *g=&m->gear;const N57GearBook *k=&m->book;int i,live=n57_geared(m,now);char b[6][32];double slip;uint32_t most=1;
 for(i=0;i<8;i++)if(k->ms[i+1]>most)most=k->ms[i+1];
 for(i=0;i<8 && u->box_time[i];i++){
  char t[16];int full=(int)lv_obj_get_style_x(u->box_time[i],0)-60,wide=(int)((double)full*(double)k->ms[i+1]/(double)most);
  clock_text(k->ms[i+1],t);if(strcmp(lv_label_get_text(u->box_time[i]),t))lv_label_set_text(u->box_time[i],t);
  if(wide<2){if(!lv_obj_has_flag(u->box_bar[i],LV_OBJ_FLAG_HIDDEN))lv_obj_add_flag(u->box_bar[i],LV_OBJ_FLAG_HIDDEN);continue;}
  if(lv_obj_has_flag(u->box_bar[i],LV_OBJ_FLAG_HIDDEN))lv_obj_clear_flag(u->box_bar[i],LV_OBJ_FLAG_HIDDEN);
  if((int)lv_obj_get_style_width(u->box_bar[i],0)!=wide)lv_obj_set_width(u->box_bar[i],(lv_coord_t)wide);
 }
 for(i=0;i<6;i++)strcpy(b[i],"--");
 if(live){
  if(g->gear)snprintf(b[0],32,"%u",g->gear);else if(g->place)snprintf(b[0],32,"%c",(int)g->place);
  if(n57_slip(m,now,&slip))snprintf(b[2],32,"%.0f rpm",slip);
  if(g->converter<3u)snprintf(b[3],32,"%s",tr(g->converter==2u?say(m,"locked","bloqueado"):g->converter?say(m,"regulating","regulando"):say(m,"open","abierto")));
  if(g->has_oil)with_unit(m,N57_OIL,(double)g->oil,b[4],32);
 }
 snprintf(b[1],32,"%u",k->changes);
 if(k->has_oil)with_unit(m,N57_OIL,(double)k->oil,b[5],32);
 for(i=0;i<6;i++)put_value(u->box_value[i],u->width>=1100?&lv_font_montserrat_40:&lv_font_montserrat_28,b[i]);
 set_color(u->box_value[4],u->warnings&N57_WARN_GEARBOX?TOO_HOT:live && g->has_oil && g->oil<N57_WARM_GEARBOX-0.5f?COLD:TEXT);
}
