/* The message at the top left of every layout of the Live tab: the most important warning, and how many more there are.
 * Included by ui.c. */
static const char *warning_text(const N57Model *m,unsigned one)
{
 switch(one){
 case N57_WARN_COOLANT:return say(m,"Coolant too hot","Refrigerante muy caliente");
 case N57_WARN_OIL:return say(m,"Oil too hot","Aceite muy caliente");
 case N57_WARN_TYRE:return say(m,"Low tyre: front left","Rueda baja: delante izq.");
 case N57_WARN_TYRE<<1:return say(m,"Low tyre: front right","Rueda baja: delante der.");
 case N57_WARN_TYRE<<2:return say(m,"Low tyre: rear left","Rueda baja: detras izq.");
 case N57_WARN_TYRE<<3:return say(m,"Low tyre: rear right","Rueda baja: detras der.");
 case N57_WARN_BATTERY:return say(m,"Battery not charging","La bateria no carga");
 case N57_WARN_FILTER:return say(m,"DPF cleaning: keep driving","DPF limpiando: sigue en marcha");
 default:return "";
 }
}
static void notice_update(N57Ui *u,const N57Model *m)
{
 static const lv_font_t *const font[]={&lv_font_montserrat_20,&n57_font_16,&lv_font_montserrat_14};
 char b[128];unsigned rest=u->warnings,first=rest&(0u-rest),more=0,f,color;int most=(u->width>=1100?u->wings?330:560:u->wings?230:360)-40;lv_point_t size;lv_obj_t *o;
 if(u->warnings==u->noticed)return;
 u->noticed=u->warnings;
 if(u->notice){lv_obj_del(u->notice);u->notice=NULL;}
 if(!first)return;
 for(rest^=first;rest;rest&=rest-1u)more++;
 color=first<=N57_WARN_OIL?TOO_HOT:RUN_BEST;
 if(more)snprintf(b,sizeof b,"%s   +%u",tr(warning_text(m,first)),more);else snprintf(b,sizeof b,"%s",tr(warning_text(m,first)));
 for(f=0;;f++){
  lv_txt_get_size(&size,b,font[f],0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(size.x<=most || f==2)break;
 }
 if(size.x>most)size.x=(lv_coord_t)most;
 /* The dials reach to the top: there it stands between them, above the tabs. */
 {int low=u->layout==N57_SPORT || u->wings,x=low?(u->width-size.x-40)/2:24;
  u->notice=panel(u->screen,x,low?PAGE_BOTTOM(u->height)-32:6,size.x+40,34);}
 if(u->wings || u->layout==N57_SPORT)art(u->notice);
 lv_obj_set_style_border_color(u->notice,lv_color_hex(color),0);
 o=bar(u->notice,0,0,6,32,color);lv_obj_set_style_radius(o,0,0);
 raw_label(u->notice,b,22,(32-font[f]->line_height)/2+1,size.x+2,font[f],color);
}
