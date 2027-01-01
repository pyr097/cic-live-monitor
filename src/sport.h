/* The round dials of the Gauges and the Sport layout, and what both share with the G series layout. Included by ui.c.
 * A dial is painted once without its needle, and for each of its pixels where on the scale it is. Drawing copies the
 * picture and lights the band behind the needle, so a moving needle repaints only the band beside it. */
#define ROUND_R 172
#define ROUND_W (2*ROUND_R+8)
#define ROUND_START 2160   /* the scale: from 135 degrees over 270, in sixteenths of a degree */
#define ROUND_SPAN 4320
#define ROUND_GLOW 320     /* brighter this far behind the needle */
#define WING_W 360         /* of the G series layout (gseries.h) */
#define WING_H 348
typedef struct {lv_color_t face[ROUND_W*ROUND_W];short at[ROUND_W*ROUND_W];} RoundArt; /* at: -1 outside the band */
/* Only one of these layouts is on the screen. */
static union {
 RoundArt round;
 struct {short at[WING_W*WING_H];unsigned char cover[WING_W*WING_H];} wing;
} art_pool;
enum { POOL_EMPTY, POOL_ROUND, POOL_WING };
static struct {int kind,size,red;} pool;
/* The Sport dial has a picture of its own, painted little by little while another layout is on the screen (sport_ready),
 * so that the lever does not have to wait for it. */
static RoundArt sport_art;static int sport_size,sport_row,sport_red;
static const RoundArt *round_art=&art_pool.round; /* the one on the screen */
#define STRIP_ROWS 16
static lv_color_t strip[WING_W*STRIP_ROWS];
static lv_img_dsc_t strip_image;
/* The colours of the dials and of the tabs, for both sets of colours. */
typedef struct {unsigned bg,disc,ring,rim,inner,hole,hot,tick,number,caption,unit,select,edge,text;} Skin;
static const Skin skins[2]={
 {0x071119,0x0a1824,0x4d7c98,0x12283a,0x2a5470,0x071119,0xe0483a,0x6f9bb3,0xb7d3e2,0x5fc8f5,0x8fb4c8,0x14384f,0x1d4a66,0xeafaff},
 {0x050304,0x0b0504,0x6b5a56,0x241412,0x5a150d,0x070302,0xff3a18,0xc98d84,0xd9aca4,0xff5a48,0xb98a84,0x3a0d0a,0x5a150d,0xfff4f0}};
static const Skin *skin=skins;

