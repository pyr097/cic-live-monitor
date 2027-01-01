/* The two values at the top right of the Live tab and of the acceleration times. Included by ui.c. */
static lv_obj_t *corner_value(N57Ui *u,const char *caption,int right)
{
 static const lv_font_t *const names[]={&lv_font_montserrat_20,&n57_font_16,&lv_font_montserrat_14};
 int wide=u->width>=1100,half=wide?256:190,x=u->width-24-(2-right)*half,name=half*48/100,cut=right?0:wide?36:18; /* cut: the gap between the two */
 const lv_font_t *f=wide?&lv_font_montserrat_28:&n57_font_24;char text[64];
 lv_obj_t *o=label(u->screen,caption,x,24-(wide?22:17)/2,name-6,names[!wide],CAPTION),*value;
 n57_upper(text,lv_label_get_text(o),sizeof text);lv_label_set_text(o,text);lv_obj_set_style_text_letter_space(o,1,0);
 /* Down to the middle size, then a shorter name, and then again the largest size that name allows. */
 fit_size(o,names+!wide,wide?2:1);fit_caption(o);fit_size(o,names+!wide,wide?3:2);
 value=label(u->screen,"--",x+name,24-f->line_height/2-(wide?2:1),half-name-cut,f,TEXT);
 lv_obj_set_style_text_align(value,LV_TEXT_ALIGN_RIGHT,0);return value;
}
static void corner_signal(N57Ui *u,unsigned id,int right)
{
 u->cornered|=N57_BIT(id);u->values[id]=corner_value(u,live_name(id),right);u->value_fonts[id]=u->width>=1100?&lv_font_montserrat_28:&n57_font_24;
}
