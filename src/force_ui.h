/* The G-force layout of the Live tab: the car with the speed of each wheel, the g-meter in the middle, and steering,
 * brake pressure and the highest values. Included by ui.c. */
/* What changes the drawing, not only its numbers. */
static unsigned force_state(const N57Ui *u,const N57Model *m,uint32_t now)
{
 if(m->page!=N57_DRIVE || m->layout!=N57_GFORCE)return 0;
 return 1u+(u->warnings&(N57_WARN_COOLANT|N57_WARN_OIL)?2u:0u)+(n57_cold(m,m->available&N57_BIT(N57_OIL)?N57_OIL:N57_COOLANT,now)?4u:0u);
}
static const char *side_name(int left)
{
 static const char *const names[N57_LANGS][2]={[N57_LANG_EN]={"left","right"},[N57_LANG_ES]={"izquierda","derecha"},[N57_LANG_DE]={"links","rechts"},
  [N57_LANG_FR]={"gauche","droite"},[N57_LANG_IT]={"sinistra","destra"},[N57_LANG_NL]={"links","rechts"},[N57_LANG_PT]={"esquerda","direita"},
  [N57_LANG_PL]={"w lewo","w prawo"},[N57_LANG_RU]={"влево","вправо"}};
 const char *s=names[n57_language%N57_LANGS][!left];return s?s:names[N57_LANG_EN][!left];
}
/* Two rings at 0.8 and 1.2 g. from, to: degrees clockwise from the top. */
static void ring_draw(lv_event_t *event)
{
 static const struct {short inner,from,to,width,kind;} arc[]={
  {0,46,134,2,0},{0,226,314,2,0},{0,16,40,2,1},{0,320,344,2,1},{0,140,220,2,1},
  {1,20,34,2,0},{1,326,340,2,0},{1,144,216,2,0},{2,50,86,13,2},{2,94,130,13,2},{2,230,266,13,2},{2,274,310,13,2}};
 const N57Ui *u=lv_event_get_user_data(event);lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(event);lv_area_t box;lv_point_t c;unsigned i;
 int r=u->force.r,inner=r*2/3,far=r*178/150;const unsigned color[3]={IS_RED?0xd9aca4:0xa9cfe2,IS_RED?0x6b3a30:0x35607a,IS_RED?0x5a150d:0x1f4a66};
 lv_obj_get_coords(lv_event_get_target(event),&box);c.x=(lv_coord_t)(box.x1+far+2);c.y=(lv_coord_t)(box.y1+far+2);
 {const int line[][4]={{-far,0,far,0},{0,-far,0,-r-10},{0,-r+12,0,-inner-10},{0,-inner+12,0,far}};
  for(i=0;i<4;i++){
   lv_draw_line_dsc_t d;lv_point_t a,b;lv_draw_line_dsc_init(&d);d.width=2;d.color=lv_color_hex(color[1]);
   a.x=(lv_coord_t)(c.x+line[i][0]);a.y=(lv_coord_t)(c.y+line[i][1]);b.x=(lv_coord_t)(c.x+line[i][2]);b.y=(lv_coord_t)(c.y+line[i][3]);
   if(a.y<=b.y)lv_draw_line(ctx,&d,&a,&b);
  }}
 for(i=0;i<sizeof arc/sizeof *arc;i++){
  lv_draw_arc_dsc_t d;lv_draw_arc_dsc_init(&d);d.width=(lv_coord_t)(arc[i].width>2?r*13/150:2);d.color=lv_color_hex(color[arc[i].kind]);
  lv_draw_arc(ctx,&d,&c,(uint16_t)(arc[i].inner?inner:r),(uint16_t)((arc[i].from+270)%360),(uint16_t)((arc[i].to+270)%360));
 }
}
static lv_obj_t *slim_bar(lv_obj_t *p,int x,int y,int w)
{
 lv_obj_t *o=bar(p,x,y,w,6,SEG_OFF);lv_obj_set_style_radius(o,1,0);
 o=bar(p,x,y,1,6,RED);lv_obj_set_style_radius(o,1,0);return o;
}
static void force_page(N57Ui *u,const N57Model *m,uint32_t now,int top,int bottom)
{
 static const char *const best[][2]={{"Braking","Frenada"},{"Accel.","Aceler."},{"Left bend","Curva izq."},{"Right bend","Curva der."}};
 int w=u->width,wide=w>=1100,high=bottom-top-8,h=(high-20)/3,col=wide?332:200,x=w-24-col,i,r=wide?112:84,far=r*178/150,cx=w/2,cy=top+far-(wide?0:2);
 int cw=wide?CAR_LARGE_W:CAR_SMALL_W,ch=wide?CAR_LARGE_H:CAR_SMALL_H,car_x=wide?212-cw/2:76,car_y=top+(high-ch)/2,side=wide?88:58;unsigned state=force_state(u,m,now);
 const lv_font_t *f=wide?&lv_font_montserrat_40:&lv_font_montserrat_28,*middle=wide?&lv_font_montserrat_28:&lv_font_montserrat_20,*small=wide?&n57_font_16:&lv_font_montserrat_14;
 lv_obj_t *o,*p;char b[48];
 corner_signal(u,N57_RPM,0);corner_speed(u,m);
 /* the car */
 car_draw(wide,state&2u?CAR_HOT:state&4u?CAR_COLD:CAR_WARM);
 for(i=0;i<4;i++){
  int right=i&1,rear=i>>1,ww=cw*16/184,wh=ch*58/366,wx=car_x+(right?cw*160/184:cw*8/184),wy=car_y+ch*(rear?248:54)/366;
  int lx=right?car_x+cw+(wide?8:6):car_x-(wide?8:6)-side,y=wy-(wide?4:8);
  o=bar(u->screen,wx,wy,ww,wh,CAPTION);lv_obj_set_style_radius(o,5,0);art(o);
  u->force.wheel[i]=raw_label(u->screen,"--",lx,y,side,middle,TEXT);o=raw_label(u->screen,speed_unit(m),lx,y+middle->line_height+2,side,small,MUTED);
  if(!right){righted(u->force.wheel[i]);righted(o);}
 }
 o=lv_img_create(u->screen);art(o);lv_img_set_src(o,&car_image);lv_obj_set_pos(o,car_x,car_y);
 /* the g-meter, and its number below */
 u->force.r=r;u->force.cx=cx;u->force.cy=cy;
 o=lv_obj_create(u->screen);lv_obj_remove_style_all(o);art(o);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_set_pos(o,cx-far-2,cy-far-2);lv_obj_set_size(o,2*far+4,2*far+4);lv_obj_add_event_cb(o,ring_draw,LV_EVENT_DRAW_MAIN,u);u->force.ring=o;
 centred(raw_label(u->screen,"1.2 g",cx-35,cy-r-small->line_height/2,70,small,TEXT));
 centred(raw_label(u->screen,"0.8 g",cx-35,cy-r*2/3-small->line_height/2,70,small,TEXT));
 i=wide?18:14;u->force.dot=bar(u->screen,cx-i/2,cy-i/2,i,i,HOT);art(u->force.dot);lv_obj_add_flag(u->force.dot,LV_OBJ_FLAG_HIDDEN);
 i=cy+far+(wide?10:16);
 u->force.value=add_pair(u,say(m,"G-force","Fuerza G"),"g",cx,i,wide?240:200,f)->value;
 u->force.max=centred(raw_label(u->screen,"",cx-(wide?180:130),i+20+f->line_height+(wide?2:0),wide?360:260,small,0xffc247));
 /* the cards */
 p=card_box(u,say(m,"Steering","Direccion"),x,top,col,h);
 u->force.steer=raw_label(p,"--",16,(h-f->line_height)/2+3,col-30,f,TEXT);lv_obj_set_user_data(u->force.steer,NULL);
 u->force.steer_x=16;u->force.steer_w=col-32;u->force.steer_bar=slim_bar(p,16,h-18,col-32);
 o=bar(p,col/2-1,h-22,2,14,TEXT);lv_obj_set_style_radius(o,0,0);
 p=card_box(u,say(m,"Brake pressure","Presion de freno"),x,top+h+10,col,h);
 u->force.brake=raw_label(p,"--",16,(h-f->line_height)/2+3,col-30,f,TEXT);
 u->force.brake_w=col-32;u->force.brake_bar=slim_bar(p,16,h-18,col-32);
 snprintf(b,sizeof b,"%s",say(m,"Highest, g","Maximos, g"));
 p=card_box(u,b,x,top+2*(h+10),col,h);
 for(i=0;i<4;i++){
  int half=(col-32)/2,lx=wide?16+(i%2)*(half+8):16,ly=wide?40+(i/2)*32:29+i*21,lw=wide?half-8:col-32;const lv_font_t *v=wide?&lv_font_montserrat_20:&n57_font_16;
  fit_caption(label(p,best[i][m->spanish!=0],lx,ly+(wide?3:1),lw-(wide?50:44),small,MUTED));
  u->force.top[i]=righted(raw_label(p,"--",lx+lw-50,ly,50,v,TEXT));
 }
}
static void put_text(lv_obj_t *o,const char *s){if(strcmp(lv_label_get_text(o),s))lv_label_set_text(o,s);}
static void put_bar(lv_obj_t *o,int x,int w)
{
 if(w<1)w=1;
 if((int)lv_obj_get_style_x(o,0)!=x)lv_obj_set_x(o,(lv_coord_t)x);
 if((int)lv_obj_get_style_width(o,0)!=w)lv_obj_set_width(o,(lv_coord_t)w);
}
static void force_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 const N57Dyn *d=&m->dyn;char b[64];int i,lat=n57_dyn_fresh(m,N57_DYN_LAT,now),lon=n57_dyn_fresh(m,N57_DYN_LON,now),live=lat || lon;
 const float per=in_miles(m)?(float)(1.0/N57_KM_PER_MILE):1.0f;double gx=lat?(double)d->lat:0,gy=lon?(double)d->lon:0,g=sqrt(gx*gx+gy*gy);
 /* The dot goes where the body is pushed: up when braking, to the right in a left bend. */
 {float x=glide(&u->force.x,(float)gx,live,u->ease,now),y=glide(&u->force.y,(float)gy,live,u->ease,now),far=(float)sqrt((double)(x*x+y*y)),unit=(float)u->force.r/1.2f;
  int half=(int)lv_obj_get_style_width(u->force.dot,0)/2,px,py;
  if(far>1.35f){x*=1.35f/far;y*=1.35f/far;}
  px=u->force.cx-half+(int)floor((double)(x*unit)+0.5);py=u->force.cy-half+(int)floor((double)(y*unit)+0.5);
  if((int)lv_obj_get_style_x(u->force.dot,0)!=px || (int)lv_obj_get_style_y(u->force.dot,0)!=py)lv_obj_set_pos(u->force.dot,(lv_coord_t)px,(lv_coord_t)py);
  if(live==(int)lv_obj_has_flag(u->force.dot,LV_OBJ_FLAG_HIDDEN)){if(live)lv_obj_clear_flag(u->force.dot,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(u->force.dot,LV_OBJ_FLAG_HIDDEN);}}
 if(u->force.value){
  if(live)snprintf(b,sizeof b,"%.2f",g);else strcpy(b,"--");
  put_text(u->force.value,b);set_color(u->force.value,live?TEXT:MUTED);
  if(!live && (m->dyn_note[0] || (m->dyn.has&N57_DYN_NONE)))snprintf(b,sizeof b,"%s  %s",tr(say(m,"No data","Sin datos")),m->dyn_note);
  else if(m->g_top[N57_TOP_ALL]>0.005f)snprintf(b,sizeof b,"max %.2f",(double)m->g_top[N57_TOP_ALL]);else b[0]=0;
  put_text(u->force.max,b);set_color(u->force.max,live || !(m->dyn_note[0] || (m->dyn.has&N57_DYN_NONE))?0xffc247:MUTED);
 }
 for(i=0;i<4;i++){
  int on=n57_dyn_fresh(m,N57_DYN_WHEELS,now);
  if(on)snprintf(b,sizeof b,"%.0f",(double)(d->wheel[i]*per));else strcpy(b,"--");
  put_text(u->force.wheel[i],b);set_color(u->force.wheel[i],on?TEXT:MUTED);
  if(m->g_top[N57_TOP_BRAKE+i]>0.005f)snprintf(b,sizeof b,"%.2f",(double)m->g_top[N57_TOP_BRAKE+i]);else strcpy(b,"--");
  put_text(u->force.top[i],b);
 }
 {int on=n57_dyn_fresh(m,N57_DYN_STEER,now),turn=on?(int)floor((double)d->steer+0.5):0,half=u->force.steer_w/2,len;
  const lv_font_t *f=u->width>=1100?&lv_font_montserrat_40:&lv_font_montserrat_28;
  if(!on)strcpy(b,"--");else if(!turn)strcpy(b,"0\xc2\xb0");else snprintf(b,sizeof b,"%d\xc2\xb0 %s",turn<0?-turn:turn,side_name(turn>0));
  put_raw(u->force.steer,f,b);set_color(u->force.steer,on?TEXT:MUTED);
  len=(turn<0?-turn:turn)*half/180;if(len>half)len=half;
  put_bar(u->force.steer_bar,u->force.steer_x+(turn>0?half-len:half),len);
  on=n57_dyn_fresh(m,N57_DYN_BRAKE,now);
  if(on)snprintf(b,sizeof b,"%.0f %s",n57_convert(m,N57_OIL_BAR,(double)d->brake),n57_display_unit(m,N57_OIL_BAR));else strcpy(b,"--");
  put_raw(u->force.brake,f,b);set_color(u->force.brake,on?TEXT:MUTED);
  len=on?(int)(d->brake*(float)u->force.brake_w/120.0f):0;put_bar(u->force.brake_bar,16,len>u->force.brake_w?u->force.brake_w:len);}
}
