#include "n57/core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static N57Model m;
int main(void) {
 char wire[N57_WIRE_MAX]; N57Model other; unsigned i;
 n57_init(&m,0); assert(!n57_valid(&m,N57_RPM,0));
 assert(n57_sample(&m,N57_RPM,3000,1000,N57_DIAG)==0);
 assert(n57_valid(&m,N57_RPM,6999)); assert(!n57_valid(&m,N57_RPM,7000));
 assert(n57_sample(&m,N57_RPM,-1,1001,N57_DIAG)<0);
 assert(!n57_valid(&m,N57_RPM,1001));
 assert(n57_sample(&m,N57_RPM,3000,1000,N57_DEMO)<0);
 n57_sample(&m,N57_RPM,3000,2000,N57_DIAG);
 n57_sample(&m,N57_TORQUE,500,3000,N57_DIAG);
 n57_derive(&m,3000); assert(n57_valid(&m,N57_POWER,3000));
 assert(fabs(m.sample[N57_POWER].value-157.0796327)<0.001);
 n57_sample(&m,N57_TORQUE,500,3001,N57_DIAG);
 n57_derive(&m,3001); assert(!n57_valid(&m,N57_POWER,3001));
 n57_sample(&m,N57_MAP,2400,3000,N57_DIAG);
 n57_derive(&m,3000); assert(!n57_valid(&m,N57_BOOST,3000));
 n57_sample(&m,N57_BARO,950,3000,N57_DIAG);
 n57_derive(&m,3000); assert(fabs(m.sample[N57_BOOST].value-1.45)<0.0001);
 n57_derive(&m,9000); assert(!n57_valid(&m,N57_BOOST,9000));
 n57_init(&m,0); n57_sample(&m,N57_RPM,1000,0xfffffff0u,N57_DIAG);
 assert(n57_valid(&m,N57_RPM,50));
 assert(n57_wire_is_value("N57/1 S 0 1 1 1") && n57_wire_is_value("N57/1 X 0") && n57_wire_is_value("N57/1 P 1 1 1 1"));
 assert(!n57_wire_is_value("N57/1 PAGE 0 1") && !n57_wire_is_value("N57/1 ") && !n57_wire_is_value("N57/1 T S"));
 n57_init(&other,0);
 assert(n57_wire_read(&other,"N57/1 P 3000 500 1000 1",strlen("N57/1 P 3000 500 1000 1"))==0);
 assert(other.sample[N57_RPM].stamp==1000 && other.sample[N57_TORQUE].stamp==1000);
 n57_derive(&other,1000);assert(fabs(other.sample[N57_POWER].value-157.0796327)<0.001);
 assert(n57_wire_read(&other,"N57/1 P 4000 1001 1100 1",strlen("N57/1 P 4000 1001 1100 1"))<0);
 assert(other.sample[N57_RPM].value==3000 && other.sample[N57_TORQUE].value==500);
 n57_init(&other,0);
 assert(n57_wire_sample(wire,sizeof wire,N57_RPM,&m.sample[N57_RPM])>0);
 assert(n57_wire_read(&other,wire,strlen(wire))==0);
 assert(other.sample[N57_RPM].value==1000);
 assert(n57_wire_read(&other,"N57/1 X 0",9)==0);
 assert(other.sample[N57_RPM].quality==N57_MISSING);
 assert(n57_wire_read(&other,"N57/2 S 0 1 1 1",17)<0);
 assert(n57_wire_read(&other,"N57/1 S 0 nan 1 1",18)<0);
 assert(n57_wire_read(&other,"N57/1 S 0 1000 1 1 junk",23)<0);
 assert(n57_wire_read(&other,"N57/1 S 99 1000 1 1",21)<0);
 assert(n57_wire_read(&other,"N57/1 S 0 1000 1 1\0junk",23)<0);
 n57_init(&m,1); n57_demo(&m,0); assert(n57_valid(&m,N57_RPM,0));
 assert(m.sample[N57_RPM].source==N57_DEMO);
 assert(n57_sample(&m,N57_RPM,1000,0,N57_DIAG)<0);
 assert(n57_key(&m,13,2,1)==N57_CMD_NONE && m.page==N57_DPF);
 n57_key(&m,14,1,1); assert(m.page==N57_ENGINE);
 n57_key(&m,10,2,1);n57_key(&m,8,1,1); assert(m.detail && !m.edit); /* past Edit and Tests to the first card */
 assert(n57_key(&m,2,1,1)==N57_CMD_NONE && !m.detail);
 assert(n57_key(&m,2,1,1)==N57_CMD_EXIT);
 n57_key(&m,13,1,0); assert(m.page==N57_ENGINE);
 n57_init(&m,1);
 for(i=0;i<400;i++){n57_demo(&m,i*1000u);n57_tick(&m,i*1000u);}
 assert(m.history_count==N57_HISTORY);
 assert(n57_interval(N57_RPM,N57_DRIVE)==100);
 assert(n57_interval(N57_COOLANT,N57_DRIVE)==1000);
 assert(n57_interval(N57_SOOT,N57_DPF)==5000);
 assert(n57_interval(N57_RAIL,N57_DRIVE)>n57_interval(N57_RAIL,N57_ENGINE));
 n57_init(&m,0);m.page=N57_DRIVE;
 assert(n57_needed(&m)==((1u<<N57_RPM)|(1u<<N57_TORQUE)|(1u<<N57_OIL)|(1u<<N57_COOLANT)|(1u<<N57_MAP)|(1u<<N57_BARO)|N57_BIT(N57_REGEN)|N57_BIT(N57_BATTERY)));
 m.page=N57_SETTINGS;assert(n57_needed(&m)==0);
 m.limits[1]=110;assert(n57_needed(&m)==(1u<<N57_OIL));m.limits[1]=0;
 m.page=N57_CHARTS;m.favorites[2]=N57_RAIL;assert((n57_needed(&m)&(1u<<N57_RAIL)) && !(n57_needed(&m)&(1u<<N57_SOOT)));
 m.page=N57_DPF;assert((n57_needed(&m)&(1u<<N57_SOOT)) && !(n57_needed(&m)&(1u<<N57_RPM)));
 n57_init(&m,0);n57_sample(&m,N57_COOLANT,105,0,N57_DIAG);
 assert(!n57_warnings(&m,0,0));m.limits[0]=100;assert(n57_warnings(&m,0,0)==N57_WARN_COOLANT);
 assert(!n57_warnings(&m,15000,0) && !n57_boost_high(&m,0));
 m.page=N57_SETTINGS;m.selected=4;n57_key(&m,12,1,1);assert(m.limits[0]==105);
 n57_init(&m,0);m.detail=1;m.page=N57_CHARTS;m.selected=N57_RAIL;
 n57_key(&m,12,1,1);assert(m.favorites[0]==N57_RAIL && m.favorite_slot==1);
 {/* Scales: round numbers in another unit, untouched in the own one. */
  float a=40,z=140;n57_init(&m,0);n57_scale(&m,N57_OIL,&a,&z);assert(a==40 && z==140);
  m.car_units=N57_CAR_F|N57_CAR_PSI|N57_CAR_MILES;n57_scale(&m,N57_OIL,&a,&z);assert(a==100 && z==300);
  a=0;z=3;n57_scale(&m,N57_BOOST,&a,&z);assert(a==0 && z==45);
  a=0;z=220;n57_scale(&m,N57_POWER,&a,&z);assert(z==220); /* kW unless another unit is chosen */
  m.power=N57_POWER_CV;a=0;z=220;n57_scale(&m,N57_POWER,&a,&z);assert(z>299 && z<299.2f);
  assert(!strcmp(n57_display_unit(&m,N57_REGEN_DISTANCE),"mi") && !strcmp(n57_display_unit(&m,N57_MAF),"g/s"));
  m.units=N57_UNITS_METRIC;assert(!strcmp(n57_display_unit(&m,N57_RAIL),"bar"));
  m.units=N57_UNITS_CAR;m.car_units=N57_CAR_KPA;assert(!strcmp(n57_display_unit(&m,N57_RAIL),"bar") && !strcmp(n57_display_unit(&m,N57_MAP),"kPa"));
 }
 {/* The Tests page: three cards and Back; a petrol engine without a filter and corrections has fewer. */
  unsigned v[4];N57Overview o;
  n57_init(&m,1);m.page=N57_ENGINE;m.mon_at=1;assert(n57_tests(&m,v)==3 && v[0]==N57_VIEW_TIMES);
  n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_TESTS && !n57_needed(&m));
  n57_key(&m,9,1,1);assert(m.view_button==3);n57_key(&m,8,1,1);assert(!m.view_at && m.page==N57_ENGINE);
  n57_key(&m,8,1,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_TIMES && n57_needed(&m)==N57_BIT(N57_RPM));
  n57_key(&m,10,1,1);assert(n57_key(&m,8,1,1)==N57_CMD_NONE && m.times_armed);n57_key(&m,9,1,1);assert(!m.times_armed);
  n57_key(&m,10,1,1);n57_key(&m,8,1,1);assert(n57_key(&m,8,1,1)==N57_CMD_TIMES);
  n57_key(&m,2,1,1);assert(m.view_at==N57_VIEW_TESTS && !m.view_button);
  n57_key(&m,10,2,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_PULL && n57_key(&m,8,1,1)==N57_CMD_PULL);
  n57_key(&m,2,1,1);m.gear.known=1;m.book.changes=9;n57_key(&m,10,1,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_GEARBOX && n57_needed(&m)==N57_BIT(N57_RPM));
  n57_key(&m,10,1,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_GEARBOX && !m.book.changes);n57_key(&m,9,1,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_TESTS && m.view_button==3);
  m.gear.known=0;
  /* Turning and moving sideways stay on the page; from the Monitor tab Tests is to the right of Edit. */
  m.view_button=0;n57_key(&m,13,1,1);assert(m.view_at && m.view_button==1);n57_key(&m,12,1,1);assert(m.view_button==2);n57_key(&m,14,2,1);assert(!m.view_button);
  n57_key(&m,11,1,1);assert(m.view_button==3);n57_key(&m,8,1,1);assert(!m.view_at && m.page==N57_ENGINE && m.mon_at==1);
  n57_key(&m,11,1,1);assert(m.page==N57_ENGINE && !m.mon_at);n57_key(&m,12,1,1);n57_key(&m,8,1,1);n57_key(&m,8,1,1);assert(m.view_at==N57_VIEW_TIMES);
  n57_key(&m,13,1,1);assert(m.view_button==1);n57_key(&m,11,1,1);n57_key(&m,8,1,1);n57_key(&m,2,1,1);assert(!m.view_at && m.mon_at==1);
  n57_key(&m,12,1,1);assert(m.page==N57_DPF);n57_key(&m,11,1,1);assert(m.page==N57_ENGINE);n57_key(&m,11,1,1);assert(m.page==N57_DRIVE);n57_key(&m,13,1,1);n57_key(&m,13,1,1);assert(m.page==N57_DPF);
  m.page=N57_DRIVE;m.layout=N57_GSERIES;m.available|=N57_BIT(N57_OIL_BAR);assert(n57_needed(&m)&N57_BIT(N57_OIL_BAR));m.layout=0;assert(!(n57_needed(&m)&N57_BIT(N57_OIL_BAR)));
  /* The Overview: tyres, and what stands in for a missing value. */
  n57_init(&m,1);m.layout=N57_OVERVIEW;n57_overview(&m,&o);
  assert(o.box[0]==N57_OIL && o.box[2]==N57_RAIL && o.box[5]==N57_BATTERY && o.corner[2]==N57_REGEN_DISTANCE && (n57_needed(&m)&N57_BIT(N57_SOOT)));
  m.available&=~(N57_BIT(N57_RAIL)|N57_BIT(N57_SOOT)|N57_BIT(N57_DPF_DIFF));n57_overview(&m,&o);assert(o.box[2]==N57_EGT_DPF);
  m.available|=N57_BIT(N57_RAIL)|N57_BIT(N57_FUEL_LOW);n57_overview(&m,&o);assert(o.box[2]==N57_FUEL_LOW);
  /* The oil pressure takes the box once there is some: a car without the sensor answers with 0. */
  m.available|=N57_BIT(N57_OIL_BAR);m.peak_valid[N57_OIL_BAR]=0;n57_overview(&m,&o);assert(o.box[2]==N57_FUEL_LOW && (n57_needed(&m)&N57_BIT(N57_OIL_BAR)));
  n57_sample(&m,N57_OIL_BAR,0,1000,N57_DEMO);n57_overview(&m,&o);assert(o.box[2]==N57_FUEL_LOW);
  n57_sample(&m,N57_OIL_BAR,2.2,1000,N57_DEMO);n57_overview(&m,&o);assert(o.box[2]==N57_OIL_BAR && n57_decimals(&m,N57_OIL_BAR)==1);
  /* Units and scales that depend on the ECU. */
  assert(!strcmp(n57_display_unit(&m,N57_THROTTLE),"%") && n57_top_rpm(&m,1)==6000 && n57_top(&m,N57_TORQUE)==600 && n57_top(&m,N57_POWER)==240);
  strcpy(m.identity,"DME / MSD80 N53/N54");assert(!strcmp(n57_display_unit(&m,N57_THROTTLE),"%") && n57_top_rpm(&m,0)==7500);
  strcpy(m.identity,"DME / MSS60 S65");assert(!strcmp(n57_display_unit(&m,N57_THROTTLE),"%") && n57_top_rpm(&m,0)==9000 && n57_top_rpm(&m,1)==10000);
  {/* The scales grow with the engine, after a few samples in a row, and are kept for each ECU. */
   static N57Model t,back;char text[N57_ENGINE_BYTES];unsigned k;uint32_t at=1000;N57Mask all=~(N57Mask)0;
#define GIVE(rpm,nm) do{at+=100;n57_sample(&t,N57_RPM,rpm,at,N57_DIAG);n57_sample(&t,N57_TORQUE,nm,at,N57_DIAG);n57_derive(&t,at);}while(0)
   n57_init(&t,0);strcpy(t.identity,"DDE / D73N57B0 N57");t.available=(1u<<N57_RPM)|(1u<<N57_TORQUE);t.power=N57_POWER_HP;
   assert(n57_top(&t,N57_POWER)==300 && n57_top(&t,N57_TORQUE)==600);
   for(k=0;k<9;k++){GIVE(4000,500);assert(!n57_learn(&t,at));}            /* 281 hp */
   GIVE(4000,990);assert(!n57_learn(&t,at));assert(!n57_learn(&t,at));GIVE(4000,500);assert(!n57_learn(&t,at)); /* one wrong value */
   GIVE(3000,650);n57_learn(&t,at);GIVE(3000,640);n57_learn(&t,at);assert(n57_top(&t,N57_TORQUE)==600);
   GIVE(3000,655);assert(n57_learn(&t,at) && n57_top(&t,N57_TORQUE)==800 && n57_top(&t,N57_POWER)==300); /* 270 hp */
   for(k=0;k<3;k++){GIVE(4000,570);assert(n57_learn(&t,at)==(k==2));}
   assert(n57_top(&t,N57_POWER)==400);t.power=N57_POWER_CV;assert(n57_top(&t,N57_POWER)==400);t.power=N57_POWER_KW;assert(n57_top(&t,N57_POWER)==240);
   for(k=0;k<4;k++){GIVE(4000,570);assert(!n57_learn(&t,at));}            /* nothing new: not saved again */
   strcpy(t.identity,"DME / S63TU_R0 S63");assert(n57_top(&t,N57_POWER)==240 && n57_top(&t,N57_TORQUE)==600);
   for(k=0;k<4;k++){GIVE(6000,700);n57_learn(&t,at);}assert(n57_top(&t,N57_POWER)==480 && n57_top(&t,N57_TORQUE)==800); /* 440 kW */
   assert(n57_engines_write(&t,text,sizeof text)>0);n57_init(&back,0);assert(!n57_engines_read(&back,text) && back.engines==2);
   strcpy(back.identity,"DDE / D73N57B0 N57");back.power=N57_POWER_HP;assert(n57_top(&back,N57_POWER)==400 && n57_top(&back,N57_TORQUE)==800);
   back.car_units=N57_CAR_MILES;assert(n57_top(&back,N57_TORQUE)==600);
   n57_engines_read(&back,"N57ENGINES 1\nX 9999 1 0 0\n");assert(!back.engines);assert(n57_engines_read(&back,"else")<0);
   for(k=0;k<9;k++){sprintf(t.identity,"DME / E%u x",k);n57_learn(&t,at);}assert(t.engines==N57_ENGINES && !strcmp(t.engine[0].ecu,"E8") && !strcmp(t.engine[5].ecu,"E3"));
   /* The N53 and the N54 have the same name: target boost and wastegate come with the first boost. */
   n57_init(&t,0);strcpy(t.identity,"DME / MSD80 N53/N54");t.available=(1u<<N57_MAP)|(1u<<N57_BARO)|(1u<<N57_RPM)|N57_BIT(N57_OIL_BAR);
   assert(!(n57_known(&t,all)&N57_BIT(N57_BOOST_TARGET)) && !(n57_known(&t,all)&N57_BIT(N57_WASTEGATE)));
#define AIR(hpa) do{at+=100;n57_sample(&t,N57_BARO,1000,at,N57_DIAG);n57_sample(&t,N57_MAP,hpa,at,N57_DIAG);n57_derive(&t,at);}while(0)
   for(k=0;k<9;k++){AIR(1010);assert(!n57_learn(&t,at));}
   for(k=0;k<3;k++){AIR(1400);assert(n57_learn(&t,at)==(k==2));}assert(n57_known(&t,all)==all);
   strcpy(t.identity,"DME / MSD80N43 N43");assert(n57_known(&t,all)==all); /* its profile has neither */
   /* No oil pressure 8 s after the engine started: there is no sensor. With the engine off nothing is decided. */
#define OIL(rpm,bar) do{at+=500;n57_sample(&t,N57_RPM,rpm,at,N57_DIAG);n57_sample(&t,N57_OIL_BAR,bar,at,N57_DIAG);n57_learn(&t,at);}while(0)
   for(k=0;k<60;k++)OIL(0,0);
   assert(n57_known(&t,all)==all);
   for(k=0;k<16;k++)OIL(700,0);
   assert(n57_known(&t,all)==all);OIL(700,0);assert(!(n57_known(&t,all)&N57_BIT(N57_OIL_BAR)));
   OIL(700,2);assert(n57_known(&t,all)==all);for(k=0;k<60;k++)OIL(700,0);
   assert(n57_known(&t,all)==all); /* it had pressure once: a real zero is shown */
#undef GIVE
#undef AIR
#undef OIL
  }
  for(i=0;i<4;i++){m.tyre[i].bar=2.3f;m.tyre[i].has=N57_TYRE_BAR;m.tyre[i].stamp=1000;}
  assert(n57_tyres(&m,1000) && !n57_tyre_low(&m,0,1000) && !n57_tyres(&m,1000+N57_TYRE_MS));
  m.tyre[1].bar=2.0f;assert(n57_tyre_low(&m,1,1000) && !n57_tyre_low(&m,0,1000));m.tyre[1].bar=1.7f;m.tyre[0].bar=1.7f;assert(n57_tyre_low(&m,0,1000));
  assert(n57_warnings(&m,1000,0)==(N57_WARN_TYRE|N57_WARN_TYRE<<1));
  /* With the pressure the car was set to, that one counts. */
  m.tyre[2].target=2.5f;assert(!n57_tyre_low(&m,2,1000));m.tyre[2].bar=2.2f;assert(n57_tyre_low(&m,2,1000));m.tyre[3].target=1.9f;m.tyre[3].bar=1.75f;assert(!n57_tyre_low(&m,3,1000));
  m.tyre[2].bar=m.tyre[3].bar=2.3f;m.tyre[2].target=m.tyre[3].target=0;
#define PUT(id,v) n57_sample(&m,id,v,1000,N57_DEMO)
  /* A diesel, or an engine not known yet: red from 110 and 125. Petrol: from 117 and 148. Limits of one's own count for both. */
  strcpy(m.identity,"DDE / D73N57B0 N57");PUT(N57_COOLANT,109.4);PUT(N57_OIL,124.4);assert(!(n57_warnings(&m,1000,0)&3u));
  PUT(N57_COOLANT,109.6);PUT(N57_OIL,124.6);assert((n57_warnings(&m,1000,0)&3u)==(N57_WARN_COOLANT|N57_WARN_OIL));
  strcpy(m.identity,"ECU");assert(n57_hottest(&m,N57_COOLANT)==109 && n57_hottest(&m,N57_OIL)==124);
  m.limits[0]=120;m.limits[1]=130;assert(!(n57_warnings(&m,1000,0)&3u));m.limits[0]=m.limits[1]=0;
  strcpy(m.identity,"DME / MSD80 N53/N54");assert(!(n57_warnings(&m,1000,0)&3u) && n57_hottest(&m,N57_COOLANT)==116 && n57_hottest(&m,N57_OIL)==147);
  PUT(N57_COOLANT,116.4);PUT(N57_OIL,147.4);PUT(N57_BATTERY,11.5);assert(n57_warnings(&m,1000,0)==(N57_WARN_TYRE|N57_WARN_TYRE<<1)); /* engine off */
  PUT(N57_RPM,800);PUT(N57_COOLANT,116.6);PUT(N57_REGEN,1);assert(n57_warnings(&m,1000,0)==(N57_WARN_COOLANT|N57_WARN_TYRE|N57_WARN_TYRE<<1|N57_WARN_BATTERY|N57_WARN_FILTER));
  /* At its limit a value does not blink: the warning ends two degrees lower. */
  PUT(N57_COOLANT,115);assert(!(n57_warnings(&m,1000,0)&N57_WARN_COOLANT) && (n57_warnings(&m,1000,N57_WARN_COOLANT)&N57_WARN_COOLANT));
  PUT(N57_COOLANT,114);assert(!(n57_warnings(&m,1000,N57_WARN_COOLANT)&N57_WARN_COOLANT));
  PUT(N57_OIL,147.6);assert(n57_warnings(&m,1000,0)&N57_WARN_OIL);PUT(N57_OIL,140);PUT(N57_COOLANT,116);
  m.limits[0]=120;m.limits[1]=130;assert((n57_warnings(&m,1000,0)&3u)==N57_WARN_OIL);
  /* Blue until the number on the screen says 80 (coolant) and 75 (oil). */
  PUT(N57_COOLANT,79.4);PUT(N57_OIL,74.4);assert(n57_cold(&m,N57_COOLANT,1000) && n57_cold(&m,N57_OIL,1000));
  PUT(N57_COOLANT,79.5);PUT(N57_OIL,74.5);assert(!n57_cold(&m,N57_COOLANT,1000) && !n57_cold(&m,N57_OIL,1000) && !n57_cold(&m,N57_RPM,1000));
#undef PUT
  /* The speed: a car that stands need not be told so again, one that moves must. */
  assert(n57_speed(&m,0)<0);m.place.speed_known=1;m.place.speed=0;m.place.speed_stamp=1000;assert(n57_speed(&m,900000)==0);
  m.place.speed=50;assert(n57_speed(&m,2000)==50 && n57_speed(&m,1000+N57_PLACE_MS)<0);
 }
 puts("core: validity, wrap, derived values, IPC, demo, navigation, history, scheduler OK");
 return 0;
}
