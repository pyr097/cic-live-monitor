/* The Monitor tab: equal cards with a large number, and the editor for what is on it. Included by ui.c. */
static void wide_chip(N57Ui *u,const char *text,int x,int w,int on)
{
 lv_obj_t *p=panel(u->screen,x,6,w,34),*t;
 lv_obj_set_style_bg_color(p,lv_color_hex(on?SELECT:PANEL),0);
 lv_obj_set_style_border_color(p,lv_color_hex(on?0x7fd4ff:EDGE),0);
 if(on){lv_obj_t *mark=bar(p,0,0,5,32,HOT);lv_obj_set_style_radius(mark,0,0);}
 t=label(p,text,0,6,w-2,&n57_font_16,TEXT);lv_obj_set_style_text_align(t,LV_TEXT_ALIGN_CENTER,0);
}
static void monitor_chip(N57Ui *u,const char *text,int x,int on){wide_chip(u,text,x,104,on);}
static void monitor_cards(N57Ui *u,const N57Model *m,int top,int bottom)
{
 unsigned ids[N57_PAGE_SLOTS],count=n57_page_signals(m,N57_ENGINE,ids),i;
 int w=u->width,wide=w>=1100,cols,rows,cw,ch;
 unsigned buttons=1u+(unsigned)n57_has_check(m);
 monitor_chip(u,m->spanish?"Editar":"Edit",150,m->mon_at==0);
 if(buttons==2)wide_chip(u,m->spanish?"Revisar motor":"Engine check",264,190,m->mon_at==1);
 if(!count)return;
 cols=count<=3?(int)count:count<=8?4:(wide?5:4);rows=((int)count+cols-1)/cols;
 cw=(w-40)/cols;ch=(bottom-top)/rows;
 for(i=0;i<count;i++){
  unsigned id=ids[i];int tall=ch>=100,on=m->mon_at==i+buttons;
  const lv_font_t *f=!wide?&lv_font_montserrat_28:(ch>=80?&lv_font_montserrat_40:&lv_font_montserrat_28);
  lv_obj_t *p=panel(u->screen,24+(int)(i%(unsigned)cols)*cw,top+(int)(i/(unsigned)cols)*ch,cw-8,ch-8),*o;
  if(on){lv_obj_set_style_bg_color(p,lv_color_hex(SELECT),0);lv_obj_set_style_border_color(p,lv_color_hex(0x7fd4ff),0);}
  o=bar(p,0,0,cw-8,3,ACCENT);lv_obj_set_style_radius(o,0,0);
  caps(label(p,n57_definition[id].name,12,8,cw-32,&lv_font_montserrat_14,CAPTION));
  u->values[id]=label(p,"--",12,tall?(ch-8-f->line_height)/2+4:ch-8-f->line_height-2,cw-(tall?32:96),f,TEXT);
  u->value_fonts[id]=f;
  o=label(p,n57_display_unit(m,id),cw-108,ch-30,88,&lv_font_montserrat_14,MUTED);
  lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);
 }
}
/* Every value this car has, the shown ones first and numbered. */
static void monitor_editor(N57Ui *u,const N57Model *m,int top,int bottom)
{
 int w=u->width,wide=w>=1100,cols=wide?5:4,rows=((int)m->arr_n+cols-1)/cols,cw=(w-40)/cols,ch;
 unsigned i;lv_obj_t *o;
 monitor_chip(u,m->spanish?"Listo":"Done",210,m->edit_at==0);
 monitor_chip(u,m->spanish?"Original":"Reset",322,m->edit_at==1);
 o=label(u->screen,m->edit_held?(m->spanish?"Girar: mover   Pulsar: soltar":"Turn: move   Press: drop"):
    (m->spanish?"Pulsar: coger   Atras: guardar":"Press: pick up   Back: save"),
    w-(wide?360:300),13,wide?340:288,&lv_font_montserrat_14,TEXT);
 lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);
 if(!rows)return;
 ch=(bottom-top)/rows;if(ch>56)ch=56;
 for(i=0;i<m->arr_n;i++){
  unsigned id=m->arr[i];int shown=i<m->arr_shown,on=m->edit_at==i+2,held=on && m->edit_held;char place[8];
  lv_obj_t *p=panel(u->screen,24+(int)(i%(unsigned)cols)*cw,top+(int)(i/(unsigned)cols)*ch,cw-8,ch-6);
  int mid=(ch-6-18)/2-1;
  lv_obj_set_style_bg_color(p,lv_color_hex(on?SELECT:(shown?PANEL:PANEL2)),0);
  lv_obj_set_style_border_color(p,lv_color_hex(held?HOT:(on?0x7fd4ff:EDGE)),0);
  if(held)lv_obj_set_style_border_width(p,2,0);
  snprintf(place,sizeof place,shown?"%u":"-",i+1);
  raw_label(p,place,10,mid,26,&lv_font_montserrat_14,shown?AMBER:MUTED);
  fit_caption(label(p,n57_definition[id].name,38,mid,cw-50,&lv_font_montserrat_14,shown?TEXT:MUTED));
 }
}
