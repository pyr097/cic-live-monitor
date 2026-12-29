/* The Bars layout: up to four slanted bars, filled to a marker, in the colours of the Sport dials.
 * Included by ui.c. All bars look the same, so an empty and a full one are painted once each (and once
 * more in blue for cold oil); drawing a bar copies the two parts, and a moving marker repaints only
 * the strip it crosses. */
#define SLANT 0.55f        /* pixels to the right per pixel up */
#define SLANT_H 236        /* of the bar itself */
#define SLANT_TOP 12       /* above it, for the outline */
#define SLANT_LEFT(bw) ((bw)>50?40:24) /* before its foot */
#define SLANT_WIDTH(bw) (SLANT_LEFT(bw)+(bw)+152)
#define SLANT_W SLANT_WIDTH(64) /* the widest */
#define SLANT_ALL (SLANT_H+2*SLANT_TOP)
static lv_color_t slant_pixels[4][SLANT_W*SLANT_ALL]; /* red empty, red full, blue empty, blue full */
static lv_img_dsc_t slant_image[4];
static int slant_done[2];  /* bar width each pair was painted for */

static float slant_edge(float d){return d<=-0.5f?0.0f:(d>=0.5f?1.0f:d+0.5f);}
static void slant_mix(float c[3],unsigned rgb,float a)
{
 c[0]+=((float)((rgb>>16)&255)-c[0])*a;c[1]+=((float)((rgb>>8)&255)-c[1])*a;c[2]+=((float)(rgb&255)-c[2])*a;
}
/* How much of the pixel is in the strip from a to b (measured along the foot) and y0 to y1. */
static float slant_in(float x,float y,float a,float b,float y0,float y1)
{
 float foot=x-((float)(SLANT_TOP+SLANT_H)-y)*SLANT;
 if(foot<a-1.0f || foot>b+1.0f || y<y0-1.0f || y>y1+1.0f)return 0.0f;
 return slant_edge((foot-a)*0.876f)*slant_edge((b-foot)*0.876f)*slant_edge(y-y0)*slant_edge(y1-y);
}
static void slant_paint(int blue,int bw)
{
 int k,x,y,w=SLANT_WIDTH(bw);float b=(float)SLANT_LEFT(bw),e=b+(float)bw,out=e+10.0f,y0=SLANT_TOP,y1=SLANT_TOP+SLANT_H,foot=bw>50?34.0f:20.0f;
 if(slant_done[blue]==bw)return;
 for(k=0;k<2;k++){
  lv_color_t *p=slant_pixels[blue*2+k];lv_img_dsc_t *d=&slant_image[blue*2+k];
  for(y=0;y<SLANT_ALL;y++)for(x=0;x<w;x++){
   float c[3]={(BG>>16)&255,(BG>>8)&255,BG&255},f[3],px=(float)x+0.5f,py=(float)y+0.5f,up=(y1-py)/(float)SLANT_H,a;
   unsigned line=blue?COLD:0xff7a68;
   a=slant_in(px,py,b,e,y0,y1);
   if(a>0.0f){
    if(k){unsigned low=blue?0x1a4a72:0x7a2018;
     f[0]=(float)((low>>16)&255);f[1]=(float)((low>>8)&255);f[2]=(float)(low&255);
     slant_mix(f,blue?0x3590dc:ACCENT,up<0.0f?0.0f:(up>1.0f?1.0f:up));
    }else {f[0]=blue?0x0c:0x2a;f[1]=blue?0x1c:0x08;f[2]=blue?0x2b:0x06;}
    c[0]+=(f[0]-c[0])*a;c[1]+=(f[1]-c[1])*a;c[2]+=(f[2]-c[2])*a;
   }
   /* the outline: the right side, with a short line above and a longer one below */
   slant_mix(c,line,slant_in(px,py,out,out+6.0f,y0-9.0f,y1+9.0f));
   slant_mix(c,line,slant_in(px,py,b+4.0f,out+6.0f,y0-9.0f,y0-6.5f));
   slant_mix(c,line,slant_in(px,py,b-foot,out+6.0f,y1+6.5f,y1+9.0f));
   if(bw<=50 && c[0]==(float)((BG>>16)&255) && c[1]==(float)((BG>>8)&255) && c[2]==(float)(BG&255))p[y*w+x]=LV_COLOR_CHROMA_KEY;
   else p[y*w+x]=lv_color_make((uint8_t)(c[0]+0.5f),(uint8_t)(c[1]+0.5f),(uint8_t)(c[2]+0.5f));
  }
  d->header.always_zero=0;d->header.cf=bw<=50?LV_IMG_CF_TRUE_COLOR_CHROMA_KEYED:LV_IMG_CF_TRUE_COLOR; /* narrow ones overlap: see through */d->header.w=(uint32_t)w;d->header.h=SLANT_ALL;
  d->data_size=(uint32_t)(w*SLANT_ALL)*sizeof *p;d->data=(const uint8_t *)p;
 }
 slant_done[blue]=bw;
}
static void slant_part(lv_draw_ctx_t *ctx,const lv_area_t *box,int y1,int y2,const lv_img_dsc_t *image)
{
 const lv_area_t *was=ctx->clip_area;lv_area_t part=*box,clip;lv_draw_img_dsc_t d;
 part.y1=(lv_coord_t)y1;part.y2=(lv_coord_t)y2;
 if(y1>y2 || !_lv_area_intersect(&clip,was,&part))return;
 lv_draw_img_dsc_init(&d);ctx->clip_area=&clip;lv_draw_img(ctx,&d,box,image);ctx->clip_area=was;
}
static void slant_box(lv_draw_ctx_t *ctx,int x1,int y1,int x2,int y2,int opa)
{
 lv_draw_rect_dsc_t d;lv_area_t a;
 if(opa<4)return;
 lv_draw_rect_dsc_init(&d);d.bg_color=lv_color_hex(NEEDLE);d.bg_opa=(lv_opa_t)opa;
 a.x1=(lv_coord_t)x1;a.y1=(lv_coord_t)y1;a.x2=(lv_coord_t)x2;a.y2=(lv_coord_t)y2;lv_draw_rect(ctx,&d,&a);
}
static void slant_draw(lv_event_t *event)
{
 const N57Slant *s=lv_event_get_user_data(event);lv_draw_ctx_t *ctx=lv_event_get_draw_ctx(event);
 lv_area_t box;const lv_img_dsc_t *image=&slant_image[s->cold?2:0];int mark;
 lv_obj_get_coords(lv_event_get_target(event),&box);
 if(s->pos<0){slant_part(ctx,&box,box.y1,box.y2,image);return;} /* no value */
 mark=box.y1+SLANT_TOP+s->pos/8;
 slant_part(ctx,&box,box.y1,mark-1,image);slant_part(ctx,&box,mark,box.y2,image+1);
 /* The marker between two pixels, so that a slow change glides instead of stepping. */
 {float x=(float)(box.x1+SLANT_LEFT(s->width))+((float)SLANT_H-(float)s->pos/8.0f)*SLANT-7.0f;
  int left=(int)x,fx=(int)((x-(float)left)*255.0f),fy=(s->pos&7)*255/8,right=left+s->width+19;
  slant_box(ctx,left+1,mark-1,right-1,mark+1,255);
  slant_box(ctx,left+1,mark-2,right-1,mark-2,255-fy);slant_box(ctx,left+1,mark+2,right-1,mark+2,fy);
  slant_box(ctx,left,mark-1,left,mark+1,255-fx);slant_box(ctx,right,mark-1,right,mark+1,fx);}
}
static const char *slant_name(unsigned id)
{
 return id==N57_TORQUE?(spanish?"Par motor":"Torque"):id==N57_POWER?(spanish?"Potencia":"Power"):
  id==N57_BOOST?(spanish?"Turbo":"Boost"):n57_definition[id].name;
}
static void drive_slant(N57Ui *u,const N57Model *m,const unsigned *ids,unsigned count)
{
 static const unsigned first[]={N57_TORQUE,N57_POWER,N57_BOOST,N57_OIL,N57_COOLANT,N57_RPM};
 unsigned order[N57_DRIVE_SLOTS],n=0,i,j,bars;N57Mask used=0;
 int w=u->width,wide=w>=1100,pitch=wide?w/4:190,bw=wide?64:44,left;
 for(i=0;i<sizeof first/sizeof *first;i++)for(j=0;j<count;j++)if(ids[j]==first[i] && n<N57_DRIVE_SLOTS){order[n++]=first[i];used|=N57_BIT(first[i]);}
 for(j=0;j<count && n<N57_DRIVE_SLOTS;j++)if(!(used&N57_BIT(ids[j])))order[n++]=ids[j];
 bars=n<4?n:4;left=(w-(int)bars*pitch)/2;
 slant_paint(0,bw);
 for(i=0;i<bars;i++){
  unsigned id=order[i];N57Slant *s=&u->slant[i];int foot=left+(int)i*pitch+(wide?70:4),x=foot-(wide?24:0);
  const lv_font_t *f=wide?&lv_font_montserrat_40:&lv_font_montserrat_28;
  memset(s,0,sizeof *s);s->id=id;s->width=bw;s->pos=-2;
  if(id==N57_POWER || id==N57_TORQUE){s->min=0;s->max=(float)sport_max(m,id);}
  else {
   s->min=0;s->max=id==N57_BOOST?3:id==N57_OIL || id==N57_COOLANT?150:id==N57_RPM?rpm_max(m):(float)n57_definition[id].max;
   n57_scale(m,id,&s->min,&s->max);
   if(id!=N57_RPM && (id==N57_OIL || id==N57_COOLANT))s->min=(float)n57_convert(m,id,0); /* the bars start at 0 C */
  }
  s->box=lv_obj_create(u->screen);lv_obj_remove_style_all(s->box);art(s->box);
  lv_obj_set_pos(s->box,foot-SLANT_LEFT(bw),50);lv_obj_set_size(s->box,SLANT_WIDTH(bw),SLANT_ALL);
  lv_obj_clear_flag(s->box,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(s->box,slant_draw,LV_EVENT_DRAW_MAIN,s);
  caps(label(u->screen,slant_name(id),x,312,pitch-(wide?80:24),&lv_font_montserrat_14,CAPTION));
  u->values[id]=label(u->screen,"--",x-1,328,wide?170:112,f,TEXT);u->value_fonts[id]=f;
  s->unit=label(u->screen,n57_display_unit(m,id),x+80,wide?346:340,pitch/3,wide?&lv_font_montserrat_20:&lv_font_montserrat_14,TEXT);
  if(id==N57_POWER || id==N57_TORQUE)
   u->peak[id==N57_TORQUE]=raw_label(u->screen,"",x,wide?376:364,110,&lv_font_montserrat_14,0xffc247);
 }
 u->slants=bars;
 /* The rest at the top right, the coolant outermost as on the Sport page. */
 if(n==bars+2 && order[bars]==N57_COOLANT){order[bars]=order[bars+1];order[bars+1]=N57_COOLANT;}
 for(;i<n && i<bars+2;i++)sport_corner(u,order[i],(int)(i-bars));
}
/* Called on every update, after the numbers. */
static void slant_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 unsigned i;
 for(i=0;i<u->slants;i++){
  N57Slant *s=&u->slant[i];int valid=n57_valid(m,s->id,now),pos=-1,cold=s->id==N57_OIL && oil_cold(m,now);float target=0;lv_point_t size;char digits[24];
  if(valid){
   target=((float)n57_display_value(m,s->id)-s->min)/(s->max-s->min);
   target=target<0?0:(target>1?1:target);
   if(m->sample[s->id].stamp!=s->stamp){s->gap=m->sample[s->id].stamp-s->stamp;s->stamp=m->sample[s->id].stamp;}
   if(s->pos<0 || !u->ease){s->shown=s->from=s->to=target;s->at=now;s->ms=1;}
   else {
    uint32_t gone;
    if(target!=s->to){
     /* As long as the samples are apart and a little more: still moving if the next one is late. */
     uint32_t apart=s->gap+s->gap/5u;
     s->ms=apart<NEEDLE_MIN_MS?NEEDLE_MIN_MS:(apart>NEEDLE_MAX_MS?NEEDLE_MAX_MS:apart);
     s->from=s->shown;s->to=target;s->at=now;
    }
    gone=now-s->at;s->shown=gone>=s->ms?target:s->from+(target-s->from)*(float)gone/(float)s->ms;
   }
   pos=(int)((1.0f-s->shown)*(float)(SLANT_H*8)+0.5f);
  }
  if(cold)slant_paint(1,s->width);
  if(cold!=s->cold || (pos<0)!=(s->pos<0))lv_obj_invalidate(s->box);
  else if(pos!=s->pos){
   lv_area_t a;int low=pos<s->pos?pos:s->pos,high=pos<s->pos?s->pos:pos;
   low/=8;high=high/8+1;
   lv_obj_get_coords(s->box,&a); /* only the strip between the old marker and the new one */
   a.x2=(lv_coord_t)(a.x1+SLANT_LEFT(s->width)+(int)((float)(SLANT_H-low)*SLANT)+s->width+15);
   a.x1=(lv_coord_t)(a.x1+SLANT_LEFT(s->width)+(int)((float)(SLANT_H-high)*SLANT)-9);
   a.y2=(lv_coord_t)(a.y1+SLANT_TOP+high+3);a.y1=(lv_coord_t)(a.y1+SLANT_TOP+low-3);
   lv_obj_invalidate_area(s->box,&a);
  }
  s->pos=pos;s->cold=cold;
  /* The unit follows the number, by how many digits it has: their widths differ and it would tremble. */
  {const char *n=lv_label_get_text(u->values[s->id]);unsigned k;
   for(k=0;n[k] && k<sizeof digits-1;k++)digits[k]=n[k]>='0' && n[k]<='9'?'0':n[k];
   digits[k]=0;}
  lv_txt_get_size(&size,digits,lv_obj_get_style_text_font(u->values[s->id],0),0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  {int x=lv_obj_get_x(u->values[s->id])+size.x+(u->width>=1100?8:5);
   if(x!=s->unit_x){lv_obj_set_x(s->unit,(lv_coord_t)x);s->unit_x=x;}}
 }
}
