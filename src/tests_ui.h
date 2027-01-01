/* The Tests page of the Monitor tab and the acceleration times. Included by ui.c. */
static const char *speed_unit(const N57Model *m){return in_miles(m)?"mph":"km/h";}
static void corner_speed(N57Ui *u,const N57Model *m){u->speed=corner_value(u,say(m,"Speed","Velocidad"),1);}
static void speed_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 char b[32];double speed=n57_speed(m,now);int known=speed>=0;
 if(known)snprintf(b,sizeof b,"%.0f %s",speed/(in_miles(m)?N57_KM_PER_MILE:1.0),speed_unit(m));else strcpy(b,"--");
 set_text(u->speed,b);set_color(u->speed,known?TEXT:MUTED);
}
static void run_name(const N57Model *m,const N57Timer *t,unsigned run,int unit,char b[32])
{
 snprintf(b,32,"%u-%u%s%s",n57_timer_mark(t->mph,run,0),n57_timer_mark(t->mph,run,N57_SPLITS),unit?" ":"",unit?speed_unit(m):"");
}
static void seconds(char b[16],float s){if(s>0)snprintf(b,16,"%.1f s",(double)s);else strcpy(b,"--");}
static lv_obj_t *fitted(lv_obj_t *p,const char *s,int x,int y,int w,const lv_font_t *const font[3],unsigned color)
{
 unsigned f;lv_point_t size;
 for(f=0;;f++){
  lv_txt_get_size(&size,s,font[f],0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(size.x<=w || f==2)break;
 }
 return raw_label(p,s,x,y+(font[0]->line_height-font[f]->line_height)*3/4,w,font[f],color);
}
static const lv_font_t *const card_font[]={&lv_font_montserrat_40,&lv_font_montserrat_28,&lv_font_montserrat_20,&lv_font_montserrat_14};
/* Two values with a caption on a card of the Tests page. */
static void card_pair(lv_obj_t *p,int w,int y,const char *const caption[2],const char *const value[2])
{
 int i,half=(w-40)/2;
 for(i=0;i<2;i++){
  fit_caption(label(p,caption[i],20+i*half,y,half-8,&n57_font_16,CAPTION));
  fitted(p,value[i],20+i*half,y+24,half-8,card_font+(w<380),TEXT);
 }
}
static void tests_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const N57Timer no_times;static const N57Check no_check;static const N57Pull no_pull;
 const N57Timer *t=m->timer?m->timer:&no_times;const N57Check *c=m->check?m->check:&no_check;const N57Pull *q=m->pull?m->pull:&no_pull;
 unsigned views[4],n=n57_tests(m,views),i;int gap=10,wide=u->width>=1100,two=n==4 && !wide,w=(u->width-48-(int)(two?1:n-1)*gap)/(int)(two?2:n),high=two?(bottom-top-8-gap)/2:bottom-top-8;
 wide_chip(u,say(m,"Back","Volver"),150,104,m->view_button>=n);
 if(n==1 && w>620)w=620;
 for(i=0;i<n;i++){
  int on=m->view_button==i,k;lv_obj_t *p=panel(u->screen,24+(int)(two?i%2:i)*(w+gap),top+(two?(int)(i/2)*(high+gap):0),w,high),*o;
  const char *title,*what,*small;const int two_y=two?82:high/2-32;char a[64],b[64],one[32],second[32],text[64];
  const char *caption[2],*value[2];
  caption[0]=a;caption[1]=b;value[0]=one;value[1]=second;
  lv_obj_set_style_bg_color(p,lv_color_hex(on?SELECT:PANEL),0);lv_obj_set_style_border_color(p,lv_color_hex(on?0x7fd4ff:EDGE),0);
  o=bar(p,0,0,w,3,ACCENT);lv_obj_set_style_radius(o,0,0);
  if(on){o=bar(p,0,0,5,high-2,HOT);lv_obj_set_style_radius(o,0,0);}
  if(views[i]==N57_VIEW_TIMES){
   title=say(m,"Acceleration","Aceleracion");small=say(m,"Best times","Mejores tiempos");
   what=t->mph?say(m,"0-60 and 60-130 mph, with your best times","0-60 y 60-130 mph, con tus mejores tiempos"):
     say(m,"0-100 and 100-200 km/h, with your best times","0-100 y 100-200 km/h, con tus mejores tiempos");
   for(k=0;k<2;k++){run_name(m,t,(unsigned)k,0,k?b:a);seconds(k?second:one,t->run[k].count?t->run[k].best[0]:0);}
   card_pair(p,w,two_y,caption,value);
  }else if(views[i]==N57_VIEW_CHECK){
   const N57CheckRecord *r=&c->record[0];unsigned looks=0;char date[16];
   title=say(m,"Engine check","Revisar motor");
   what=say(m,"Injectors, rail, boost and DPF at idle, 20 seconds","Inyectores, rail, turbo y DPF al ralenti, 20 segundos");
   if(!c->count){strcpy(text,say(m,"No earlier checks","Aun no hay revisiones"));strcpy(one,"--");}
   else{
    date_text(r->time,date);snprintf(text,sizeof text,"%s %s",say(m,"Last check","Ultima revision"),date);
    for(k=0;k<(int)N57_ITEMS;k++)looks+=r->look>>k&1u;
    if(looks)snprintf(one,sizeof one,"%u %s",looks,say(m,"to look at","por revisar"));else snprintf(one,sizeof one,"%s",say(m,"All good","Todo bien"));
   }
   small=text;
   fitted(p,tr(one),20,two?two_y+20:high/2-8,w-40,card_font+!wide,looks?RED:TEXT);
  }else if(views[i]==N57_VIEW_GEARBOX){
   title=say(m,"Gearbox","Caja de cambios");small=say(m,"Since the monitor was opened","Desde que se abrio el monitor");
   what=say(m,"Time in each gear, gear changes, slip and oil","Tiempo en cada marcha, cambios, patinaje y aceite");
   snprintf(a,sizeof a,"%s",say(m,"Gear changes","Cambios"));snprintf(b,sizeof b,"%s",say(m,"Hottest oil","Aceite max."));
   snprintf(one,sizeof one,"%u",m->book.changes);
   if(m->book.has_oil)with_unit(m,N57_OIL,(double)m->book.oil,second,sizeof second);else strcpy(second,"--");
   card_pair(p,w,two_y,caption,value);
  }else{
   title=say(m,"Pull recorder","Registro a fondo");small=say(m,"Highest of the last pull","Maximos del ultimo registro");
   what=say(m,"Ten seconds of hard acceleration as curves","Diez segundos a fondo en curvas");
   snprintf(a,sizeof a,"%s",say(m,"Boost (abs.)","Turbo (abs.)"));strcpy(b,"Rail");strcpy(one,"--");strcpy(second,"--");
   if(q->state==N57_PULL_DONE){
    if(q->n[N57_TRACE_BOOST])with_unit(m,N57_MAP,q->peak[N57_TRACE_BOOST],one,sizeof one);
    if(q->n[N57_TRACE_RAIL])with_unit(m,N57_RAIL,q->peak[N57_TRACE_RAIL],second,sizeof second);
   }
   card_pair(p,w,two_y,caption,value);
  }
  o=label(p,title,20,20,w-40,wide?&lv_font_montserrat_28:&lv_font_montserrat_20,TEXT);fit_caption(o);
  o=label(p,small,20,two?54:high/2-64,w-40,&n57_font_16,MUTED);fit_caption(o);
  if(two)continue;
  o=label(p,what,20,high-(wide?70:88),w-40,&n57_font_16,MUTED);
  lv_label_set_long_mode(o,LV_LABEL_LONG_WRAP);lv_obj_set_height(o,wide?46:68);
 }
}
/* Where a run stands on its bar, 0..1. */
static float run_part(const N57Timer *t,unsigned run,double speed)
{
 double from=n57_timer_mark(t->mph,run,0),to=n57_timer_mark(t->mph,run,N57_SPLITS),f=(speed-from)/(to-from);
 return f<0?0.0f:f>1?1.0f:(float)f;
}
static void run_page(N57Ui *u,const N57Model *m,const N57Timer *t,unsigned run,int top,int bottom)
{
 const N57Run *r=&t->run[run];int w=u->width,wide=w>=1100,high=bottom-top-8,left=wide?740:470,x=24+left+10,right=w-24-x,k,row=(high-52)/(int)N57_SPLITS;
 const lv_font_t *f=wide?&n57_font_100:&n57_font_72;int digits=high/2-(wide?74:60),track=left-56,colour;float ahead;
 char b[96];lv_obj_t *p,*o;
 run_name(m,t,run,1,b);p=card_box(u,b,24,top,left,high);lv_obj_set_width(lv_obj_get_child(p,-1),left/2-20);
 if(n57_timer_ahead(r,&ahead)){
  colour=ahead>=0?RUN_BEST:MUTED;
  snprintf(b,sizeof b,"%.1f s %s",(double)(ahead<0?-ahead:ahead),ahead>=0?say(m,"ahead of your best","por delante de tu mejor"):say(m,"behind your best","por detras de tu mejor"));
  o=righted(label(p,b,left/2-24,9,left/2+4,&n57_font_16,(unsigned)colour));fit_caption(o);
 }
 u->run_time=raw_label(p,"0.0",26,digits,left*6/10,f,TEXT);
 u->run_unit=raw_label(p,"s",26,digits+f->line_height-32,40,&lv_font_montserrat_28,MUTED);
 u->run_speed=righted(raw_label(p,"",left/2+60,digits+f->line_height-(wide?50:32),left/2-88,wide?&lv_font_montserrat_48:&lv_font_montserrat_28,CAPTION));
 o=bar(p,28,high-78,track,24,SEG_OFF);lv_obj_set_style_radius(o,0,0);
 u->run_bar=bar(p,28,high-78,2,24,RED);lv_obj_set_style_radius(u->run_bar,0,0);
 for(k=0;k<=(int)N57_SPLITS;k++){
  int at=28+(int)((float)track*run_part(t,run,n57_timer_mark(t->mph,run,(unsigned)k)));
  snprintf(b,sizeof b,"%u",n57_timer_mark(t->mph,run,(unsigned)k));
  o=raw_label(p,b,k?k==(int)N57_SPLITS?at-60:at-30:at,high-44,60,&n57_font_16,MUTED);
  if(k)lv_obj_set_style_text_align(o,k==(int)N57_SPLITS?LV_TEXT_ALIGN_RIGHT:LV_TEXT_ALIGN_CENTER,0);
 }
 p=card_box(u,say(m,"Splits","Parciales"),x,top,right,high);lv_obj_set_width(lv_obj_get_child(p,-1),right*2/5-20);fit_caption(lv_obj_get_child(p,-1));
 fit_caption(righted(label(p,say(m,"This run","Ahora"),right*2/5,11,right*3/10-12,&lv_font_montserrat_14,CAPTION)));
 fit_caption(righted(label(p,say(m,"Best","Mejor"),right*7/10,11,right*3/10-20,&lv_font_montserrat_14,MUTED)));
 for(k=0;k<(int)N57_SPLITS;k++){
  int y=38+k*row,mid=y+(row-24)/2;
  bar(p,16,y,right-32,1,EDGE);
  snprintf(b,sizeof b,wide?"%u %s":"%u",n57_timer_mark(t->mph,run,(unsigned)k+1u),speed_unit(m));raw_label(p,b,16,mid,right*2/5,&lv_font_montserrat_20,MUTED);
  if(k<(int)r->passed)snprintf(b,sizeof b,"%.1f",(double)r->split[k]);else strcpy(b,"--");
  righted(raw_label(p,b,right*2/5,mid,right*3/10-12,&lv_font_montserrat_20,k<(int)r->passed?TEXT:MUTED));
  if(r->count && r->best_split[k]>0)snprintf(b,sizeof b,"%.1f",(double)r->best_split[k]);else strcpy(b,"--");
  righted(raw_label(p,b,right*7/10,mid,right*3/10-20,&lv_font_montserrat_20,MUTED));
 }
}
static void times_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 static const N57Timer none;const N57Timer *t=m->timer?m->timer:&none;int w=u->width,wide=w>=1100,high=bottom-top-8,half=(w-58)/2,i,running=n57_timer_running(t);
 int from=wide?210:190;
 wide_chip(u,say(m,"Back","Volver"),from,104,m->view_button==0);
 wide_chip(u,m->times_armed?say(m,"Press again","Pulsa otra vez"):say(m,"Clear times","Borrar tiempos"),from+114,wide?190:150,m->view_button==1);
 if(m->times_armed)lv_obj_set_style_text_color(lv_obj_get_child(lv_obj_get_child(u->screen,-1),-1),lv_color_hex(RED),0);
 if(running>=0){corner_signal(u,N57_RPM,1);run_page(u,m,t,(unsigned)running,top,bottom);return;}
 corner_speed(u,m);
 if(wide)u->run_every=label(u->screen,"",from+320,13,300,&n57_font_16,MUTED);
 for(i=0;i<2;i++){
  const N57Run *r=&t->run[i];int x=24+i*(half+10),list=wide?170:104,lx=half-list-20,k,row=36,y=high-16-4*row;char b[64];
  lv_obj_t *p;const lv_font_t *f=wide?&n57_font_72:&lv_font_montserrat_48;lv_point_t size;
  run_name(m,t,(unsigned)i,1,b);p=card_box(u,b,x,top,half,high);lv_obj_set_width(lv_obj_get_child(p,-1),half-32);
  label(p,say(m,"Best","Mejor"),20,high/2-96,lx-30,&n57_font_16,RUN_BEST);
  if(r->count)snprintf(b,sizeof b,"%.1f",(double)r->best[0]);else strcpy(b,"--");
  raw_label(p,b,20,high/2-62,lx-24,f,r->count?TEXT:MUTED);
  lv_txt_get_size(&size,b,f,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(r->count)raw_label(p,"s",20+size.x+8,high/2-62+f->line_height-(wide?30:38),24,&lv_font_montserrat_28,MUTED);
  if(r->last>0)snprintf(b,sizeof b,"%s %.1f s",say(m,"Last run","Ultima"),(double)r->last);
  else strcpy(b,say(m,"No runs yet","Aun sin tiempos"));
  fit_caption(label(p,b,20,high/2+12,lx-26,&lv_font_montserrat_20,MUTED));
  u->run_note[i]=label(p,"",20,high-60,lx-26,&n57_font_16,TEXT);
  lv_label_set_long_mode(u->run_note[i],LV_LABEL_LONG_WRAP);lv_obj_set_height(u->run_note[i],44);
  fit_caption(label(p,say(m,"Next best","Siguientes"),lx,y-26,list,&n57_font_16,MUTED));
  for(k=1;k<(int)N57_BESTS;k++){
   bar(p,lx,y+(k-1)*row,list,1,EDGE);
   snprintf(b,sizeof b,"%d",k+1);raw_label(p,b,lx,y+(k-1)*row+7,24,&lv_font_montserrat_20,MUTED);
   seconds(b,(unsigned)k<r->count?r->best[k]:0);righted(raw_label(p,b,lx+24,y+(k-1)*row+7,list-24,&lv_font_montserrat_20,(unsigned)k<r->count?TEXT:MUTED));
  }
 }
}
static void times_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 const N57Timer *t=m->timer;char b[96];int run=t?n57_timer_running(t):-1,i;
 if(u->run_time && run>=0){
  double speed=(double)t->speed/(t->mph?N57_KM_PER_MILE:1.0);lv_point_t size;int full=lv_obj_get_width(lv_obj_get_parent(u->run_bar))-56,wide;
  const lv_font_t *f=lv_obj_get_style_text_font(u->run_time,0);
  snprintf(b,sizeof b,"%.1f",(double)n57_timer_now(t,(unsigned)run,now));
  if(strcmp(lv_label_get_text(u->run_time),b)){
   lv_label_set_text(u->run_time,b);
   lv_txt_get_size(&size,b,f,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   wide=(int)lv_obj_get_style_x(u->run_time,0)+size.x+10;
   if((int)lv_obj_get_style_x(u->run_unit,0)!=wide)lv_obj_set_x(u->run_unit,(lv_coord_t)wide);
  }
  snprintf(b,sizeof b,"%.0f %s",speed,speed_unit(m));if(strcmp(lv_label_get_text(u->run_speed),b))lv_label_set_text(u->run_speed,b);
  wide=(int)((float)full*run_part(t,(unsigned)run,speed));if(wide<2)wide=2;
  if((int)lv_obj_get_style_width(u->run_bar,0)!=wide)lv_obj_set_width(u->run_bar,(lv_coord_t)wide);
  return;
 }
 if(!u->run_note[0])return;
 {
  int fresh=t && t->state!=N57_TIMER_NO_SPEED && (t->state==N57_TIMER_READY || (uint32_t)(now-t->at)<N57_PLACE_MS);
  const char *none=say(m,"No speed from the car yet","El coche aun no da velocidad");
  char start[96];
  set_text(u->run_note[0],!fresh?none:t->state==N57_TIMER_READY?say(m,"Ready: drive off","Listo: arranca"):say(m,"Stop to start a new run","Para el coche para empezar"));
  set_color(u->run_note[0],fresh && t->state==N57_TIMER_READY?0x7fd4ff:TEXT);
  i=t?(int)n57_timer_mark(t->mph,N57_RUN_ROLLING,0):100;
  if(!fresh)strcpy(start,none);
  else snprintf(start,sizeof start,"%s %d %s",(double)t->speed/(t->mph?N57_KM_PER_MILE:1.0)<i?say(m,"Starts by itself at","Empieza solo a"):
    say(m,"For a new run, slow down below","Para otra vez, baja de"),i,speed_unit(m));
  set_text(u->run_note[1],start);set_color(u->run_note[1],TEXT);
  if(u->run_every){
   if(t && t->every)snprintf(b,sizeof b,"%s %.1f s",say(m,"Speed updates every","Velocidad cada"),(double)t->every/1000.0);else b[0]=0;
   set_text(u->run_every,b);
  }
 }
}
