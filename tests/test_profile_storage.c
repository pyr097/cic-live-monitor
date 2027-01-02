#include "n57/diag.h"
#include "profile_file.h"
#include "n57/storage.h"
#include <cicfw/app.h>
#include "fake_cfw.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void put(const char *s){FILE *f=fopen("out/host/test.profile","wb");assert(f);fputs(s,f);fclose(f);}
int main(void){
 N57Profile p;char err[96];N57Read r;double value;N57Model m,n;static N57Log log;
 unsigned char bytes[]={0x62,0x12,0x34,0x2e,0xe0};unsigned i;
 assert(n57_profile_load("profiles/n57-d73-ident.profile",&p,err,sizeof err)==0);
 assert(p.verified && !p.count && !p.dtc.size);
 put("N57PROFILE 3\nname fixture\ntarget 12\ntester f7\nverified 1\nevidence synthetic-test-only\n"
     "provenance 0000000000000000000000000000000000000000000000000000000000000000\n"
     "reference 0000000000000000000000000000000000000000\nidentity 5a8000010203\n"
     "job 0 RPM 2C101881 6C10\nvalue 0 0 2 2 0 0 0.5 0\ndtc 1802FFFF 58\n");
 assert(n57_profile_load("out/host/test.profile",&p,err,sizeof err)==0);
 assert(p.verified && p.match_size==6 && p.count==1 && p.dtc.size);
 assert(n57_profile_load("profiles/candidates/dde-kwp.profile",&p,err,sizeof err)<0);
 put("N57PROFILE 1\nname fixture\ntarget 12\ntester f4\nverified 1\nevidence synthetic-test-only\nidentity 62f150010203\nread 0 221234 621234 3 2 0 0 0.25 0\n");
 assert(n57_profile_load("out/host/test.profile",&p,err,sizeof err)==0);
 assert(p.count==1 && p.reads[0].signal==N57_RPM);
 assert(n57_decode(&p.reads[0],bytes,sizeof bytes,&value)==0 && value==3000);
 r=p.reads[0];r.offset=500;assert(n57_decode(&r,bytes,sizeof bytes,&value)<0);
 r=p.reads[0];r.is_signed=1;r.scale=1;r.signal=N57_CORR1;bytes[3]=0xff;bytes[4]=0xff;
 assert(n57_decode(&r,bytes,sizeof bytes,&value)==0 && value==-1);
 {/* Full throttle: 65535*0.001526=100.007 is 100 %; a real excess is still refused. */
  unsigned char full[8];memcpy(full,bytes,sizeof bytes<sizeof full?sizeof bytes:sizeof full);full[3]=full[4]=0xff;
  r=p.reads[0];r.is_signed=0;r.signal=N57_PEDAL;r.scale=0.001526;r.add=0;
  assert(n57_decode(&r,full,sizeof bytes,&value)==0 && value==100.0);
  r.scale=0.00156;assert(n57_decode(&r,full,sizeof bytes,&value)<0);
 }
 put("N57PROFILE 1\nname fixture\ntarget 12\ntester f4\nverified 1\n");
 assert(n57_profile_load("out/host/test.profile",&p,err,sizeof err)<0);
 put("N57PROFILE 1\nname fixture\ntarget 12\ntester f4\nverified 0\nread 0 2e1234 6e1234 3 2 0 0 1 0\n");
 assert(n57_profile_load("out/host/test.profile",&p,err,sizeof err)<0);
 put("N57PROFILE 1\nname fixture\ntarget 12\ntarget 13\ntester f4\nverified 0\n");
 assert(n57_profile_load("out/host/test.profile",&p,err,sizeof err)<0);
 strcpy(fake_folder[CFW_DATA],"out/host/data");strcpy(fake_folder[CFW_USB],"out/host/usb");
 assert(n57_settings_load(&m)<0);
 n57_init(&n,0);assert(n57_settings_load(&n)<0 && n.layout==0); /* a clean install starts on the Gauges layout */
 n57_init(&m,1);m.power=N57_POWER_HP;m.units=N57_UNITS_US;m.favorites[0]=N57_RAIL;
 assert(n57_settings_save(&m)==0);
 n57_init(&n,1);assert(n57_settings_load(&n)==0);
 assert(n.power==N57_POWER_HP && n.units==N57_UNITS_US && n.favorites[0]==N57_RAIL && n.demo==1);
 {/* The Minimal layout is gone: who had it gets the gauges. The overview keeps its number in the file. */
  static const char was[]="N57SETTINGS 5\nunits_cv 0\nfavorites 1 2 3\nlimits 0 0 0\nlayout 3\nunits 0\npopups 7\n";char text[256];long size;
  cfw_file_write(CFW_DATA,"settings.ini",was,sizeof was-1);assert(!n57_settings_load(&n) && n.layout==0);
  n.layout=N57_OVERVIEW;assert(!n57_settings_save(&n));size=cfw_file_read(CFW_DATA,"settings.ini",0,text,sizeof text-1);text[size]=0;
  assert(strstr(text,"\nlayout 4\n"));n.layout=1;assert(!n57_settings_load(&n) && n.layout==N57_OVERVIEW && n.red_style);
  /* A layout for each mode, whichever is in front; the colours of version 7 are gone. */
  n.sporty=1;n.layout=N57_OVERVIEW;n.layout_other=N57_GSERIES;n.red_style=0;assert(!n57_settings_save(&n));n57_init(&n,0);
  assert(!n57_settings_load(&n) && n.layout==N57_GSERIES && n.layout_other==N57_OVERVIEW && !n.red_style && !n.sporty);n.layout=N57_SPORT;assert(!n57_settings_save(&n));n.layout=0;assert(!n57_settings_load(&n) && n.layout==N57_SPORT);
  n.red_style=N57_RED_ON;n.layout=1;n.layout_other=2;assert(!n57_settings_save(&n));n57_init(&n,0);assert(!n57_settings_load(&n) && n57_red(&n) && n.layout==2 && n.layout_other==1);
  {static const char old[]="N57SETTINGS 7\nunits_cv 0\nfavorites 1 2 3\nlimits 0 0 0\nlayout 5\nunits 0\npopups 7\nsport 1\ncolours 2\n";
   cfw_file_write(CFW_DATA,"settings.ini",old,sizeof old-1);n57_init(&n,0);assert(!n57_settings_load(&n) && n.layout==N57_GSERIES && n.layout_other==N57_SPORT && !n57_red(&n));}}
 cfw_file_write(CFW_DATA,"settings.ini","N57SETTINGS 1\nunits_cv 1\nfavorites 1 2 3\n",41);assert(!n57_settings_load(&n) && n.power);
 cfw_file_write(CFW_DATA,"settings.ini","N57SETTINGS 1\nunits_cv 1\nfavorites 1 2 3\nx",42);assert(n57_settings_load(&n)<0);
 cfw_file_write(CFW_DATA,"session-00000001.csv","kept",4);              /* a log the index does not know */
 assert(n57_log_open(&log,512,2048)==0 && log.index==2 && cfw_file_size(CFW_DATA,"session-00000001.csv")==4);
 m.place.known=m.place.speed_known=1;m.place.lat=12.5;m.place.lon=-3.25;m.place.speed=87.5;
 for(i=0;i<20;i++){n57_demo(&m,i*1000u);assert(n57_log_write(&log,&m,i*1000u)==0);}
 {char name[32],text[600];long size; /* the position is written until it is too old */
  sprintf(name,"session-%08u.csv",log.index);size=cfw_file_read(CFW_DATA,name,0,text,sizeof text-1);text[size]=0;assert(!strstr(text,",lat,"));
  m.place.stamp=m.place.speed_stamp=19000;assert(!n57_log_write(&log,&m,20000));
  sprintf(name,"session-%08u.csv",log.index);size=cfw_file_read(CFW_DATA,name,0,text,sizeof text-1);text[size]=0;
  assert(strstr(text,"\n20000,lat,12.5000000,deg,2,1\n20000,lon,-3.2500000,deg,2,1\n20000,speed,87.5,km/h,2,1\n"));}
 assert(log.first>2 && cfw_file_size(CFW_DATA,"session-00000001.csv")<0);   /* the oldest goes first */
 assert(n57_log_error(&log,20000u,"NRC 31","2C01F30342010102")==0);
 {char name[32],text[600];const char *last="\n20000,error,NRC 31,2C01F30342010102,0,0\n";long size;unsigned k,total=0;
  sprintf(name,"session-%08u.csv",log.index);n57_log_close(&log);assert(!log.failed);
  assert(n57_log_error(&log,0,"NRC 31","22F303")<0);
  size=cfw_file_read(CFW_DATA,name,0,text,sizeof text-1);assert(size>0);text[size]=0;
  assert(!strncmp(text,"time_ms,signal,",15) && !strcmp(text+size-strlen(last),last));
  for(k=log.first;k<=log.index;k++){sprintf(name,"session-%08u.csv",k);size=cfw_file_size(CFW_DATA,name);assert(size>0 && size<=512);total+=(unsigned)size;}
  assert(total<=2048);
  assert(n57_log_export()==0 && cfw_file_size(CFW_USB,name)==size);
  k=log.index;assert(n57_log_open(&log,512,2048)==0 && log.index==k+1);
  /* An export with the log still on has the rows in memory too. */
  assert(!n57_log_error(&log,21000u,"no reply","22F303") && log.used && !n57_log_flush(&log) && !log.used && log.open && !n57_log_export());
  sprintf(name,"session-%08u.csv",log.index);size=cfw_file_read(CFW_USB,name,0,text,sizeof text-1);assert(size>0);text[size]=0;
  assert(strstr(text,"\n21000,error,no reply,22F303,0,0\n"));n57_log_close(&log);assert(n57_log_flush(&log)<0);}
 strcpy(fake_folder[CFW_USB],"out/host/missing");assert(n57_log_export()<0);
 strcpy(fake_folder[CFW_DATA],"out/host/missing");assert(n57_log_open(&log,512,2048)<0 && log.failed);
 puts("profile/storage: bounds, signed scales, read-only gate, settings, rotation, export OK");return 0;
}
