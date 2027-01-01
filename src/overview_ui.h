/* The Overview layout of the Live tab: the car from above, three boxes on either side and a value at each wheel (the
 * tyres, or something of the engine). RPM and speed stand at the top right. Included by ui.c. */
#include "car_art.h"
static uint8_t car_pixels[1024+CAR_LARGE_W*CAR_LARGE_H];static lv_img_dsc_t car_image;
enum { CAR_WARM, CAR_COLD, CAR_HOT, CAR_CLEAN }; /* the sets of colours of car_art.h; the same again in red */
static void car_draw(int large,unsigned kind)
{
 const uint32_t *color=large?car_large_color[kind+(IS_RED?4u:0u)]:car_small_color[kind+(IS_RED?4u:0u)];
 const unsigned char *run=large?car_large:car_small;uint8_t *out=car_pixels;
 unsigned colors=large?CAR_LARGE_COLORS:CAR_SMALL_COLORS,runs=large?sizeof car_large:sizeof car_small,i,n;
 memset(car_pixels,0,1024);
 for(i=0;i<colors;i++){out[4*i]=(uint8_t)color[i];out[4*i+1]=(uint8_t)(color[i]>>8);out[4*i+2]=(uint8_t)(color[i]>>16);out[4*i+3]=(uint8_t)(color[i]>>24);}
 for(out+=1024,i=0;i<runs;i+=2)for(n=run[i];n--;)*out++=run[i+1];
 car_image.header.always_zero=0;car_image.header.cf=LV_IMG_CF_INDEXED_8BIT;
 car_image.header.w=large?CAR_LARGE_W:CAR_SMALL_W;car_image.header.h=large?CAR_LARGE_H:CAR_SMALL_H;
 car_image.data_size=(uint32_t)(out-car_pixels);car_image.data=car_pixels;
 lv_img_cache_invalidate_src(&car_image);
}
/* What changes the drawing, not only its numbers: the warnings, and these. */
enum { OV_COLD=1u<<12, OV_TYRES=1u<<13, OV_PRESSURE=1u<<14 /* one bit for each wheel */, OV_OIL=1u<<18 };
static unsigned overview_state(const N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned s,i;N57Overview o;
 if(m->page!=N57_DRIVE || m->layout!=N57_OVERVIEW)return 0;
 s=u->warnings;n57_overview(m,&o);if(o.box[2]==N57_OIL_BAR)s|=OV_OIL;
 if(n57_cold(m,m->available&N57_BIT(N57_OIL)?N57_OIL:N57_COOLANT,now))s|=OV_COLD;
 if(n57_tyres(m,now)){
  s|=OV_TYRES;
  for(i=0;i<N57_TYRES;i++)if((m->tyre[i].has&N57_TYRE_BAR) && (uint32_t)(now-m->tyre[i].stamp)<N57_TYRE_MS)s|=OV_PRESSURE<<i;
 }
 return s;
}
/* The warnings that belong to a value, in the colours of the warning. */
static unsigned overview_mark(unsigned state,unsigned id)
{
 if((id==N57_COOLANT && (state&N57_WARN_COOLANT)) || (id==N57_OIL && (state&N57_WARN_OIL)))return TOO_HOT;
 if((id==N57_BATTERY && (state&N57_WARN_BATTERY)) || ((id==N57_SOOT || id==N57_EGT) && (state&N57_WARN_FILTER)))return RUN_BEST;
 return 0;
}
/* The gas on its way to the tail, one step every tenth of a second. Points of the drawing of tools/car_art.py. */
static void puffs_update(N57Ui *u,uint32_t now)
{
 static const short path[][2]={{230,256},{230,264},{230,272},{230,280},{230,288},{230,296},{230,304},{230,312},{230,319},
  {226,330},{222,335},{218,339},{213,344},{210,348},{207,357}};
 const int steps=sizeof path/sizeof *path,wide=u->width>=1100,cw=wide?CAR_LARGE_W:CAR_SMALL_W;int i,left=(u->width-cw)/2,top;
 if(!u->puff[0])return;
 top=PAGE_BOTTOM(u->height)-8-48;top=48+(top-(wide?CAR_LARGE_H:CAR_SMALL_H))/2;
 for(i=0;i<3;i++){
  const short *at=path[(now/100u+(unsigned)(i*steps/3))%(unsigned)steps];int d=wide?11:8;
  int x=left+(at[0]-138)*cw/184-d/2,y=top+(at[1]-4)*cw/184-d/2;
  if((int)lv_obj_get_style_x(u->puff[i],0)!=x || (int)lv_obj_get_style_y(u->puff[i],0)!=y)lv_obj_set_pos(u->puff[i],(lv_coord_t)x,(lv_coord_t)y);
 }
}
static void tail(N57Ui *u,lv_obj_t *value,lv_obj_t *unit){u->tail[u->tails].value=value;u->tail[u->tails].unit=unit;u->tail[u->tails++].x=-1;}
static void tails_update(N57Ui *u)
{
 unsigned i;
 for(i=0;i<u->tails;i++){
  lv_point_t size;int x;lv_obj_t *v=u->tail[i].value;const lv_font_t *f=lv_obj_get_style_text_font(v,0);
  lv_txt_get_size(&size,lv_label_get_text(v),f,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  x=(int)lv_obj_get_style_x(v,0)+size.x+7;
  if(x!=u->tail[i].x){lv_obj_set_x(u->tail[i].unit,(lv_coord_t)x);u->tail[i].x=x;}
 }
}
static const char *overview_unit(const N57Model *m,unsigned id)
{
 const char *s=id==N57_POWER?power_unit(m):n57_display_unit(m,id);
 return !m->spanish && !strcmp(s,"mg/ciclo")?"mg/cycle":s;
}
/* Shorter than on the other pages: what stands beside a car needs less explaining. */
static const char *overview_name(const N57Model *m,unsigned id)
{
 switch(id){
 case N57_OIL:return say(m,"Oil temperature","Temp. aceite");
 case N57_FUEL_LOW:case N57_RAIL:return say(m,"Fuel pressure","Pres. combustible");
 case N57_REGEN_DISTANCE:return say(m,"Cleaned","Limpiado hace");
 case N57_IGNITION:return say(m,"Ignition","Encendido");
 default:return live_name(id);
 }
}
static void overview_box(N57Ui *u,const N57Model *m,unsigned id,unsigned state,int x,int y,int w,int h)
{
 const N57Definition *d=&n57_definition[id];const lv_font_t *f=u->width>=1100?&lv_font_montserrat_40:&lv_font_montserrat_28;
 float lo=(float)d->min,hi=(float)d->max;int pad=16,mid=(h-f->line_height)/2+3;unsigned mark=overview_mark(state,id);
 lv_obj_t *p=panel(u->screen,x,y,w,h),*o=bar(p,0,0,w,3,mark?mark:ACCENT);
 lv_obj_set_style_radius(o,0,0);if(mark)lv_obj_set_style_border_color(p,lv_color_hex(mark),0);
 caps(label(p,overview_name(m,id),pad,11,w-2*pad,&n57_font_16,CAPTION));
 u->values[id]=raw_label(p,"--",pad,mid,w-2*pad-66,f,TEXT);u->value_fonts[id]=f;
 tail(u,u->values[id],label(p,overview_unit(m,id),pad,mid+f->line_height-(u->width>=1100?29:25),90,&lv_font_montserrat_20,MUTED));
 switch(id){
 case N57_OIL:case N57_COOLANT:lo=40;hi=130;break;
 case N57_BOOST:lo=0;hi=2.5f;break;
 case N57_IAT:lo=0;hi=80;break;
 case N57_BATTERY:lo=10;hi=16;break;
 case N57_SOOT:lo=0;hi=40;break;
 case N57_DPF_DIFF:lo=0;hi=200;break;
 case N57_FUEL_LOW:case N57_OIL_BAR:lo=0;hi=8;break;
 case N57_RAIL:lo=0;hi=strncmp(m->identity,"DME / ",6)?2000:250;break;
 case N57_LAMBDA1:case N57_LAMBDA2:lo=0.6f;hi=1.6f;break;
 }
 level(u,p,id,pad,h-18,w-2*pad,6,(float)n57_convert(m,id,lo),(float)n57_convert(m,id,hi));
 lv_obj_set_style_bg_color(u->bars[id],lv_color_hex(SEG_OFF),LV_PART_MAIN);lv_obj_set_style_bg_color(u->bars[id],lv_color_hex(RED),LV_PART_INDICATOR);
}
static void overview_page(N57Ui *u,const N57Model *m,uint32_t now,int top,int bottom)
{
 int w=u->width,wide=w>=1100,col=wide?372:200,high=bottom-top-8,gap=10,i,k,cw=wide?CAR_LARGE_W:CAR_SMALL_W,ch=wide?CAR_LARGE_H:CAR_SMALL_H;
 int cx=(w-cw)/2,cy=top+(high-ch)/2,side=(w-2*col-48-cw)/2-10;unsigned state=overview_state(u,m,now);
 const lv_font_t *f=wide?&lv_font_montserrat_28:&lv_font_montserrat_20,*small=wide?&n57_font_16:&lv_font_montserrat_14;N57Overview o;lv_obj_t *car;
 n57_overview(m,&o);u->overview=1;
 /* While the filter cleans itself, the soot that is left says more than the distance. */
 if((state&N57_WARN_FILTER) && o.corner[2]==N57_REGEN_DISTANCE && (m->available&N57_BIT(N57_SOOT)))o.corner[2]=N57_SOOT;
 corner_signal(u,N57_RPM,0);corner_speed(u,m);
 for(i=0;i<2;i++){
  unsigned list[3],n=0;
  for(k=0;k<3;k++)if(o.box[i*3+k]<N57_SIGNALS)list[n++]=(unsigned)(i*3+k);
  for(k=0;k<(int)n;k++){int h=(high-((int)n-1)*gap)/(int)n;overview_box(u,m,o.box[list[k]],state,i?w-24-col:24,top+k*(h+gap),col,h);}
 }
 car_draw(wide,state&(N57_WARN_COOLANT|N57_WARN_OIL)?CAR_HOT:state&N57_WARN_FILTER?CAR_CLEAN:state&OV_COLD?CAR_COLD:CAR_WARM);
 for(i=0;i<4;i++){
  int right=i&1,rear=i>>1,ww=cw*16/184,wh=ch*58/366,wx=cx+(right?cw*160/184:cw*8/184),wy=cy+ch*(rear?248:54)/366,low=(state>>i&N57_WARN_TYRE)!=0;
  int x=right?cx+cw+10:cx-10-side,y=wy-(wide?4:8);unsigned id=o.corner[i];lv_obj_t *wheel;
  wheel=bar(u->screen,wx,wy,ww,wh,low?RUN_BEST:state&OV_TYRES?CAPTION:LINE);lv_obj_set_style_radius(wheel,5,0);art(wheel);
  if(state&OV_TYRES){
   u->tyre[i][0]=raw_label(u->screen,"--",x,y,side,f,low?RUN_BEST:TEXT);
   u->tyre[i][1]=raw_label(u->screen,"",x,y+f->line_height+4,side,small,low?RUN_BEST:MUTED);
   if(!right){righted(u->tyre[i][0]);righted(u->tyre[i][1]);}
  }else if(id<N57_SIGNALS){
   const char *unit=overview_unit(m,id),*name=overview_name(m,id);int ago=id==N57_REGEN_DISTANCE,unit_w;lv_obj_t *t;lv_point_t size;char b[64];
   if(ago){
    if(m->spanish)strcpy(b,unit);else snprintf(b,sizeof b,"%s ago",unit);
    unit=b;
   }
   t=caps(label(u->screen,name,x,y,side,small,CAPTION));if(!right)righted(t);
   t=ago?label(u->screen,unit,x,y+small->line_height+(wide?14:9),side,small,MUTED):raw_label(u->screen,unit,x,y+small->line_height+(wide?14:9),side,small,MUTED);
   lv_txt_get_size(&size,lv_label_get_text(t),small,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   if(ago && !wide && size.x>62){lv_label_set_text(t,n57_display_unit(m,id));lv_txt_get_size(&size,lv_label_get_text(t),small,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);}
   unit_w=size.x;
   u->values[id]=raw_label(u->screen,"--",x,y+small->line_height+4,side-unit_w-7,f,TEXT);u->value_fonts[id]=f;
   if(right){lv_obj_set_width(t,unit_w+2);tail(u,u->values[id],t);}else{righted(t);righted(u->values[id]);}
  }
 }
 car=lv_img_create(u->screen);art(car);lv_img_set_src(car,&car_image);lv_obj_set_pos(car,cx,cy);
 if((state&N57_WARN_FILTER) && !(state&(N57_WARN_COOLANT|N57_WARN_OIL))){
  if(wide)centred(raw_label(u->screen,"DPF",cx+68,cy+205,48,&lv_font_montserrat_14,NEEDLE));
  for(i=0;i<3;i++){u->puff[i]=bar(u->screen,cx,cy,wide?11:8,wide?11:8,NEEDLE);art(u->puff[i]);}
 }
}
static void tyres_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned i;
 for(i=0;i<N57_TYRES;i++)if(u->tyre[i][0]){
  const N57Tyre *t=&m->tyre[i];char bar[32]="--",temp[32]="";int fresh=t->has && (uint32_t)(now-t->stamp)<N57_TYRE_MS,pressure=fresh && (t->has&N57_TYRE_BAR);
  if(pressure){const char *unit=n57_display_unit(m,N57_BOOST);snprintf(bar,sizeof bar,"%.*f %s",strcmp(unit,"bar")?0:1,n57_convert(m,N57_BOOST,(double)t->bar),unit);}
  if(fresh && (t->has&N57_TYRE_TEMP))snprintf(temp,sizeof temp,"%.0f %s",n57_convert(m,N57_OIL,(double)t->temp),n57_display_unit(m,N57_OIL));
  if(pressure){set_text(u->tyre[i][0],bar);set_text(u->tyre[i][1],n57_tyre_low(m,i,now)?say(m,"Low","Baja"):temp);}
  else {set_text(u->tyre[i][0],temp[0]?temp:bar);set_text(u->tyre[i][1],temp[0]?say(m,"Tyre","Rueda"):"");}
 }
}
