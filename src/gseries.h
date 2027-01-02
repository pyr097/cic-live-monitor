/* The G series layout: two angular scales that fill from the bottom, as large as the dials of Gauges, and two values between them. Included by ui.c.
 * For each pixel of the left one it is known how much of it belongs to the scale and where on the scale it is; the right
 * one is its mirror image. */
typedef struct {short x,y;} WingPoint;
static WingPoint wing_path[5];static float wing_from[5]; /* where on the scale each corner is, 0..1 */
static int wing_band,wing_wide,wing_high;
#define WING_ONE 4096
static void wing_shape(int wide)
{
 static const WingPoint large[]={{356,334},{138,334},{28,174},{138,14},{356,14}},small[]={{276,258},{108,258},{24,136},{108,14},{276,14}};
 const WingPoint *p=wide?large:small;float d[4][2],length[4],total=0,half;int i,x,y,w=p[0].x+4;
 wing_wide=w;wing_high=p[0].y+14;wing_band=wide?24:20;half=(float)wing_band/2.0f;
 memcpy(wing_path,p,sizeof wing_path);
 for(i=0;i<4;i++){
  float dx=(float)(p[i+1].x-p[i].x),dy=(float)(p[i+1].y-p[i].y);
  length[i]=(float)isq((int)((dx*dx+dy*dy)*256.0f))/16.0f;d[i][0]=dx/length[i];d[i][1]=dy/length[i];total+=length[i];
 }
 for(wing_from[0]=0,i=0;i<4;i++)wing_from[i+1]=wing_from[i]+length[i]/total;
 if(pool.kind==POOL_WING && pool.size==w)return;
 for(y=0;y<wing_high;y++)for(x=0;x<w;x++){
  float along,off,c;
  i=y>p[2].y?0:2; /* which side of the line through the corner */
  if(((float)(x-p[i+1].x))*(d[i][0]+d[i+1][0])+((float)(y-p[i+1].y))*(d[i][1]+d[i+1][1])>0)i++;
  along=(float)(x-p[i].x)*d[i][0]+(float)(y-p[i].y)*d[i][1];off=(float)(x-p[i].x)*d[i][1]-(float)(y-p[i].y)*d[i][0];
  if(off<0)off=-off;
  c=half+0.5f-off;
  if((i==0 && along<-0.5f) || (i==3 && along>length[3]+0.5f))c=0;
  art_pool.wing.cover[y*w+x]=(unsigned char)(c<=0?0:c>=1?255:(int)(c*255.0f));
  along=wing_from[i]+along/total;
  art_pool.wing.at[y*w+x]=(short)((along<0?0:along>1?1:along)*(float)WING_ONE);
 }
 pool.kind=POOL_WING;pool.size=w;
}
static void wing_paint(const N57Ui *u,unsigned g,int y,int rows,int x1,int x2,int w)
{
 const lv_color_t back=lv_color_hex(BG);int row,x,e=u->dial_at[g],red=u->dial_red[g];
 for(row=0;row<rows;row++){
  int up=wing_high-(y+row),k=up*256/wing_high; /* the lower part is darker */
  lv_color_t lit=lv_color_hex(k<154?blend(0x6b1a14,0xc0453a,k*256/154):blend(0xc0453a,0xff7a66,(k-154)*256/102));
  const lv_color_t track=lv_color_hex(pal->track),end=lv_color_hex(0x5c1a16);lv_color_t *out=strip+row*w;
  const unsigned char *cover=art_pool.wing.cover+(y+row)*w;const short *at=art_pool.wing.at+(y+row)*w;
  for(x=x1;x<=x2;x++){
   int q=g?w-1-x:x,c=cover[q];lv_color_t v;
   if(!c){out[x]=back;continue;}
   v=at[q]<=e?lit:at[q]>=red?end:track;
   if(c<255)v=lit_over(back,((unsigned)v.ch.red<<16)|((unsigned)v.ch.green<<8)|v.ch.blue,c);
   out[x]=v;
  }
 }
}
/* The point at a place of the scale, and the direction away from the middle of the scale's line to its inner side. */
static void wing_point(unsigned g,int at,float *x,float *y,float *nx,float *ny)
{
 int i=0;float f=(float)at/(float)WING_ONE,t,dx,dy,l;
 while(i<3 && f>wing_from[i+1])i++;
 t=(f-wing_from[i])/(wing_from[i+1]-wing_from[i]);dx=(float)(wing_path[i+1].x-wing_path[i].x);dy=(float)(wing_path[i+1].y-wing_path[i].y);
 *x=(float)wing_path[i].x+dx*t;*y=(float)wing_path[i].y+dy*t;
 l=(float)isq((int)((dx*dx+dy*dy)*256.0f))/16.0f;*nx=-dy/l;*ny=dx/l;
 if(g){*x=(float)(wing_wide-1)-*x;*nx=-*nx;}
}
/* The same for a line of the scale: the one in the tip lies flat. */
static void wing_mark(unsigned g,int at,float *x,float *y,float *nx,float *ny)
{
 wing_point(g,at,x,y,nx,ny);
 if(at>WING_ONE/2-20 && at<WING_ONE/2+20){*nx=g?-1.0f:1.0f;*ny=0;}
}
static void wing_line(lv_draw_ctx_t *ctx,const lv_area_t *box,unsigned g,int at,int out,int in,int width,unsigned color)
{
 float x,y,nx,ny;lv_draw_line_dsc_t d;lv_point_t a,b;(width==3?wing_mark:wing_point)(g,at,&x,&y,&nx,&ny);
 a.x=(lv_coord_t)(box->x1+(int)(x-nx*(float)out+0.5f));a.y=(lv_coord_t)(box->y1+(int)(y-ny*(float)out+0.5f));
 b.x=(lv_coord_t)(box->x1+(int)(x+nx*(float)in+0.5f));b.y=(lv_coord_t)(box->y1+(int)(y+ny*(float)in+0.5f));
 lv_draw_line_dsc_init(&d);d.width=(lv_coord_t)width;d.color=lv_color_hex(color);lv_draw_line(ctx,&d,&a,&b);
}
static void wing_draw(lv_event_t *event)
{
 const N57Ui *u=lv_event_get_user_data(event);lv_obj_t *o=lv_event_get_target(event);unsigned g=o==u->gauge[1],i;lv_area_t box;
 lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(event);int half=wing_band/2;
 lv_obj_get_coords(o,&box);strip_draw(u,g,ctx,&box,wing_paint);
 for(i=0;i<=u->dial_steps[g];i++)wing_line(ctx,&box,g,(int)i*WING_ONE/(int)u->dial_steps[g],half,half+4,3,0xffffff);
 if(u->dial_at[g]>=0)wing_line(ctx,&box,g,u->dial_at[g],half+1,half+14,6,0xffffff);
}
static void wing_turn(N57Ui *u,unsigned g,int at)
{
 int was=u->dial_at[g],low,high,i,pad=wing_band/2+19;float x,y,nx,ny,x0,x1,y0,y1;lv_area_t box,part;
 if(at==was)return;
 u->dial_at[g]=at;marks_update(u,g,at,WING_ONE/(int)u->dial_steps[g]/2);
 if(was<0 || at<0){lv_obj_invalidate(u->gauge[g]);return;}
 low=was<at?was:at;high=was<at?at:was;
 wing_point(g,low,&x0,&y0,&nx,&ny);x1=x0;y1=y0;
 for(i=0;i<5;i++){ /* the corners on the way, and the end */
  int q=i==4?high:(int)(wing_from[i]*(float)WING_ONE);
  if(q<low || q>high)continue;
  wing_point(g,q,&x,&y,&nx,&ny);
  if(x<x0)x0=x;
  if(x>x1)x1=x;
  if(y<y0)y0=y;
  if(y>y1)y1=y;
 }
 lv_obj_get_coords(u->gauge[g],&box);
 part.x1=(lv_coord_t)(box.x1+(int)x0-pad);part.x2=(lv_coord_t)(box.x1+(int)x1+pad);
 part.y1=(lv_coord_t)(box.y1+(int)y0-pad);part.y2=(lv_coord_t)(box.y1+(int)y1+pad);
 lv_obj_invalidate_area(u->gauge[g],&part);
}
static void wing(N57Ui *u,const N57Model *m,unsigned g,unsigned id)
{
 int w=u->width,wide=w>=1100,steps,i,top=wide?66:104,left,cx,cy=240;Dial d;char text[16];lv_obj_t *o;const char *unit=id==N57_POWER?power_unit(m):n57_display_unit(m,id);
 const lv_font_t *f=wide?&n57_font_72:&lv_font_montserrat_48;
 if(id==N57_POWER || id==N57_TORQUE){d.min=0;d.max=n57_top(m,id);d.scale=1.0f;}else dial_scale(m,id,&d);
 if(id==N57_RPM){steps=d.max/1000;if(steps>7)steps/=2;}
 else if(id==N57_BOOST){if(!strcmp(unit,"kPa"))d.max=300;steps=d.max<100?4:6;}
 else if(id==N57_POWER || id==N57_TORQUE)steps=d.max%6==0 && d.max/6%5==0?6:d.max%4==0?4:5;
 else if(d.max==280){steps=4;}else steps=5;
 u->dial_min[g]=d.min;u->dial_max[g]=d.max;u->dial_scale[g]=d.scale;u->dial_at[g]=-1;u->gauge_id[g]=id;u->dial_steps[g]=(unsigned)steps;
 u->dial_red[g]=id==N57_RPM?WING_ONE*85/100:WING_ONE+1;
 left=wide?27:4*w/800;cx=left+(wide?222:166);if(g){left=w-left-wing_wide;cx=w-cx;}
 o=lv_obj_create(u->screen);lv_obj_remove_style_all(o);art(o);u->gauge[g]=o;
 lv_obj_set_pos(o,left,top);lv_obj_set_size(o,wing_wide,wing_high);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_add_event_cb(o,wing_draw,LV_EVENT_DRAW_MAIN,u);
 u->mark_font[0]=wide?&lv_font_montserrat_20:&n57_font_16;u->mark_font[1]=wide?&lv_font_montserrat_28:&n57_font_24;
 for(i=0;i<=steps;i++){
  float x,y,nx,ny,v=((float)d.min+(float)(d.max-d.min)*(float)i/(float)steps)/d.scale;int at=i*WING_ONE/steps,far=wide?34:28;
  if(id==N57_RPM)v/=1000.0f;
  wing_mark(g,at,&x,&y,&nx,&ny);
  snprintf(text,sizeof text,"%.*f",d.scale>1.0f && v!=0?1:0,(double)v);
  if(ny==0)far+=wide?14:10;
  if(nx>0.2f || nx<-0.2f){lv_point_t s;lv_txt_get_size(&s,text,u->mark_font[1],0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);far+=s.x/4+(wide?6:2);}
  x+=nx*(float)far;y+=ny*(float)far;
  if(!i || i==steps)x+=g?10.0f:-10.0f;
  add_mark(u,g,text,at,left+(int)x,top+(int)y);
 }
 caps(centered(u->screen,live_name(id),cx,cy-(wide?60:47),wide?160:130,wide?&n57_font_16:&lv_font_montserrat_14,CAPTION));
 u->values[id]=centered(u->screen,"--",cx,cy-f->line_height/2+(wide?1:2),wide?200:142,f,TEXT);u->value_fonts[id]=f;
 centered(u->screen,unit,cx,cy+(wide?34:23),120,wide?&lv_font_montserrat_20:&n57_font_16,MUTED);
 if(id==N57_POWER || id==N57_TORQUE){ /* the highest of the session, as on the dials but without a mark on the scale; on the small screen away from its numbers */
  u->peak[g]=raw_label(u->screen,"",cx-65+(wide?0:g?-16:16),cy+(wide?66:47),130,&n57_font_16,0xffc247);lv_obj_set_style_text_align(u->peak[g],LV_TEXT_ALIGN_CENTER,0);
 }
}
static void drive_wings(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count)
{
 static const unsigned first[]={N57_POWER,N57_TORQUE,N57_RPM,N57_BOOST,N57_COOLANT,N57_OIL};
 int wide=u->width>=1100,y,step;unsigned i,j,n=0,left=0;N57Mask used=0;
 wing_shape(wide);u->wings=1;
 for(i=0;i<6 && n<2;i++)for(j=0;j<count;j++)if(ids[j]==first[i]){used|=N57_BIT(first[i]);wing(u,m,n++,first[i]);break;}
 for(i=0;i<2;i++){ /* at the top right, as on the Gauges layout */
  unsigned id=i?N57_COOLANT:N57_OIL;
  for(j=0;j<count;j++)if(ids[j]==id && !(used&N57_BIT(id))){used|=N57_BIT(id);corner_signal(u,id,(int)i);}
 }
 for(i=0;i<count;i++)left+=!(used&N57_BIT(ids[i]));
 {int oil=n57_oil_pressure(m);left+=(unsigned)oil;if(left>3)left=3;
 left++; /* the speed of the car comes first */
 step=left<3?(wide?116:100):left==3 && wide?104:84;y=240-((int)(left-1u)*step+(wide?74:62))/2;
 for(i=0;i<count+2u && left;i++){
  unsigned id=i && i<=count?ids[i-1u]:N57_OIL_BAR;
  const lv_font_t *f=step>104 || (!wide && step>84)?(wide?&lv_font_montserrat_48:&lv_font_montserrat_40):step>90?&lv_font_montserrat_40:&lv_font_montserrat_28;
  if(!i){u->speed=add_pair(u,say(m,"Speed","Velocidad"),speed_unit(m),u->width/2,y,wide?300:210,f)->value;u->speed_bare=1;left--;y+=step;continue;}
  if(i<=count?(used&N57_BIT(id))!=0:!oil)continue;
  left--;pair_signal(u,m,id,u->width/2,y,wide?300:210,f);y+=step;}}
}
