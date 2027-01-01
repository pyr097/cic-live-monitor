/* The Settings tab: sections, one row for each setting, a switch for what is on or off. Included by ui.c. */
#define SWITCH_W 46
#define SWITCH_H 24
static void on_off(lv_obj_t *row,int x,int y,int on)
{
 lv_obj_t *track=bar(row,x,y,SWITCH_W,SWITCH_H,on?HOT:SEG_OFF),*knob;
 lv_obj_set_style_border_width(track,1,0);lv_obj_set_style_border_color(track,lv_color_hex(on?HOT:LINE),0);
 knob=bar(track,on?SWITCH_W-SWITCH_H+1:1,1,SWITCH_H-4,SWITCH_H-4,on?TEXT:MUTED);
 (void)knob;
}
/* What stands on the right of a row: a text, or NULL for a switch (on >= 0) or an action. */
static const char *setting(const N57Model *m,unsigned i,const char **name,int *on,char b[128])
{
 static const char *const languages[]={"Auto","English","Espanol","Deutsch","Francais","Italiano","Nederlands","Português","Polski","Русский"};
 *on=-1;b[0]=0;
 switch(i){
 case 0:*name=say(m,"Power","Potencia");return power_unit(m);
 case 1:*name=say(m,"CSV log","Registro CSV");*on=!!m->logging;return NULL;
 case 2:*name=say(m,"Export logs to USB","Exportar registros a USB");return NULL;
 case 3:*name=say(m,"Reset session peaks","Reiniciar maximos de sesion");return NULL;
 case 4:case 5:case 6:
  *name=i==4?say(m,"Coolant","Refrigerante"):i==5?say(m,"Oil","Aceite"):"Turbo";
  if(i==6 && !m->spanish)*name="Boost";
  if(m->limits[i-4]<=0){
   if(i==6)return say(m,"Off","No");
   snprintf(b,128,"%s (%.0f %s)",say(m,"Usual","Habitual"),n57_convert(m,i==4?N57_COOLANT:N57_OIL,n57_hottest(m,i==4?N57_COOLANT:N57_OIL)),n57_display_unit(m,N57_OIL));
   return b;
  }
  {static const unsigned of[]={N57_COOLANT,N57_OIL,N57_BOOST};unsigned id=of[i-4];
   const char *unit=n57_display_unit(m,id);
   snprintf(b,128,"%.1f %s",n57_convert(m,id,m->limits[i-4]),unit);}
  return b;
 case 7:
  *name=say(m,"Engine control unit","Centralita de motor");
  snprintf(b,128,"%s: %.95s",m->secondary?say(m,"Secondary","Secundaria"):say(m,"Primary","Principal"),m->identity);return b;
 case 8:
  *name=say(m,"Layout","Presentacion");
  switch(n57_chosen_layout(m)%N57_LAYOUTS){
  case 0:return say(m,"Gauges","Relojes");case 1:return say(m,"Digital","Digital");case 2:return say(m,"Bars","Barras");
  case N57_GSERIES:return "G series";case N57_SPORT:return "Sport";case N57_GFORCE:return say(m,"G-force","Fuerza G");
  default:return say(m,"Overview","Resumen");}
 case 9:*name=say(m,"Import screens from USB","Importar pantallas del USB");return m->screens_note[0]?m->screens_note:NULL;
 case 10:*name=say(m,"Back to the standard screens","Volver a las pantallas de serie");return NULL;
 case 11:*name=say(m,"Language","Idioma");return languages[m->lang_choice%N57_LANGS];
 case 12:*name=say(m,"DPF regeneration","Regeneracion del DPF");*on=!!(m->popups&N57_POP_DPF);return NULL;
 case 13:*name=say(m,"Coolant or oil too hot","Refrigerante o aceite muy caliente");*on=!!(m->popups&N57_POP_WARN);return NULL;
 case 14:*name=say(m,"Engine oil warm","Aceite del motor caliente");*on=!!(m->popups&N57_POP_WARM);return NULL;
 case 16:*name=say(m,"Sport layout in D/S","Vista Sport en D/S");*on=!!m->by_lever;return NULL;
 case 17:*name=say(m,"Colours","Colores");return m->colours==N57_COLOURS_RED?say(m,"Red","Rojo"):m->colours==N57_COLOURS_BLUE?say(m,"Blue","Azul"):say(m,"Auto: red with Sport","Auto: rojo con Sport");
 default:*name=say(m,"Units","Unidades");
  return m->units==N57_UNITS_US?"\xc2\xb0""F, psi, mi":m->units==N57_UNITS_METRIC?"\xc2\xb0""C, bar, km":say(m,"As set in the car","Las del coche");
 }
}
static void settings_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 int w=u->width,row=(bottom-top)/(int)N57_SETTINGS_ROWS;
 unsigned entry[N57_SETTINGS_ITEMS+N57_SETTINGS_SECTIONS],n=0,at=0,first,i,k; /* 100+: a heading */
 for(k=0,first=0;k<N57_SETTINGS_SECTIONS;first+=n57_settings_group[k++]){
  int headed=0;
  for(i=0;i<n57_settings_group[k];i++){
   unsigned id=n57_settings_order[first+i];
   if(!n57_setting_visible(m,id))continue;
   if(!headed){entry[n++]=100+k;headed=1;}
   if(id==m->selected)at=n;
   entry[n++]=id;
  }
 }
 first=n>N57_SETTINGS_ROWS && at>=N57_SETTINGS_ROWS?at-N57_SETTINGS_ROWS+1u:0u;
 if(n>N57_SETTINGS_ROWS){ /* where in the list the window is */
  int high=(int)N57_SETTINGS_ROWS*row-3,thumb=high*(int)N57_SETTINGS_ROWS/(int)n;
  bar(bar(u->screen,w-16,top,5,high,EDGE),0,(high-thumb)*(int)first/(int)(n-N57_SETTINGS_ROWS),5,thumb,LIGHT);
 }
 for(k=first;k<n && k<first+N57_SETTINGS_ROWS;k++){
  int y=top+(int)(k-first)*row,on,mid=(row-3-22)/2;const char *name,*value;char b[128];lv_obj_t *p,*o;
  if(entry[k]>=100){
   unsigned s=entry[k]-100;
   const char *head=s==0?say(m,"Display","Pantalla"):s==1?say(m,"Pop-ups","Avisos emergentes"):s==2?say(m,"Warning limits","Limites de aviso"):
     s==3?say(m,"Logging","Registro"):say(m,"Engine and screens","Motor y pantallas");
   const char *note=s==1?say(m,"While the monitor is closed","Con el monitor cerrado"):
     s==2?say(m,"Left or right to change","Izquierda o derecha para cambiar"):NULL;
   caps(label(u->screen,head,26,y+row-20,(w-48)/2,&lv_font_montserrat_14,CAPTION));
   if(note)righted(label(u->screen,note,w/2,y+row-20,w/2-26,&lv_font_montserrat_14,MUTED));
   continue;
  }
  value=setting(m,entry[k],&name,&on,b);
  p=panel(u->screen,24,y,w-48,row-3);
  lv_obj_set_style_bg_color(p,lv_color_hex(m->selected==entry[k]?SELECT:PANEL),0);
  o=label(p,name,18,mid,(w-48)/2,&lv_font_montserrat_20,TEXT);fit_caption(o);
  if(on>=0)on_off(p,w-48-SWITCH_W-16,(row-3-SWITCH_H)/2-1,on);
  else if(value){
   int off=entry[k]>=4 && entry[k]<=6 && m->limits[entry[k]-4]<=0;char arrows[160];
   if(entry[k]>=4 && entry[k]<=6 && m->selected==entry[k]){
    char text[128];snprintf(arrows,sizeof arrows,"<   %s   >",tr(display_text(value,spanish,text,sizeof text)));value=arrows;
   }
   o=righted(label(p,value,w/2-30,mid,w/2-36,&lv_font_montserrat_20,off?MUTED:CAPTION));fit_caption(o);
  }
  if(m->selected==entry[k]){lv_obj_t *mark=bar(p,0,0,5,row-5,HOT);lv_obj_set_style_radius(mark,0,0);}
 }
}