static int isq(int v){int r=0,b=1<<30;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
static int clamp256(int v){return v<0?0:(v>256?256:v);}
static unsigned blend(unsigned a,unsigned b,int k) /* k: 0..256 of b */
{
 unsigned s,out=0;
 for(s=0;s<24;s+=8){int x=(a>>s)&255,y=(b>>s)&255;out|=(unsigned)(x+(y-x)*k/256)<<s;}
 return out;
}
/* Sine and cosine (x32767) of an angle in sixteenths of a degree. */
static void direction(int a16,int *c,int *s)
{
 int d=a16/16,f=a16%16;
 *s=lv_trigo_sin((int16_t)d)+(lv_trigo_sin((int16_t)(d+1))-lv_trigo_sin((int16_t)d))*f/16;
 *c=lv_trigo_sin((int16_t)(d+90))+(lv_trigo_sin((int16_t)(d+91))-lv_trigo_sin((int16_t)(d+90)))*f/16;
}
static lv_obj_t *centered(lv_obj_t *p,const char *s,int cx,int y,int w,const lv_font_t *font,unsigned color)
{
 lv_obj_t *o=label(p,s,cx-w/2,y,w,font,color);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;
}
/* Art that others are drawn over (the UI test skips it in its overlap check). */
static void art(lv_obj_t *o){lv_obj_add_flag(o,LV_OBJ_FLAG_USER_1);}
/* The angle of a point in sixteenths of a degree from the start of the scale, or -1 in its gap. */
static int round_angle(int dx,int dy)
{
 int x=dx<0?-dx:dx,y=dy<0?-dy:dy,a;float z=(float)(x<y?x:y)/(float)(x<y?y:x),q=z*z;
 a=(int)(z*(0.995354f+q*(-0.288679f+q*0.079331f))*916.73f+0.5f);
 if(x<y)a=1440-a;
 if(dx<0)a=2880-a;
 if(dy<0)a=5760-a;
 a-=ROUND_START;if(a<0)a+=5760;
 return a>ROUND_SPAN?-1:a;
}
/* A stroke of the scale from radius r0 to r1. */
static void stroke(RoundArt *art,int r,int a16,int r0,int r1,int half16,unsigned color)
{
 int w=2*r+8,mid=r+4,c,s,x,y,x0,x1,y0,y1;direction(a16,&c,&s);
 x0=c*r0/32767;x1=c*r1/32767;y0=s*r0/32767;y1=s*r1/32767;
 if(x0>x1){x=x0;x0=x1;x1=x;}
 if(y0>y1){y=y0;y0=y1;y1=y;}
 for(y=y0-3;y<=y1+3;y++)for(x=x0-3;x<=x1+3;x++){
  int along=(x*c+y*s)/32767,off=(x*s-y*c)/2048,cover;lv_color_t *p=&art->face[(y+mid)*w+x+mid];
  if(along<r0 || along>r1)continue;
  if(off<0)off=-off; /* sixteenths of a pixel */
  cover=clamp256((half16+8-off)*16);
  if(cover)*p=lv_color_hex(blend(((unsigned)p->ch.red<<16)|((unsigned)p->ch.green<<8)|p->ch.blue,color,cover));
 }
}
/* 256 on a circle of radius r16, 0 beside a line of that width; all in sixteenths of a pixel. */
static int on_ring(int d,int r16,int half16){int off=d-r16;if(off<0)off=-off;return clamp256((half16+8-off)*16);}
static void round_rows(RoundArt *art,const Skin *skin,int r,int first,int last)
{
 int w=2*r+8,mid=r+4,x,y,i,hole=(r-r*84/190)*16,from=(r-r*50/190)*16,to=(r-9)*16;
 for(y=first;y<last && y<w;y++)for(x=0;x<w;x++){
  int dx=x-mid,dy=y-mid,d=isq((dx*dx+dy*dy)*256);unsigned color=skin->bg;
  if(d<r*16+32){
   color=blend(skin->bg,d<hole?skin->hole:skin->disc,clamp256((r*16+8-d)*16));
   color=blend(color,skin->rim,on_ring(d,r*16-80,36));
   color=blend(color,skin->ring,on_ring(d,r*16-8,16));
   color=blend(color,skin->inner,on_ring(d,hole,12));
  }
  art->face[y*w+x]=lv_color_hex(color);
  art->at[y*w+x]=(short)(d>=from && d<=to?round_angle(dx,dy):-1);
 }
 if(last>=w)for(i=0;i<=20;i++){int big=i%5==0; /* the strokes at the end, over all of it */
  stroke(art,r,ROUND_START+i*ROUND_SPAN/20,r-r*(big?30:20)/190,r-9,big?24:10,big?0xffffff:skin->tick);}
}
static void round_face(int r)
{
 round_art=&art_pool.round;
 if(pool.kind==POOL_ROUND && pool.size==r && pool.red==IS_RED)return;
 round_rows(&art_pool.round,skin,r,0,2*r+8);pool.kind=POOL_ROUND;pool.size=r;pool.red=IS_RED;
}
/* Paints that many more rows of the Sport dial. 1 = it is complete. */
static int sport_ready(int width,int rows,int red)
{
 int r=width>=1100?ROUND_R:132,w=2*r+8;
 if(sport_size!=r || sport_red!=red){sport_size=r;sport_red=red;sport_row=0;}
 if(sport_row<w){round_rows(&sport_art,&skins[red],r,sport_row,sport_row+rows);sport_row+=rows;}
 return sport_row>=w;
}
/* The rows of a picture that is made while it is drawn: paint() fills one strip of 16 rows, of which the columns x1 to x2
 * are wanted. */
typedef void (*StripPaint)(const N57Ui *u,unsigned g,int y,int rows,int x1,int x2,int w);
static void strip_draw(const N57Ui *u,unsigned g,lv_draw_ctx_t *ctx,const lv_area_t *box,StripPaint paint)
{
 const lv_area_t *was=ctx->clip_area;lv_area_t clip;int y,w=lv_area_get_width(box),h=lv_area_get_height(box);
 if(!_lv_area_intersect(&clip,was,box))return;
 strip_image.header.always_zero=0;strip_image.header.cf=LV_IMG_CF_TRUE_COLOR;
 strip_image.header.w=(uint32_t)w;strip_image.header.h=STRIP_ROWS;
 strip_image.data_size=(uint32_t)(w*STRIP_ROWS)*sizeof(lv_color_t);strip_image.data=(const uint8_t *)strip;
 for(y=clip.y1-box->y1;y<=clip.y2-box->y1;y+=STRIP_ROWS){
  lv_area_t part;lv_draw_img_dsc_t d;int rows=clip.y2-box->y1-y+1;
  if(rows>STRIP_ROWS)rows=STRIP_ROWS;
  if(rows>h-y)rows=h-y;
  paint(u,g,y,rows,clip.x1-box->x1,clip.x2-box->x1,w);
  part=clip;part.y1=(lv_coord_t)(box->y1+y);part.y2=(lv_coord_t)(part.y1+rows-1);ctx->clip_area=&part;
  {lv_area_t at;at.x1=box->x1;at.x2=box->x2;at.y1=part.y1;at.y2=(lv_coord_t)(part.y1+STRIP_ROWS-1);
   lv_draw_img_dsc_init(&d);lv_draw_img(ctx,&d,&at,&strip_image);}
  ctx->clip_area=was;
 }
}
static lv_color_t lit_over(lv_color_t c,unsigned hot,int k)
{
 c.ch.red=(uint8_t)(c.ch.red+((int)(hot>>16)-c.ch.red)*k/256);
 c.ch.green=(uint8_t)(c.ch.green+((int)((hot>>8)&255)-c.ch.green)*k/256);
 c.ch.blue=(uint8_t)(c.ch.blue+((int)(hot&255)-c.ch.blue)*k/256);return c;
}
static void round_paint(const N57Ui *u,unsigned g,int y,int rows,int x1,int x2,int w)
{
 int row,x,e=u->dial_at[g];
 for(row=0;row<rows;row++){
  const lv_color_t *face=round_art->face+(y+row)*w;const short *at=round_art->at+(y+row)*w;lv_color_t *out=strip+row*w;
  memcpy(out+x1,face+x1,(size_t)(x2-x1+1)*sizeof *out);
  if(e<0)continue;
  for(x=x1;x<=x2;x++){
   int a=at[x],gone;
   if(a<0 || a>e+64)continue;
   gone=e-a;
   out[x]=lit_over(face[x],skin->hot,gone<0?(64+gone)*2:26+a*70/ROUND_SPAN+(gone<ROUND_GLOW?(ROUND_GLOW-gone)*122/ROUND_GLOW:0));
  }
 }
}
static void dial_line(lv_draw_ctx_t *ctx,const lv_area_t *box,int r,int at,int r0,int r1,int width,unsigned color)
{
 lv_draw_line_dsc_t d;lv_point_t a,b;int c,s;direction(ROUND_START+at,&c,&s);
 a.x=(lv_coord_t)(box->x1+r+4+c*r0/32767);a.y=(lv_coord_t)(box->y1+r+4+s*r0/32767);
 b.x=(lv_coord_t)(box->x1+r+4+c*r1/32767);b.y=(lv_coord_t)(box->y1+r+4+s*r1/32767);
 lv_draw_line_dsc_init(&d);d.width=(lv_coord_t)width;d.color=lv_color_hex(color);lv_draw_line(ctx,&d,&a,&b);
}
static void round_draw(lv_event_t *event)
{
 const N57Ui *u=lv_event_get_user_data(event);lv_obj_t *o=lv_event_get_target(event);unsigned g=o==u->gauge[1];lv_area_t box;
 lv_obj_get_coords(o,&box);strip_draw(u,g,lv_event_get_draw_ctx(event),&box,round_paint);
}
/* The mark of the highest value and the needle, over the numbers. */
static void round_over(lv_event_t *event)
{
 const N57Ui *u=lv_event_get_user_data(event);lv_obj_t *o=lv_event_get_target(event);unsigned g=o==u->dial_top[1];lv_area_t box;
 int r=lv_obj_get_width(o)/2-4;lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(event);
 lv_obj_get_coords(o,&box);
 if(u->dial_peak[g]>=0)dial_line(ctx,&box,r,u->dial_peak[g],r-r*24/190,r+1,5,0xffc247);
 if(u->dial_at[g]>=0)dial_line(ctx,&box,r,u->dial_at[g],r-r*53/190,r-4,6,0xffffff);
}
/* Repaints the scale between two places, in pieces so that little else is. */
static void round_touch(N57Ui *u,unsigned g,int from,int to)
{
 lv_obj_t *o=u->gauge[g];int r=lv_obj_get_width(o)/2-4,a;lv_area_t box;
 if(to-from>90*16){lv_obj_invalidate(o);return;}
 lv_obj_get_coords(o,&box);
 for(a=from;a<to;a+=240){
  int k,end=a+240<to?a+240:to,x0=9999,x1=-9999,y0=9999,y1=-9999;lv_area_t part;
  for(k=0;k<6;k++){
   int c,s,q=k%3==0?a:k%3==1?(a+end)/2:end,d=k<3?r-r*54/190:r+1,x,y;direction(ROUND_START+(q<-ROUND_START?0:q),&c,&s);
   x=c*d/32767;y=s*d/32767;
   if(x<x0)x0=x;
   if(x>x1)x1=x;
   if(y<y0)y0=y;
   if(y>y1)y1=y;
  }
  part.x1=(lv_coord_t)(box.x1+r+x0);part.x2=(lv_coord_t)(box.x1+r+8+x1);
  part.y1=(lv_coord_t)(box.y1+r+y0);part.y2=(lv_coord_t)(box.y1+r+8+y1);
  lv_obj_invalidate_area(o,&part);
 }
}
/* The numbers of a scale: the one beside the needle is larger. */
static void mark_font(N57Mark *k,const lv_font_t *font,unsigned color)
{
 lv_obj_set_style_text_font(k->label,font,0);lv_obj_set_style_text_color(k->label,lv_color_hex(color),0);
 lv_obj_set_y(k->label,(lv_coord_t)(k->y-font->line_height/2));
}
static void add_mark(N57Ui *u,unsigned g,const char *text,int at,int x,int y)
{
 N57Mark *k=&u->mark[g][u->marks[g]++];lv_point_t size;
 lv_txt_get_size(&size,text,u->mark_font[1],0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
 k->at=at;k->near=0;k->y=y;
 k->label=raw_label(u->screen,text,x-(size.x+2)/2,y,size.x+2,u->mark_font[0],skin->number);
 lv_obj_set_style_text_align(k->label,LV_TEXT_ALIGN_CENTER,0);mark_font(k,u->mark_font[0],skin->number);
}
static void marks_update(N57Ui *u,unsigned g,int at,int reach)
{
 unsigned i;
 for(i=0;i<u->marks[g];i++){
  N57Mark *k=&u->mark[g][i];int near=at>=0 && at-k->at<reach && k->at-at<reach;
  if(near==k->near)continue;
  k->near=near;mark_font(k,u->mark_font[near],near?0xffffff:skin->number);
 }
}
/* A needle went to another place of its scale (-1: no value). */
static void round_turn(N57Ui *u,unsigned g,int at)
{
 int was=u->dial_at[g],low,high;
 if(at>=0)at&=~7;
 if(at==was)return;
 u->dial_at[g]=at;marks_update(u,g,at,28*16);
 if(was<0 || at<0){lv_obj_invalidate(u->gauge[g]);return;}
 low=was<at?was:at;high=was<at?at:was;round_touch(u,g,low-ROUND_GLOW-16,high+112);
}
static void round_dial(N57Ui *u,const N57Model *m,unsigned g,unsigned id,int cx,int cy,int r)
{
 int k,wide=u->width>=1100,y;Dial d;char text[16];lv_obj_t *o;const lv_font_t *f=wide?&n57_font_72:&lv_font_montserrat_48;
 if(id==N57_POWER || id==N57_TORQUE){d.min=0;d.max=n57_top(m,id);d.scale=1.0f;}else dial_scale(m,id,&d);
 o=lv_obj_create(u->screen);lv_obj_remove_style_all(o);art(o);u->gauge[g]=o;u->gauge_id[g]=id;
 lv_obj_set_pos(o,cx-r-4,cy-r-4);lv_obj_set_size(o,2*r+8,2*r+8);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_add_event_cb(o,round_draw,LV_EVENT_DRAW_MAIN,u);
 u->dial_min[g]=d.min;u->dial_max[g]=d.max;u->dial_scale[g]=d.scale;u->dial_at[g]=u->dial_peak[g]=-1;
 u->mark_font[0]=wide?&lv_font_montserrat_20:&n57_font_16;u->mark_font[1]=wide?&lv_font_montserrat_28:&lv_font_montserrat_20;
 for(k=0;k<5;k++){
  int c,s,at=k*ROUND_SPAN/4;float v=((float)d.min+(float)(d.max-d.min)*(float)k/4.0f)/d.scale;direction(ROUND_START+at,&c,&s);
  snprintf(text,sizeof text,"%.*f",d.scale>1.0f?2:0,(double)v);
  add_mark(u,g,text,at,cx+c*(r*130/190)/32767,cy+s*(r*130/190)/32767);
 }
 y=cy-r*55/190-(wide?10:9);
 o=caps(centered(u->screen,live_name(id),cx,y,2*r*80/190,wide?&n57_font_16:&lv_font_montserrat_14,skin->caption));
 u->value_fonts[id]=f;
 u->values[id]=centered(u->screen,"--",cx,cy-f->line_height/2+(wide?1:2),2*r*96/190,f,skin->text);
 centered(u->screen,id==N57_POWER?power_unit(m):n57_display_unit(m,id),cx,cy+r*51/190-12,2*r*70/190,wide?&lv_font_montserrat_20:&n57_font_16,skin->unit);
 u->peak[g]=raw_label(u->screen,"",cx-65,cy+r*755/1000-8,130,&n57_font_16,0xffc247);
 lv_obj_set_style_text_align(u->peak[g],LV_TEXT_ALIGN_CENTER,0);
 o=lv_obj_create(u->screen);lv_obj_remove_style_all(o);art(o);u->dial_top[g]=o;
 lv_obj_set_pos(o,cx-r-4,cy-r-4);lv_obj_set_size(o,2*r+8,2*r+8);lv_obj_clear_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_add_event_cb(o,round_over,LV_EVENT_DRAW_MAIN,u);
}
/* The session peaks: under the live numbers of the dials, and of power and torque in the G series and Bars layouts. */
static void sport_update(N57Ui *u,const N57Model *m)
{
 unsigned g;
 for(g=0;g<2;g++){
  unsigned id=u->sport || u->wings?u->gauge_id[g]:g?N57_TORQUE:N57_POWER;char text[24]="";double v=0;
  if(!u->peak[g])continue;
  if(m->peak_valid[id]){
   v=n57_convert(m,id,m->peaks[id]);if(v<0 && (u->wings || u->dial_min[g]==0))v=0;
   snprintf(text,sizeof text,"max %.*f",id==N57_POWER || id==N57_TORQUE?0:n57_decimals(m,id),v);
  }
  if(strcmp(lv_label_get_text(u->peak[g]),text))lv_label_set_text(u->peak[g],text);
  if(u->sport){
   int at=-1,was=u->dial_peak[g];
   if(text[0]){
    float f=((float)v*u->dial_scale[g]-(float)u->dial_min[g])/(float)(u->dial_max[g]-u->dial_min[g]);
    at=(int)((f<0?0:f>1?1:f)*(float)ROUND_SPAN)&~7;
   }
   if(at!=was){
    u->dial_peak[g]=at;
    if(was<0 || at<0)lv_obj_invalidate(u->gauge[g]);
    else {round_touch(u,g,was-48,was+48);round_touch(u,g,at-48,at+48);}
   }
  }
 }
}
/* A number with its unit, small, behind it; both centred together. */
static N57Pair *add_pair(N57Ui *u,const char *caption,const char *unit,int cx,int y,int most,const lv_font_t *font)
{
 N57Pair *p=&u->pair[u->pairs++];int big=font->line_height>=40;const lv_font_t *small=big?&lv_font_montserrat_20:&n57_font_16;
 memset(p,0,sizeof *p);
 if(caption){caps(centered(u->screen,caption,cx,y,most,big?&n57_font_16:&lv_font_montserrat_14,skin->caption));y+=font==&n57_font_72?34:big?20:17;}
 p->cx=cx;p->most=most;p->font=font;p->shown=-1;
 p->value=raw_label(u->screen,"--",cx-most/2,y,most*7/10,font,skin->text);
 p->unit=raw_label(u->screen,unit,cx,y+(font->line_height-font->base_line)-(small->line_height-small->base_line),most*3/10,small,skin->unit);
 return p;
}
static void pair_signal(N57Ui *u,const N57Model *m,unsigned id,int cx,int y,int most,const lv_font_t *font)
{
 N57Pair *p=add_pair(u,id==N57_RPM && m->layout==N57_SPORT && u->gear_label?NULL:live_name(id),id==N57_POWER?power_unit(m):n57_display_unit(m,id),cx,y,most,font);
 u->values[id]=p->value;u->value_fonts[id]=font;
}
static void pairs_update(N57Ui *u)
{
 unsigned i;
 for(i=0;i<u->pairs;i++){
  N57Pair *p=&u->pair[i];const char *s=lv_label_get_text(p->value);const lv_font_t *f=lv_obj_get_style_text_font(p->value,0);
  lv_point_t a,b;int all;
  lv_txt_get_size(&a,s,f,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  if(p->shown>=0 && a.x-p->shown<5 && p->shown-a.x<5)continue; /* digits differ in width: it would tremble */
  p->shown=a.x;
  lv_txt_get_size(&b,lv_label_get_text(p->unit),lv_obj_get_style_text_font(p->unit,0),0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  all=a.x+(b.x?8+b.x:0);
  lv_obj_set_x(p->value,(lv_coord_t)(p->cx-all/2));lv_obj_set_x(p->unit,(lv_coord_t)(p->cx-all/2+a.x+8));
  if(b.x)lv_obj_set_width(p->unit,(lv_coord_t)(b.x+2));
 }
}
/* Gauges: power and torque, the others beside them and at the top right. */
static void drive_round(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count)
{
 int w=u->width,wide=w>=1100,r=wide?172:132,cx=wide?422:252*w/800,cy=240;
 unsigned i,n=0,other[4];
 const lv_font_t *f=wide?&lv_font_montserrat_40:&lv_font_montserrat_20;
 for(i=0;i<count && n<4;i++)if(ids[i]!=N57_POWER && ids[i]!=N57_TORQUE)other[n++]=ids[i];
 u->sport=1;round_face(r);
 round_dial(u,m,0,N57_POWER,cx,cy,r);round_dial(u,m,1,N57_TORQUE,w-cx,cy,r);
 for(i=0;i<n;i++){
  unsigned id=other[i];int right=i&1u;lv_obj_t *name,*value;
  if(i<2){ /* beside the dials */
   int width=wide?200:88,x=right?w-22-width:22,y=wide?190:200;
   name=label(u->screen,live_name(id),x,y,width,&lv_font_montserrat_14,CAPTION);
   value=label(u->screen,"--",x,y+20,width,f,TEXT);u->value_fonts[id]=f;
  }else {corner_signal(u,id,(int)i-2);continue;}
  caps(name);u->values[id]=value;
  if(right){lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_RIGHT,0);lv_obj_set_style_text_align(value,LV_TEXT_ALIGN_RIGHT,0);}
 }
}
/* Sport: the dials of the Gauges layout further apart, and the gear between them. What stands there without a gearbox to read: the RPM. */
static unsigned gear_state(const N57Model *m,uint32_t now)
{
 if(m->page!=N57_DRIVE || m->layout!=N57_SPORT)return 0;
 return 1u+(unsigned)n57_geared(m,now)+(m->gear.has_oil && n57_geared(m,now)?2u:0u);
}
static void gear_update(N57Ui *u,const N57Model *m)
{
 const N57Gear *g=&m->gear;char text[16];
 if(u->gear_label){
  int digit=g->gear>0;const lv_font_t *f=digit?(u->width>=1100?&n57_font_100:&n57_font_72):&lv_font_montserrat_48;
  if(digit)snprintf(text,sizeof text,"%u",g->gear);else snprintf(text,sizeof text,"%c",g->place?(int)g->place:'-');
  if(strcmp(lv_label_get_text(u->gear_label),text)){
   lv_label_set_text(u->gear_label,text);lv_obj_set_style_text_font(u->gear_label,f,0);
   lv_obj_set_y(u->gear_label,(lv_coord_t)(u->gear_y-f->line_height/2));
  }
  snprintf(text,sizeof text,"%s",g->mode==N57_GEAR_M?"M":g->mode==N57_GEAR_S?"D/S":g->mode==N57_GEAR_D && digit?"D":"");
  if(strcmp(lv_label_get_text(u->gear_mode),text))lv_label_set_text(u->gear_mode,text);
  {int hide=g->converter!=2u;
   if(hide!=(int)lv_obj_has_flag(u->lamp,LV_OBJ_FLAG_HIDDEN)){
    if(hide)lv_obj_add_flag(u->lamp,LV_OBJ_FLAG_HIDDEN);else lv_obj_clear_flag(u->lamp,LV_OBJ_FLAG_HIDDEN);
   }}
 }
 if(u->gear_oil){
  snprintf(text,sizeof text,"%.0f",n57_convert(m,N57_OIL,(double)g->oil));
  if(strcmp(lv_label_get_text(u->gear_oil),text))lv_label_set_text(u->gear_oil,text);
  {lv_color_t c=lv_color_hex(u->warnings&N57_WARN_GEARBOX?TOO_HOT:g->oil<N57_WARM_GEARBOX-0.5f?COLD:skin->text);
   if(lv_obj_get_style_text_color(u->gear_oil,0).full!=c.full)lv_obj_set_style_text_color(u->gear_oil,c,0);}
 }
}
static void drive_race(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count,uint32_t now)
{
 static const unsigned first[]={N57_POWER,N57_TORQUE,N57_RPM,N57_BOOST,N57_COOLANT,N57_OIL},rest[]={N57_BOOST,N57_TORQUE,N57_IAT,N57_MAF,N57_MAP,N57_THROTTLE};
 int w=u->width,wide=w>=1100,r=wide?ROUND_R:132,cx=wide?212:148*w/800,cy=240,most=w-2*(cx+r)-16,mid=w/2,y;
 unsigned i,j,n=0,left,state=gear_state(m,now);N57Mask used=0;int oil=n57_oil_pressure(m),three=oil && state>=3,off=three && wide?most/4:0,down=wide?72:three?53:70;
 const lv_font_t *f=wide?&lv_font_montserrat_40:&lv_font_montserrat_28;
 u->sport=1;sport_ready(w,2*r+8,IS_RED);round_art=&sport_art;
 for(i=0;i<6 && n<2;i++)for(j=0;j<count;j++)if(ids[j]==first[i]){
  used|=N57_BIT(first[i]);round_dial(u,m,n,first[i],n?w-cx:cx,cy,r);n++;break;}
 for(i=0;i<2;i++){ /* at the top right, as on the Gauges layout */
  unsigned id=i?N57_COOLANT:N57_OIL;
  if(!(m->available&N57_BIT(id)) || (used&N57_BIT(id)))continue;
  used|=N57_BIT(id);corner_signal(u,id,(int)i);
  lv_obj_set_style_text_color(lv_obj_get_child(u->screen,-2),lv_color_hex(skin->caption),0);
 }
 if(state>=2){
  const lv_font_t *digit=wide?&n57_font_100:&n57_font_72;
  caps(centered(u->screen,say(m,"Gear","Marcha"),mid,wide?52:56,most,wide?&n57_font_16:&lv_font_montserrat_14,skin->caption));
  u->gear_y=wide?117:108;u->gear_label=centered(u->screen,"-",mid,u->gear_y-digit->line_height/2,wide?160:110,&lv_font_montserrat_48,skin->text);
  lv_obj_set_y(u->gear_label,(lv_coord_t)(u->gear_y-lv_font_montserrat_48.line_height/2));
  u->gear_mode=centered(u->screen,"",mid,wide?169:147,80,wide?&lv_font_montserrat_20:&n57_font_16,skin->caption);
  if((m->available&N57_BIT(N57_RPM)) && !(used&N57_BIT(N57_RPM))){used|=N57_BIT(N57_RPM);pair_signal(u,m,N57_RPM,mid,wide?192:166,most,&lv_font_montserrat_28);}
  u->lamp=centered(u->screen,say(m,"Converter locked","Convertidor bloqueado"),mid,wide?388:366,most,wide?&n57_font_16:&lv_font_montserrat_14,skin->caption);
  lv_obj_add_flag(u->lamp,LV_OBJ_FLAG_HIDDEN);
 }else if((m->available&N57_BIT(N57_RPM)) && !(used&N57_BIT(N57_RPM))){
  used|=N57_BIT(N57_RPM);pair_signal(u,m,N57_RPM,mid,80,most,wide?&n57_font_72:&lv_font_montserrat_48);}
 /* With both oils there are three values: the two beside each other, or on the small screen closer together. */
 y=wide?240:three?203:216;left=2;
 for(i=0;i<6 && left>(state>=3 || oil?1u:0u);i++){
  unsigned id=rest[i];
  if((used&N57_BIT(id)) || !(m->available&N57_BIT(id)))continue;
  used|=N57_BIT(id);
  pair_signal(u,m,id,mid,y,most,f);y+=down;left--;
 }
 if(oil){pair_signal(u,m,N57_OIL_BAR,mid-off,y,off?most/2-8:most,f);if(!off)y+=down;}
 if(state>=3)u->gear_oil=add_pair(u,say(m,"Gearbox oil","Aceite de caja"),n57_display_unit(m,N57_OIL),mid+off,y,off?most/2-8:most,f)->value;
}
