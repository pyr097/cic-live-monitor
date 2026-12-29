/* The 0-100 layout of the Live tab and the history of the particulate filter. Included by ui.c. */
#define SPEED_OLD_MS 5000u
static const char *say(const N57Model *m,const char *en,const char *es){return m->spanish?es:en;}
static lv_obj_t *centred(lv_obj_t *o){lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_CENTER,0);return o;}
static lv_obj_t *card_box(N57Ui *u,const char *title,int x,int y,int w,int h)
{
 lv_obj_t *p=panel(u->screen,x,y,w,h),*o=bar(p,0,0,w,3,ACCENT);
 lv_obj_set_style_radius(o,0,0);
 caps(label(p,title,16,11,w-32,&lv_font_montserrat_14,CAPTION));
 return p;
}
static void timer_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 const N57Timer *t=m->timer;int w=u->width,high=bottom-top-8,left=(w-48)*3/5,right=w-48-left-8,row=(high-78)/(int)N57_BESTS;
 unsigned i;lv_obj_t *p=card_box(u,in_miles(m)?"0-60 mph":"0-100 km/h",24,top,left,high);
 u->timer_time=centred(label(p,"--",16,high/2-92,left-32,&lv_font_montserrat_48,TEXT));
 u->timer_speed=centred(label(p,"--",16,high/2-28,left-32,&lv_font_montserrat_28,CAPTION));
 u->timer_note=centred(label(p,"",16,high/2+22,left-32,&lv_font_montserrat_20,TEXT));
 u->timer_every=centred(label(p,"",16,high-34,left-32,&lv_font_montserrat_14,MUTED));
 p=card_box(u,say(m,"Best times","Mejores tiempos"),32+left,top,right,high);
 for(i=0;i<N57_BESTS;i++){
  char place[8],time[24];
  snprintf(place,sizeof place,"%u",i+1u);
  if(t && i<t->count)snprintf(time,sizeof time,"%.1f s",(double)t->best[i]);else strcpy(time,"--");
  raw_label(p,place,20,34+(int)i*row+(row-22)/2,30,&lv_font_montserrat_20,MUTED);
  raw_label(p,time,60,34+(int)i*row+(row-34)/2,right-76,&lv_font_montserrat_28,i?TEXT:CAPTION);
 }
 centred(label(p,m->times_armed?say(m,"Press again to clear","Pulsar otra vez para borrar"):say(m,"Press: clear times","Pulsar: borrar tiempos"),
   8,high-30,right-16,&lv_font_montserrat_14,m->times_armed?RED:MUTED));
}
static void timer_update(N57Ui *u,const N57Model *m,uint32_t now)
{
 const N57Timer *t=m->timer;char b[64];float s;int fresh=t && t->state!=N57_TIMER_NO_SPEED && (uint32_t)(now-t->at)<SPEED_OLD_MS;
 s=t?n57_timer_now(t,now):0;
 if(t && (s>0 || t->state==N57_TIMER_RUNNING))snprintf(b,sizeof b,"%.1f s",(double)s);else strcpy(b,"--");
 set_text(u->timer_time,b);
 if(!fresh)snprintf(b,sizeof b,"-- %s",in_miles(m)?"mph":"km/h");
 else snprintf(b,sizeof b,"%.0f %s",in_miles(m)?(double)t->speed/N57_KM_PER_MILE:(double)t->speed,in_miles(m)?"mph":"km/h");
 set_text(u->timer_speed,b);
 set_text(u->timer_note,!fresh?say(m,"No speed from the car yet","El coche aun no da velocidad"):
  t->state==N57_TIMER_READY?say(m,"Ready: drive off","Listo: arranca"):
  t->state==N57_TIMER_RUNNING?say(m,"Timing...","Cronometrando..."):say(m,"Stop to start a new run","Para el coche para empezar"));
 set_color(u->timer_note,fresh && t->state==N57_TIMER_READY?0x7fd4ff:TEXT);
 if(t && t->every)snprintf(b,sizeof b,"%s %.1f s",say(m,"Speed updates every","Velocidad cada"),(double)t->every/1000.0);else b[0]=0;
 set_text(u->timer_every,b);
}
/* Day and month of a time of the CIC clock. */
static void date_text(uint32_t unix_time,char out[16])
{
 uint32_t z=unix_time/86400u+719468u,era=z/146097u,doe=z-era*146097u,yoe=(doe-doe/1460u+doe/36524u-doe/146096u)/365u;
 uint32_t doy=doe-(365u*yoe+yoe/4u-yoe/100u),mp=(5u*doy+2u)/153u,day=doy-(153u*mp+2u)/5u+1u,month=mp<10u?mp+3u:mp-9u;
 if(!unix_time)strcpy(out,"--");
 else snprintf(out,16,"%02u.%02u.%02u",(unsigned)day,(unsigned)month,(unsigned)((yoe+era*400u+(month<=2u))%100u));
}
static void number(char *out,size_t n,float v,const char *format){if(v<0)snprintf(out,n,"--");else snprintf(out,n,format,(double)v);}
static void history_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 const N57Dpf *d=m->dpf;int w=u->width,high=bottom-top-8,i,k,rows,full=w-48;
 static const int at[]={2,16,31,43,68,99};
 const float to=in_miles(m)?(float)(1.0/N57_KM_PER_MILE):1.0f;
 const char *distance=in_miles(m)?"%.0f mi":"%.0f km";
 lv_obj_t *p=panel(u->screen,24,top,full,high);
 char b[192],one[32],two[32];float sum=0;unsigned known=0;
 if(!d || (!d->count && !d->soots)){
  centred(label(p,say(m,"No regeneration recorded yet","Aun no hay regeneraciones"),20,high/2-40,full-40,&lv_font_montserrat_28,TEXT));
  centred(label(p,say(m,"It is recorded while the monitor runs","Se anota mientras el monitor funciona"),20,high/2+8,full-40,&lv_font_montserrat_20,MUTED));
 }else{
  const char *head[6];
  for(k=0;k<(int)d->count;k++)if(d->regen[k].km>0){sum+=d->regen[k].km;known++;}
  number(one,sizeof one,known?sum*to/(float)known:-1,distance);number(two,sizeof two,d->km<0?-1:d->km*to,distance);
  label(p,say(m,"Average between regenerations","Media entre regeneraciones"),20,12,full/2-30,&lv_font_montserrat_14,CAPTION);
  raw_label(p,one,20,32,full/2-30,&lv_font_montserrat_28,TEXT);
  label(p,say(m,"Since the last one","Desde la ultima"),full/2,12,full/2-20,&lv_font_montserrat_14,CAPTION);
  raw_label(p,two,full/2,32,full/2-20,&lv_font_montserrat_28,TEXT);
  head[0]=say(m,"Date","Fecha");head[1]=say(m,"Distance","Distancia");head[2]=say(m,"Duration","Duracion");
  head[3]=say(m,"Soot","Hollin");head[4]=say(m,"Result","Resultado");
  for(i=0;i<5;i++)label(p,head[i],full*at[i]/100+8,76,full*(at[i+1]-at[i])/100-8,&lv_font_montserrat_14,MUTED);
  bar(p,12,96,full-24,1,EDGE);
  rows=(high-96-34)/30;if(rows>(int)d->count)rows=(int)d->count;
  for(k=0;k<rows;k++){
   const N57Regen *r=&d->regen[k];const char *cell[5];char date[16],km[32],min[32],soot[48];int y=104+k*30;
   date_text(r->time,date);number(km,sizeof km,r->km<0?-1:r->km*to,distance);number(min,sizeof min,r->minutes,"%.0f min");
   number(one,sizeof one,r->soot_from,"%.1f");number(two,sizeof two,r->soot_to,"%.1f");
   snprintf(soot,sizeof soot,"%.8s > %.8s %.6s",one,two,n57_definition[N57_SOOT].unit);
   cell[0]=date;cell[1]=km;cell[2]=min;cell[3]=r->kind==N57_REGEN_UNSEEN?"--":soot;
   cell[4]=r->kind==N57_REGEN_DONE?say(m,"Finished","Terminada"):r->kind==N57_REGEN_STOPPED?say(m,"Interrupted","Interrumpida"):say(m,"Not seen","No vista");
   for(i=0;i<5;i++)label(p,cell[i],full*at[i]/100+8,y,full*(at[i+1]-at[i])/100-8,&lv_font_montserrat_20,
                         i==4 && r->kind==N57_REGEN_STOPPED?RED:TEXT);
  }
  if(d->soots){
   int n=snprintf(b,sizeof b,"%s (%s):",say(m,"Soot at the start of recent drives","Hollin al empezar los ultimos viajes"),n57_definition[N57_SOOT].unit);
   for(k=(int)d->soots-1;k>=0 && n>0 && n<(int)sizeof b-12;k--)n+=snprintf(b+n,sizeof b-(size_t)n,"  %.1f",(double)d->soot[k]);
   label(p,b,20,high-28,full-40,&lv_font_montserrat_14,CAPTION);
  }
 }
}
