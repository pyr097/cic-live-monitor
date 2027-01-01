/* The Intake and EGR page behind the DPF tab: the way of the air through a diesel engine, with what each flap does and
 * what the ECU wants of it. It says what the ECU reads, not whether something is broken. Included by ui.c. */
typedef struct {short x1,y1,x2,y2,hot;} Pipe;
static const Pipe pipes[2][5]={ /* from the cooler end of the picture to the hot one; the first two cross the page */
 {{520,120,520,350,1},{520,350,908,350,1},{908,120,908,350,1},{200,120,790,120,0},{840,120,1200,120,1}},
 {{274,112,274,338,1},{274,338,506,338,1},{506,112,506,338,1},{110,112,426,112,0},{480,112,700,112,1}}};
typedef struct {short x,y,dx,dy,hot;} Arrow;
static const Arrow arrows[2][8]={
 {{248,120,1,0,0},{490,120,1,0,0},{552,120,1,0,0},{1078,120,1,0,1},{908,222,0,1,1},{706,350,-1,0,1},{520,222,0,-1,1},{0,0,0,0,0}},
 {{133,112,1,0,0},{274,214,0,-1,1},{506,214,0,1,1},{403,338,-1,0,1},{645,112,1,0,1},{0,0,0,0,0},{0,0,0,0,0},{0,0,0,0,0}}};
