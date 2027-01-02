#ifndef N57_UI_H
#define N57_UI_H
#include "screens.h"
#include "lvgl/lvgl.h"
/* A bar, a dial or a row of shift lights on its way to the latest sample; all zero: nothing shown yet. */
typedef struct { float shown,from,to; uint32_t at,ms; } N57Glide;
/* What a widget of the user has on the screen (screens.h). */
typedef struct {
 lv_obj_t *value,*bar,*gauge,*chart,*seg[24];
 lv_meter_indicator_t *needle;lv_chart_series_t *series[3];const lv_font_t *font;
 float min,max,scale;int cached,decimals; /* in the unit on screen; scale: integers of the dial per unit */
 N57Glide glide; /* 0..1 of the scale */
 unsigned segments,lit,drawn,every;
} N57UserUi;
#define N57_NO_VALUE -1e9f
/* One slanted bar of the Bars layout (slant.h). pos: from its top to the marker in eighths of a pixel, -1 without a value. */
typedef struct {
 lv_obj_t *box,*unit;unsigned id;int width,pos,cold,unit_x;
 float min,max,from,to,shown;uint32_t at,ms,stamp,gap; /* the glide, 0..1 of the bar; gap: between the last two samples */
} N57Slant;
/* A number of a scale: where on it, and the middle of its line. */
typedef struct { lv_obj_t *label; int at,near,y; } N57Mark;
/* A value and its unit, centred together. */
typedef struct { lv_obj_t *value,*unit; const lv_font_t *font; int cx,most,shown; } N57Pair;
typedef struct {
 lv_obj_t *speed; /* of the car, at the top right or in the middle of G series */
 int speed_bare; /* its unit stands beside it */
 lv_obj_t *run_time,*run_unit,*run_speed,*run_bar,*run_note[2],*run_every; /* acceleration times */
 unsigned overview; /* the Overview layout is drawn */
 unsigned warnings,noticed; /* N57_WARN_* of the last update, and those the message at the top left was made of */
 lv_obj_t *notice;
 struct { double value; unsigned color; } drawn[N57_SIGNALS]; /* what the numbers show; color 0: nothing yet */
 struct { lv_obj_t *value,*unit; int x; } tail[10]; unsigned tails; /* units that follow their number */
 lv_obj_t *tyre[4][2]; /* pressure or temperature, and the line below */
 struct { /* the G-force layout */
  lv_obj_t *ring,*dot,*value,*max,*wheel[4],*steer,*steer_bar,*brake,*brake_bar,*top[4];int cx,cy,r,steer_x,steer_w,brake_w;N57Glide x,y;
 } force;
 struct { lv_obj_t *bar,*mark,*text; unsigned id,target; int x,w; } flow[6]; unsigned air; /* Intake and EGR: value and target */
 lv_obj_t *puff[3]; /* what leaves the exhaust while the filter cleans itself */
 lv_obj_t *screen,*status,*values[N57_SIGNALS],*gauge[2],*chart,*detail,*fps;
 lv_meter_indicator_t *needle[2];
 unsigned gauge_id[2];int dial_min[2],dial_max[2];float dial_scale[2]; /* signal and range of each dial */
 lv_chart_series_t *series[3];
 const lv_font_t *value_fonts[N57_SIGNALS];
 lv_obj_t *bars[N57_SIGNALS]; /* level bars of the Driving presentations */
 float bar_min[N57_SIGNALS],bar_max[N57_SIGNALS];
 lv_obj_t *seg[24]; /* RPM shift lights */
 unsigned seg_count,seg_lit;
 N57Glide bar_glide[N57_SIGNALS],seg_glide;
 unsigned sport; /* round dials: the Gauges and the Sport layout */
 N57Mask cornered; /* signals at the top right */
 unsigned wings; /* the scales of the G series layout */
 lv_obj_t *dial_top[2]; int dial_at[2],dial_peak[2],dial_red[2]; unsigned dial_steps[2]; /* places on the scale, -1: none */
 N57Mark mark[2][12]; unsigned marks[2]; const lv_font_t *mark_font[2];
 N57Pair pair[6]; unsigned pairs;
 lv_obj_t *gear_label,*gear_mode,*gear_oil,*lamp,*sweep,*box,*box_value[6],*box_bar[8],*box_time[8]; int gear_y; uint32_t sweep_at; int red;
 N57Slant slant[4];unsigned slants; /* the bars of the Bars layout */
 lv_obj_t *peak[2]; /* session peaks on the round dials and in the Bars layout */
 unsigned page,detail_id;int width,height;
 unsigned long key,chart_key; /* rebuild / chart refresh only when these change */
 int needle_value[2];
 char fps_text[16];
 N57Glide needle_glide[2];
 unsigned ease; /* 1: needles and bars glide every frame; 0: they jump to each sample (slow frames) */
 const N57UserPage *user;N57UserUi widget[N57_USER_WIDGETS]; /* page of the user in front, or NULL */
 float trace[N57_SIGNALS][N57_HISTORY]; /* one value a second, for the charts of the user */
 unsigned trace_head,trace_count,trace_bank,traced;N57Mask trace_mask;uint32_t trace_stamp;
 lv_point_t pull_line[4][101]; /* the curves of the pull recorder */
} N57Ui;
int n57_ui_init(N57Ui *ui,int width,int height);
void n57_ui_update(N57Ui *ui,const N57Model *model,uint32_t now);
void n57_ui_fps(N57Ui *ui,unsigned tenths); /* measured overlay frame rate x10 */
void n57_ui_finish(N57Ui *ui);
/* Cells of the pages of the user: left, top, width and height of one, in pixels. */
void n57_ui_grid(const N57Ui *ui,int out[4]);
#endif
