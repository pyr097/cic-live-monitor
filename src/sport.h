/* Sport displays: the Driving gauges as power and torque dials. Included by ui.c.
 * The dial face is painted once into an image, so a moving needle only copies pixels back. */
#define SPORT_R 170
#define SPORT_W (2*SPORT_R+12)
#define SPORT_H (SPORT_R+6+SPORT_R*6/10+6)
static lv_color_t sport_pixels[SPORT_W*SPORT_H];
static lv_img_dsc_t sport_image;
static int sport_radius;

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
/* Centre of the number at quarter k of the scale, from the centre of the dial. */
static void number_at(int r,int k,int *x,int *y)
{
 int c,s;direction(145*16+1000*k,&c,&s);
 *x=c*(r*73/100)/32767;*y=s*(r*73/100)/32767;
}
/* A radial stroke from radius r0 to r1; it stops short of the numbers. */
static void stroke(int w,int h,int r,int a16,int r0,int r1,int half16,unsigned color,int numbers)
{
 int c,s,x,y,k,cx=r+6,cy=r+6;direction(a16,&c,&s);
 for(y=0;y<h;y++)for(x=0;x<w;x++){
  int dx=x-cx,dy=y-cy,along=(dx*c+dy*s)/32767,off,cover;
  if(along<r0 || along>r1)continue;
  off=(dx*s-dy*c)/2048;if(off<0)off=-off; /* sixteenths of a pixel */
  cover=clamp256((half16+8-off)*16);if(!cover)continue;
  if(numbers)for(k=0;k<5;k++){
   int nx,ny;number_at(r,k,&nx,&ny);
   if(dx>nx-25 && dx<nx+25 && dy>ny-14 && dy<ny+14){cover=0;break;}
  }
  if(cover){
   lv_color_t old=sport_pixels[y*w+x];
   unsigned base=((unsigned)old.ch.red<<16)|((unsigned)old.ch.green<<8)|old.ch.blue;
   sport_pixels[y*w+x]=lv_color_hex(blend(base,color,cover));
  }
 }
}
static void sport_face(int r)
{
 int w=2*r+12,h=r+6+r*6/10+6,x,y,i,cx=r+6,cy=r+6;
 if(r==sport_radius)return;
 for(y=0;y<h;y++)for(x=0;x<w;x++){
  int dx=x-cx,dy=y-cy,d=isq((dx*dx+dy*dy)*256),inner=r*53*16/100,outer=r*16,mid=r*80*16/100;
  unsigned color=BG;
  if(dy*1000<=(dx<0?-dx:dx)*700){ /* not in the open bottom of the dial */
   if(d>=inner-8 && d<=outer){
    unsigned band=d<mid?blend(0x2a0806,0x4a100c,clamp256((d-inner)*256/(mid-inner)))
                       :blend(0x4a100c,0xb52a1e,clamp256((d-mid)*256/(outer-mid)));
    color=blend(BG,band,clamp256((d-inner+8)*16));
   }
   if(d>outer && d<outer+96)color=blend(BG,0xff3b30,(outer+96-d)*96/96); /* glow */
   {int off=d-outer;if(off<0)off=-off;if(off<32)color=blend(color,0xff7a68,clamp256((28-off)*16));}
   {int off=d-(outer-112);if(off<0)off=-off;if(off<16)color=blend(color,0xc0453a,clamp256((16-off)*16));}
  }
  sport_pixels[y*w+x]=lv_color_hex(color);
 }
 for(i=0;i<=64;i++)stroke(w,h,r,145*16+i*4000/64,r-6,r-1,8,0xff9a8a,0);
 for(i=0;i<=8;i++)stroke(w,h,r,145*16+i*4000/8,r*53/100,r,20,0xff7462,1);
 sport_image.header.always_zero=0;sport_image.header.cf=LV_IMG_CF_TRUE_COLOR;
 sport_image.header.w=(uint32_t)w;sport_image.header.h=(uint32_t)h;
 sport_image.data_size=(uint32_t)(w*h)*sizeof(lv_color_t);sport_image.data=(const uint8_t *)sport_pixels;
 sport_radius=r;
}
/* The needle starts outside the centre readout and ends in a glowing tip. */
static void sport_needle(lv_event_t *event)
{
 lv_obj_draw_part_dsc_t *d=lv_event_get_draw_part_dsc(event);
 lv_point_t *a,*b;int dx,dy;
 if(!d || d->type!=LV_METER_DRAW_PART_NEEDLE_LINE || !d->p1 || !d->p2)return;
 a=(lv_point_t *)d->p1;b=(lv_point_t *)d->p2;
 if(lv_event_get_code(event)==LV_EVENT_DRAW_PART_BEGIN){
  dx=b->x-a->x;dy=b->y-a->y;a->x=(lv_coord_t)(a->x+dx*42/100);a->y=(lv_coord_t)(a->y+dy*42/100);
 }else{
  lv_draw_line_dsc_t tip=*d->line_dsc;lv_point_t from;
  dx=b->x-a->x;dy=b->y-a->y;from.x=(lv_coord_t)(b->x-dx/6);from.y=(lv_coord_t)(b->y-dy/6);
  tip.width=9;tip.color=lv_color_hex(0xff8a60);lv_draw_line(d->draw_ctx,&tip,&from,b);
  tip.width=3;tip.color=lv_color_hex(0xfff3ea);lv_draw_line(d->draw_ctx,&tip,a,b);
 }
}
/* Turns a needle. LVGL draws it at whole degrees and would repaint from the centre of the dial; the visible part begins
 * outside the centre (sport_needle), so only that is repainted, and nothing while the degree stays the same. */