static void pipes_draw(lv_event_t *event)
{
 const N57Ui *u=lv_event_get_user_data(event);lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(event);int small=u->width<1100,pass,i,k;
 const unsigned hot=0xb5432f,cold=pal->pipe,hot_arrow=RED,cold_arrow=IS_RED?RUN_BEST:CAPTION;
 for(pass=0;pass<2;pass++)for(i=0;i<5;i++){ /* first the walls of all, then the insides: they open into each other */
  const Pipe *p=&pipes[small][i];lv_draw_rect_dsc_t d;lv_area_t a;int half=pass?8:11;
  lv_draw_rect_dsc_init(&d);d.bg_opa=LV_OPA_COVER;d.bg_color=lv_color_hex(pass?BG:p->hot?hot:IS_RED?0xa8742c:cold);
  a.x1=(lv_coord_t)(p->x1-(p->x1==p->x2 || i==1?half:0));a.x2=(lv_coord_t)(p->x2+(p->x1==p->x2 || i==1?half:0));
  a.y1=(lv_coord_t)(p->y1-(p->y1==p->y2?half:0));a.y2=(lv_coord_t)(p->y2+(p->y1==p->y2?half:0));
  lv_draw_rect(ctx,&d,&a);
 }
 for(i=0;i<8 && arrows[small][i].x;i++)for(k=-7;k<=3;k+=10){
  const Arrow *q=&arrows[small][i];lv_draw_line_dsc_t d;lv_point_t a,b,c;int x=q->x+q->dx*k,y=q->y+q->dy*k;
  lv_draw_line_dsc_init(&d);d.width=3;d.color=lv_color_hex(q->hot?hot_arrow:cold_arrow);
  a.x=(lv_coord_t)(x-q->dx*3-q->dy*5);a.y=(lv_coord_t)(y-q->dy*3-q->dx*5);b.x=(lv_coord_t)(x+q->dx*3);b.y=(lv_coord_t)(y+q->dy*3);
  c.x=(lv_coord_t)(x-q->dx*3+q->dy*5);c.y=(lv_coord_t)(y-q->dy*3+q->dx*5);
  lv_draw_line(ctx,&d,&a,&b);lv_draw_line(ctx,&d,&b,&c);
 }
}
static const char *air_name(const N57Model *m,unsigned id)
{
 switch(id){
 case N57_FLAP:return say(m,"Throttle","Mariposa");
 case N57_VANES:return "Turbo";
 default:return live_name(id);
 }
}
static void air_card(N57Ui *u,const N57Model *m,unsigned id,unsigned target,int x,int y,int w,int h)
{
 int wide=u->width>=1100,pad=wide?14:9,tall=h>135;const lv_font_t *f=w>=(wide?150:110)?(wide?&lv_font_montserrat_40:&lv_font_montserrat_28):&lv_font_montserrat_28;
 const lv_font_t *small=wide?&n57_font_16:&lv_font_montserrat_14;lv_obj_t *p,*o;int line=tall?(wide?88:80):(wide?78:72);
 if(!(m->available>>id&1u))return;
 p=panel(u->screen,x,y,w,h);o=bar(p,0,0,w,3,ACCENT);lv_obj_set_style_radius(o,0,0);
 caps(label(p,air_name(m,id),pad,9,w-2*pad,&lv_font_montserrat_14,CAPTION));
 u->values[id]=raw_label(p,"--",pad,(tall?34:31)+(f==&lv_font_montserrat_40?0:5),w-2*pad-(wide?30:24),f,TEXT);u->value_fonts[id]=f;
 {const lv_font_t *unit=wide?&lv_font_montserrat_20:&lv_font_montserrat_14;const char *s=overview_unit(m,id);lv_point_t size;
  lv_txt_get_size(&size,s,unit,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  tail(u,u->values[id],raw_label(p,s,pad,lv_obj_get_style_y(u->values[id],0)+(f->line_height-f->base_line)-(unit->line_height-unit->base_line),size.x+2,unit,MUTED));}
 if(target<N57_SIGNALS && (m->available>>target&1u)){
  unsigned k=0;while(u->flow[k].text)k++;
  u->flow[k].id=id;u->flow[k].target=target;u->flow[k].text=raw_label(p,"",pad,line,w-2*pad,small,MUTED);
  if(target!=N57_COOLANT){
   level(u,p,id,pad,h-17,w-2*pad,6,0,id==N57_BOOST?(float)n57_convert(m,id,2.5):100);u->bar_min[id]=0;
   lv_obj_set_style_bg_color(u->bars[id],lv_color_hex(SEG_OFF),LV_PART_MAIN);lv_obj_set_style_bg_color(u->bars[id],lv_color_hex(RED),LV_PART_INDICATOR);
   u->flow[k].bar=u->bars[id];u->flow[k].mark=bar(p,pad,h-21,3,14,TEXT);lv_obj_set_style_radius(u->flow[k].mark,0,0);u->flow[k].x=pad;u->flow[k].w=w-2*pad;
   lv_obj_add_flag(u->flow[k].mark,LV_OBJ_FLAG_HIDDEN);
  }
 }
}
static void air_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 /* air, throttle, swirl, turbo, exhaust; boost, valve, cooler, intake: left and width of each */
 static const short at[2][9][2]={{{24,200},{272,200},{572,184},{932,132},{1096,160},{24,270},{400,270},{742,250},{1036,220}},
  {{16,104},{146,114},{290,118},{522,112},{658,126},{16,166},{190,198},{414,186},{616,168}}};
 static const unsigned id[9]={N57_MAF,N57_FLAP,N57_SWIRL,N57_VANES,N57_EGT,N57_BOOST,N57_EGR,N57_EGR_T,N57_IAT},
  target[9]={N57_SIGNALS,N57_FLAP_TARGET,N57_SWIRL_TARGET,N57_VANES_TARGET,N57_SIGNALS,N57_BOOST_TARGET,N57_EGR_TARGET,N57_COOLANT,N57_SIGNALS};
 int wide=u->width>=1100,i;lv_obj_t *o,*p;
 u->air=1;
 o=lv_obj_create(u->screen);lv_obj_remove_style_all(o);art(o);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_set_pos(o,0,top);lv_obj_set_size(o,u->width,bottom-top);lv_obj_add_event_cb(o,pipes_draw,LV_EVENT_DRAW_MAIN,u);
 for(i=0;i<9;i++)air_card(u,m,id[i],target[i],at[!wide][i][0],i<5?56:262,at[!wide][i][1],i<5?128:152);
 /* the engine */
 p=panel(u->screen,wide?778:420,wide?62:64,wide?98:72,wide?116:100);lv_obj_set_style_radius(p,8,0);lv_obj_set_style_border_color(p,lv_color_hex(IS_RED?RUN_BEST:CAPTION),0);
 {int n=!strcmp(m->identity,"")?6:(m->available&N57_BIT(N57_CORR5)?6:4),across=n/2,r=wide?10:8;
  for(i=0;i<n;i++){
   int w=wide?98:72,h=wide?116:100,step=wide?26:20,cx=w/2+(2*(i%across)-across+1)*step/2-1,cy=h/2+(i<across?-1:1)*(wide?22:18)-1;
   o=bar(p,cx-r-1,cy-r-1,2*r+2,2*r+2,BG);lv_obj_set_style_border_width(o,2,0);lv_obj_set_style_border_color(o,lv_color_hex(LINE),0);
  }}
}
static void air_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned i;
 for(i=0;i<6 && u->flow[i].text;i++){
  unsigned id=u->flow[i].id,target=u->flow[i].target;int ok=n57_valid(m,target,now);double v=0;char b[96];const char *word=target==N57_COOLANT?say(m,"Coolant","Refrigerante"):say(m,"Target","Objetivo");
  if(ok){
   v=m->sample[target].value;
   if(target==N57_BOOST_TARGET){ok=n57_valid(m,N57_BARO,now);v=(v-m->sample[N57_BARO].value)/1000.0;}
   v=n57_convert(m,id==N57_BOOST?N57_BOOST:target,v);
  }
  if(ok)snprintf(b,sizeof b,"%s %.*f %s",tr(word),id==N57_BOOST?n57_decimals(m,N57_BOOST):0,v,n57_display_unit(m,id));else snprintf(b,sizeof b,"%s --",tr(word));
  if(ok && too_wide(u->flow[i].text,b))snprintf(b,sizeof b,"%.4s. %.0f %s",tr(word),v,n57_display_unit(m,id));
  put_text(u->flow[i].text,b);
  if(u->flow[i].mark){
   double f=v/(double)u->bar_max[id];int x=u->flow[i].x+(int)((f<0?0:f>1?1:f)*(double)u->flow[i].w)-1;
   if(x>u->flow[i].x+u->flow[i].w-3)x=u->flow[i].x+u->flow[i].w-3;
   if((int)lv_obj_get_style_x(u->flow[i].mark,0)!=x)lv_obj_set_x(u->flow[i].mark,(lv_coord_t)x);
   if(ok==(int)lv_obj_has_flag(u->flow[i].mark,LV_OBJ_FLAG_HIDDEN)){if(ok)lv_obj_clear_flag(u->flow[i].mark,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(u->flow[i].mark,LV_OBJ_FLAG_HIDDEN);}
  }
 }
}
