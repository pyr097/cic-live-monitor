/* The engine check and the pull recorder. Included by ui.c. */
static lv_obj_t *righted(lv_obj_t *o){lv_obj_set_style_text_align(o,LV_TEXT_ALIGN_RIGHT,0);return o;}
static lv_obj_t *fit(lv_obj_t *o){fit_caption(o);return o;}
static const char *verdict_text(const N57Model *m,unsigned verdict)
{
 return verdict==N57_GOOD?say(m,"Good","Bien"):verdict==N57_LOOK?say(m,"Take a look","Revisar"):say(m,"Not checked","Sin revisar");
}
static unsigned verdict_color(unsigned verdict){return verdict==N57_GOOD?CAPTION:verdict==N57_LOOK?RED:MUTED;}
static const char *check_note(const N57Model *m,const N57Check *c,char b[96])
{
 if(c->state==N57_CHECK_MEASURE){snprintf(b,96,"%s %u s",say(m,"Measuring...","Midiendo..."),c->left);return b;}
 if(c->state==N57_CHECK_WAIT)return
  c->why==N57_WHY_ENGINE?say(m,"Start the engine","Arranca el motor"):
  c->why==N57_WHY_COLD?say(m,"Warm the engine up first","Primero calienta el motor"):
  c->why==N57_WHY_IDLE?say(m,"Let it idle, car stopped","Al ralenti y parado"):
  c->why==N57_WHY_REGEN?say(m,"Regeneration running, try later","Regenerando, prueba luego"):
  say(m,"Waiting for the values","Esperando los valores");
 return c->done?"":say(m,"Press Run check at idle","Al ralenti: pulsa Revisar");
}
/* A measured value of signal id in the unit on screen, without and with the unit. */
static const char *measured(const N57Model *m,unsigned id,double v,char b[24])
{
 snprintf(b,24,"%.*f",n57_decimals(m,id),n57_convert(m,id,v));return b;
}
static void with_unit(const N57Model *m,unsigned id,double v,char *b,size_t n)
{
 char value[24];snprintf(b,n,"%s %s",measured(m,id,v,value),n57_display_unit(m,id));
}
static void check_row(N57Ui *u,const N57Model *m,const char *title,const char *detail,unsigned verdict,int x,int y,int w,int h)
{
 lv_obj_t *p=card_box(u,title,x,y,w,h);
 lv_obj_set_width(lv_obj_get_child(p,-1),w-190);fit_caption(lv_obj_get_child(p,-1));
 righted(label(p,verdict_text(m,verdict),w-166,9,150,&lv_font_montserrat_14,verdict_color(verdict)));
 if(verdict){
  lv_point_t size;lv_obj_t *t=lv_obj_get_child(p,-1);
  lv_txt_get_size(&size,lv_label_get_text(t),&lv_font_montserrat_14,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  bar(p,w-16-size.x-18,13,10,10,verdict_color(verdict));
 }
 label(p,detail,16,h-32,w-32,&lv_font_montserrat_20,TEXT);
}
static void check_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 const N57Check *c=m->check;static const N57Check none;
 int w=u->width,high=bottom-top-8,left=w>=1100?470:296,x=24+left+10,right=w-24-x,row=(high-84-32)/4;
 int zero,half,step,i,k,plot=left-60;char b[96],detail[96],one[24];lv_obj_t *p;
 static const unsigned items[4]={N57_ITEM_RAIL,N57_ITEM_BOOST,N57_ITEM_DPF,N57_ITEM_COOLANT};
 if(!c)c=&none;
 wide_chip(u,say(m,"Run check","Revisar"),210,130,m->view_button==0);
 wide_chip(u,say(m,"Back","Volver"),350,104,m->view_button==1);
 p=card_box(u,say(m,"Injectors at idle","Inyectores al ralenti"),24,top,left,high);
 label(p,say(m,"Guide limits, not BMW figures","Limites orientativos, no de BMW"),16,31,left-32,&lv_font_montserrat_14,MUTED);
 zero=56+(high-56-86)/2;half=(high-56-86)/2-18;
 step=plot/6;
 bar(p,44,zero,plot,1,LINE);
 for(i=-1;i<=1;i+=2)bar(p,44,zero-i*half*3/4,plot,1,CYAN);
 raw_label(p,"+2",14,zero-half-8,28,&lv_font_montserrat_14,MUTED);
 raw_label(p,"0",14,zero-9,28,&lv_font_montserrat_14,MUTED);
 raw_label(p,"-2",14,zero+half-8,28,&lv_font_montserrat_14,MUTED);
 for(i=0;i<6;i++){
  int cx=44+i*step+step/2,tall=0;float v=0;int has=c->done && (c->has>>i&1u);
  if(has){v=c->value[i];tall=(int)((v<0?-v:v)/2.0f*(float)half);if(tall>half)tall=half;if(tall<2)tall=2;}
  if(has){
   lv_obj_t *o=bar(p,cx-step/4,v>0?zero-tall:zero,step/2,tall,v>(float)N57_LIMIT_CORRECTION || v<-(float)N57_LIMIT_CORRECTION?RED:ACCENT);
   lv_obj_set_style_radius(o,0,0);
   snprintf(one,sizeof one,"%+.2f",(double)v);
   centred(raw_label(p,one,cx-step/2,v>0?zero-tall-19:zero+tall+2,step,&lv_font_montserrat_14,TEXT));
  }
  snprintf(one,sizeof one,"%d",i+1);
  centred(raw_label(p,one,cx-step/2,high-80,step,&lv_font_montserrat_14,TEXT));
 }
 label(p,say(m,"mg/cycle","mg/ciclo"),16,high-56,110,&lv_font_montserrat_14,MUTED);
 if(c->done)righted(label(p,verdict_text(m,c->verdict[N57_ITEM_INJECTORS]),left-166,high-56,150,&lv_font_montserrat_14,
                           verdict_color(c->verdict[N57_ITEM_INJECTORS])));
 centred(fit(label(p,check_note(m,c,b),12,high-31,left-24,&lv_font_montserrat_20,c->state?CAPTION:TEXT)));
 for(k=0;k<4;k++){
  unsigned item=items[k],verdict=c->done?c->verdict[item]:N57_UNKNOWN;const char *title;int y=top+k*(row+8);
  strcpy(detail,"--");
  if(item==N57_ITEM_RAIL){
   title=say(m,"Rail pressure","Presion de rail");
   if(c->done && (c->has>>N57_AT_RAIL&3u)==3u){
    char target[24];with_unit(m,N57_RAIL,c->value[N57_AT_RAIL],one,sizeof one);
    snprintf(detail,sizeof detail,"%s, %s %s",one,say(m,"target","objetivo"),measured(m,N57_RAIL,c->value[N57_AT_RAIL_TARGET],target));
   }
  }else if(item==N57_ITEM_BOOST){
   title=say(m,"Boost at idle","Turbo al ralenti");
   if(c->done && (c->has>>N57_AT_BOOST&3u)==3u){
    char target[24];with_unit(m,N57_MAP,c->value[N57_AT_BOOST],one,sizeof one);
    snprintf(detail,sizeof detail,"%s, %s %s",one,say(m,"target","objetivo"),measured(m,N57_MAP,c->value[N57_AT_BOOST_TARGET],target));
   }
  }else if(item==N57_ITEM_DPF){
   title=say(m,"DPF back pressure at idle","Contrapresion DPF al ralenti");
   if(c->done && (c->has>>N57_AT_DPF&1u)){
    int n;with_unit(m,N57_DPF_DIFF,c->value[N57_AT_DPF],detail,sizeof detail);n=(int)strlen(detail);
    if(c->has>>N57_AT_ASH&1u)snprintf(detail+n,sizeof detail-(size_t)n,", %s %.0f g",say(m,"ash","ceniza"),(double)c->value[N57_AT_ASH]);
   }
  }else{
   title=say(m,"Coolant temperature","Temperatura del refrigerante");
   /* Followed all the time, with or without a check. */
   if(c->seen){
    verdict=n57_check_coolant_verdict(c,c->coolant_at);
    with_unit(m,N57_COOLANT,c->coolant,detail,sizeof detail);
    if(c->warm && c->cold && !c->dropped){
     int n=(int)strlen(detail);
     snprintf(detail+n,sizeof detail-(size_t)n,", %s %u min",say(m,"reached after","alcanzada en"),
       (unsigned)((c->warm_at-c->cold_at+30000u)/60000u));
    }
   }
  }
  check_row(u,m,title,detail,verdict,x,y,right,row);
  if(item==N57_ITEM_COOLANT && c->seen){ /* the same colours as everywhere */
   lv_obj_t *box=lv_obj_get_child(u->screen,-1);
   if(c->coolant<N57_WARM_COOLANT-0.5)set_color(lv_obj_get_child(box,-1),COLD);
   else if(c->coolant>n57_hottest(m,N57_COOLANT)+0.5)set_color(lv_obj_get_child(box,-1),TOO_HOT);
  }
 }
 p=card_box(u,say(m,"Earlier checks","Revisiones anteriores"),x,top+4*(row+8),right,high-4*(row+8));
 if(!c->count)label(p,say(m,"No earlier checks","Aun no hay revisiones"),16,42,right-32,&lv_font_montserrat_20,MUTED);
 for(k=0;k<(int)c->count && k<4;k++){
  const N57CheckRecord *r=&c->record[k];unsigned looks=0;char date[16];int cw=(right-24)/4;
  for(i=0;i<N57_ITEMS;i++)looks+=r->look>>i&1u;
  date_text(r->time,date);
  raw_label(p,date,16+k*cw,32,cw-4,&lv_font_montserrat_14,MUTED);
  if(looks)snprintf(b,sizeof b,"%u %s",looks,say(m,"to look at","por revisar"));
  else snprintf(b,sizeof b,"%s",say(m,"All good","Todo bien"));
  fit(label(p,b,16+k*cw,54,cw-4,&lv_font_montserrat_14,looks?RED:CAPTION));
 }
}
/* One graph of the pull: the measured value and, thinner, its target. */
static void pull_graph(N57Ui *u,const N57Model *m,const N57Pull *q,int first,const char *title,int floor_value,int x,int y,int w,int h)
{
 lv_obj_t *p=card_box(u,title,x,y,w,h);
 unsigned id=first==N57_TRACE_BOOST?N57_MAP:N57_RAIL;float low,top_value;
 int left=58,top=36,wide=w-left-16,high=h-top-28,i,k;char b[96];
 int petrol=first==N57_TRACE_RAIL && !strncmp(m->identity,"DME / ",6),ceiling=floor_value+(petrol?100:1000);
 lv_obj_set_width(lv_obj_get_child(p,-1),w-220);fit_caption(lv_obj_get_child(p,-1));
 bar(p,w-208,17,22,3,RED);label(p,say(m,"Actual","Real"),w-180,10,70,&lv_font_montserrat_14,TEXT);
 bar(p,w-104,18,22,2,CAPTION);label(p,say(m,"Target","Objetivo"),w-76,10,70,&lv_font_montserrat_14,TEXT);
 if(q->state==N57_PULL_DONE)
  for(k=first;k<first+2;k++)while(q->peak[k]>(float)ceiling)ceiling+=petrol?50:500;
 else ceiling=floor_value+(petrol?200:2000);
 low=(float)floor_value;top_value=(float)ceiling;n57_scale(m,id,&low,&top_value);
 for(i=0;i<3;i++){
  bar(p,left,top+high*i/2,wide,1,LINE);
  snprintf(b,sizeof b,"%.0f",(double)(top_value-(top_value-low)*(float)i/2.0f));
  righted(raw_label(p,b,4,top+high*i/2-9,left-10,&lv_font_montserrat_14,MUTED));
 }
 for(i=0;i<=10;i+=2){
  snprintf(b,sizeof b,"%d s",i);
  centred(raw_label(p,b,left+wide*i/10-(i==10?30:18),top+high+5,i==10?44:36,&lv_font_montserrat_14,MUTED));
 }
 if(q->state!=N57_PULL_DONE)return;
 for(k=first+1;k>=first;k--){ /* the target first: the measured line lies on top */
  lv_point_t *at=u->pull_line[k];unsigned j,n=q->n[k];lv_obj_t *o;
  if(n<2)continue;
  for(j=0;j<n;j++){
   float v=((float)n57_convert(m,id,q->point[k][j].value)-low)/(top_value-low);
   v=v<0?0:(v>1?1:v);
   at[j].x=(lv_coord_t)((int)q->point[k][j].ms*wide/(int)N57_PULL_MS);at[j].y=(lv_coord_t)(high-(int)(v*(float)high));
  }
  o=lv_line_create(p);lv_obj_remove_style_all(o);lv_line_set_points(o,at,(uint16_t)n);
  lv_obj_set_pos(o,left,top);lv_obj_set_size(o,wide,high+1);
  lv_obj_set_style_line_width(o,k==first?3:2,0);lv_obj_set_style_line_color(o,lv_color_hex(k==first?RED:CAPTION),0);
  lv_obj_set_style_line_opa(o,LV_OPA_COVER,0);lv_obj_set_style_line_rounded(o,0,0);
 }
}
static void pull_box(N57Ui *u,const char *title,const char *value,const char *below,int x,int y,int w,int h)
{
 lv_obj_t *p=card_box(u,title,x,y,w,h);
 raw_label(p,value,16,31,w-32,&lv_font_montserrat_28,TEXT);
 if(below[0])label(p,below,16,h-23,w-32,&lv_font_montserrat_14,MUTED);
}
static void pull_page(N57Ui *u,const N57Model *m,int top,int bottom)
{
 const N57Pull *q=m->pull;static const N57Pull none;
 int w=u->width,high=bottom-top-8,side=w>=1100?290:200,wide=w-48-side-10,each=(high-8)/2,box=(high-24)/4;
 int x=24+wide+10,done,i;char value[48],below[64],b[96];const char *note=NULL;lv_obj_t *o;
 if(!q)q=&none;
 done=q->state==N57_PULL_DONE;
 wide_chip(u,say(m,"Record","Grabar"),210,130,m->view_button==0);
 wide_chip(u,say(m,"Back","Volver"),350,104,m->view_button==1);
 pull_graph(u,m,q,N57_TRACE_BOOST,say(m,"Boost (abs.)","Turbo (abs.)"),1000,24,top,wide,each);
 snprintf(b,sizeof b,"%s (%s)",say(m,"Rail pressure","Presion de rail"),n57_display_unit(m,N57_RAIL));
 pull_graph(u,m,q,N57_TRACE_RAIL,b,0,24,top+each+8,wide,high-each-8);
 if(q->state==N57_PULL_OFF)note=say(m,"Press Record, then accelerate hard","Pulsa Grabar y acelera a fondo");
 else if(q->state==N57_PULL_ARMED)note=say(m,"Ready: accelerate hard","Listo: acelera a fondo");
 else if(q->state==N57_PULL_RUNNING){snprintf(b,sizeof b,"%s %u s",say(m,"Recording...","Grabando..."),q->left);note=b;}
 if(note){
  o=centred(label(u->screen,note,24+62,top+each/2-6,wide-70,w>=1100?&lv_font_montserrat_28:&lv_font_montserrat_20,q->state?CAPTION:TEXT));fit_caption(o);
  centred(label(u->screen,say(m,"Only where safe and legal","Solo donde sea seguro y legal"),94,top+each/2+34,wide-90,&lv_font_montserrat_14,MUTED));
 }
 for(i=0;i<4;i++){
  const char *title;int y=top+i*(box+8),k=i==0?N57_TRACE_BOOST:N57_TRACE_RAIL;
  strcpy(value,"--");below[0]=0;
  if(i<2){
   title=i?say(m,"Peak rail","Rail maximo"):say(m,"Peak boost","Turbo maximo");
   unsigned id=i?N57_RAIL:N57_MAP;char target[24];
   if(done && q->n[k])with_unit(m,id,q->peak[k],value,sizeof value);
   if(done && q->n[k+1])snprintf(below,sizeof below,"%s %s",say(m,"target","objetivo"),measured(m,id,q->peak[k+1],target));
  }else if(i==2){
   title=say(m,"Peak exhaust","Escape maximo");
   if(done && q->exhaust>=0)with_unit(m,N57_EGT,q->exhaust,value,sizeof value);
  }else{
   title=say(m,"Engine speed","Regimen");
   if(done && q->rpm_to>=0)snprintf(value,sizeof value,"%.0f-%.0f",(double)q->rpm_from,(double)q->rpm_to);
   if(done)strcpy(below,"rpm");
  }
  pull_box(u,title,value,below,x,y,side,box);
 }
}