static void sport_turn(N57Ui *u,unsigned g,int value)
{
 lv_meter_indicator_t *n=u->needle[g];int range=u->dial_max[g]-u->dial_min[g],r=lv_obj_get_width(u->gauge[g])/2,k;
 int angle[2]={145+(n->end_value-u->dial_min[g])*250/range,145+(value-u->dial_min[g])*250/range};lv_area_t dial;
 n->end_value=value;
 if(angle[0]==angle[1])return;
 lv_obj_get_coords(u->gauge[g],&dial);
 for(k=0;k<2;k++){
  int c=lv_trigo_sin((int16_t)(angle[k]+90)),s=lv_trigo_sin((int16_t)angle[k]),x0=c*(r*42/100)/32767,x1=c*r/32767,y0=s*(r*42/100)/32767,y1=s*r/32767;lv_area_t a;
  a.x1=(lv_coord_t)(dial.x1+r+(x0<x1?x0:x1)-8);a.x2=(lv_coord_t)(dial.x1+r+(x0<x1?x1:x0)+8);
  a.y1=(lv_coord_t)(dial.y1+r+(y0<y1?y0:y1)-8);a.y2=(lv_coord_t)(dial.y1+r+(y0<y1?y1:y0)+8);
  lv_obj_invalidate_area(u->gauge[g],&a);
 }
}
static lv_obj_t *centered(lv_obj_t *p,const char *s,int cx,int y,int w,const lv_font_t *font,unsigned color)
{
 lv_obj_t *o=label(p,s,cx-w/2,y,w,font,color);lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;
}
/* Art that others are drawn over (the UI test skips it in its overlap check). */
static void art(lv_obj_t *o){lv_obj_add_flag(o,LV_OBJ_FLAG_USER_1);}
/* The top of the power and torque scales, in the unit on screen. */
static int sport_max(const N57Model *m,unsigned id)
{
 if(id==N57_TORQUE)return !strcmp(n57_display_unit(m,id),"lb-ft")?480:640;
 return m->power==N57_POWER_KW?360:400;
}
static void sport_dial(N57Ui *u,const N57Model *m,unsigned g,unsigned id,int cx,int cy,int r)
{
 int k,max=sport_max(m,id);char text[8];
 lv_obj_t *face=lv_img_create(u->screen),*o;lv_meter_scale_t *scale;
 art(face);lv_img_set_src(face,&sport_image);lv_obj_set_pos(face,cx-r-6,cy-r-6);
 for(k=0;k<5;k++){
  int x,y;number_at(r,k,&x,&y);snprintf(text,sizeof text,"%d",max*k/4);
  centered(u->screen,text,cx+x,cy+y-11,56,&lv_font_montserrat_20,TEXT);
 }
 centered(u->screen,id==N57_TORQUE?n57_display_unit(m,id):power_unit(m),cx,cy-44,130,&lv_font_montserrat_48,TEXT);
 u->value_fonts[id]=&lv_font_montserrat_28;
 u->values[id]=centered(u->screen,"--",cx,cy+14,110,&lv_font_montserrat_28,TEXT);
 centered(u->screen,id==N57_POWER?(spanish?"Potencia":"Power"):(spanish?"Par motor":"Torque"),cx,cy+r*82/100,2*r,&lv_font_montserrat_28,TEXT);
 o=lv_meter_create(u->screen);u->gauge[g]=o;u->gauge_id[g]=id;
 lv_obj_remove_style_all(o);lv_obj_set_pos(o,cx-r,cy-r);lv_obj_set_size(o,2*r,2*r);
 scale=lv_meter_add_scale(o);lv_meter_set_scale_ticks(o,scale,0,0,0,lv_color_hex(LINE));
 lv_meter_set_scale_range(o,scale,0,max,250,145);
 u->dial_min[g]=0;u->dial_max[g]=max;
 u->dial_scale[g]=1.0f;
 u->needle[g]=lv_meter_add_needle_line(o,scale,5,lv_color_hex(0xfff3ea),0);
 lv_obj_add_event_cb(o,sport_needle,LV_EVENT_DRAW_PART_BEGIN,NULL);
 lv_obj_add_event_cb(o,sport_needle,LV_EVENT_DRAW_PART_END,NULL);
}
/* The session peaks under the live numbers. Called on every update. */
static void sport_update(N57Ui *u,const N57Model *m)
{
 unsigned g; double v;
 for(g=0;g<2;g++){
  unsigned id=g?N57_TORQUE:N57_POWER;char text[24]="";
  if(m->peak_valid[id]){
   v=n57_convert(m,id,m->peaks[id]);
   snprintf(text,sizeof text,"max %.0f",v>0?v:0);
  }
  if(u->peak[g] && strcmp(lv_label_get_text(u->peak[g]),text))lv_label_set_text(u->peak[g],text);
 }
}
static void drive_sport(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count)
{
 int w=u->width,wide=w>=1100,r=wide?SPORT_R:135,cx=w*(wide?33:31)/100,cy=222;
 unsigned i,n=0,other[4];
 const lv_font_t *f=wide?&lv_font_montserrat_40:&lv_font_montserrat_20;
 for(i=0;i<count && n<4;i++)if(ids[i]!=N57_POWER && ids[i]!=N57_TORQUE)other[n++]=ids[i];
 u->sport=1;sport_face(r);
 sport_dial(u,m,0,N57_POWER,cx,cy,r);sport_dial(u,m,1,N57_TORQUE,w-cx,cy,r);
 {
  u->peak[0]=centered(u->screen,"",cx,cy+52,110,&lv_font_montserrat_14,0xffc247);
  u->peak[1]=centered(u->screen,"",w-cx,cy+52,110,&lv_font_montserrat_14,0xffc247);
 }
 for(i=0;i<n;i++){
  unsigned id=other[i];int right=i&1u;lv_obj_t *name,*value;
  if(i<2){ /* beside the dials */
   int width=wide?190:100,x=right?w-24-width:22,y=wide?180:190;
   name=label(u->screen,live_name(id),x,y,width,&lv_font_montserrat_14,0x5fc8f5);
   value=label(u->screen,"--",x,y+22,width,f,TEXT);u->value_fonts[id]=f;
  }else {corner_signal(u,id,(int)i-2);continue;}
  caps(name);u->values[id]=value;
  if(right){lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_RIGHT,0);lv_obj_set_style_text_align(value,LV_TEXT_ALIGN_RIGHT,0);}
 }
}
