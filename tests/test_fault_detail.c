/* The data stored with a fault: made-up replies for two faults of each engine ECU (tests/fault_details.txt), and what BMW's own
 * files make of them in the EDIABAS simulator: frequency, mileage and values. Values of several bits are only shown as they are. */
#include "../src/faults/catalog.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern char fake_folder[3][400];
static unsigned hex(const char *s,unsigned char *o){unsigned n=0,v;while(s[2*n] && sscanf(s+2*n,"%2x",&v)==1)o[n++]=(unsigned char)v;return n;}
int main(void)
{
 static char line[6000],r[4000],e[4000],want[1000],got[1200];char g[32];unsigned c,i,count=0;int hfk;unsigned long mileage;
 static unsigned char a[2000],x[2000];FILE *f=fopen("tests/fault_details.txt","r");assert(f);
 for(i=0;i<3;i++)strcpy(fake_folder[i],"out/assets");
 while(fgets(line,sizeof line,f) && sscanf(line,"%31s %x %3999s %3999s %d %lu %999s",g,&c,r,e,&hfk,&mileage,want)==7){
  BdUnits all={NULL,0};static BdDetail d;static BdDetailOut o;unsigned long km[BD_RECORDS];unsigned records=0,n=hex(r,a),m=hex(e,x),at=0;int rc=-1;char format=bd_catalog_format(g);
  if(format=='P'){if(!bd_catalog_detail(g,c,&d))rc=bd_detail_decode(a,n,&d,&o);}
  else {assert(!bd_catalog_units(g,&all));rc=format=='Q'?bd_detail_msx(a,n,&all,&d,&o):bd_detail_uds(x,m,a,n,&all,&d,&o,km,&records);}
  for(got[0]=0,i=0;rc==0 && i<o.n;i++)at+=(unsigned)sprintf(got+at,"%s%d:%s",i?"|":"",d.u[i].kind,o.text[i]);
  if(rc || (unsigned)hfk!=o.hfk || mileage!=o.km || strcmp(got[0]?got:"-",want)){fprintf(stderr,"%s %06X rc=%d %u %lu\n%s\n%s\n",g,c,rc,o.hfk,o.km,got,want);return 1;}
  if(format=='S'){assert(records==2);assert(!bd_detail_uds(x,m,a,0,&all,&d,&o,km,&records) && o.hfk && !o.has_km);assert(!bd_detail_uds(x,m,a,20,&all,&d,&o,km,&records));}
  else if(format=='Q')assert(bd_detail_msx(a,n-1,&all,&d,&o));
  else assert(bd_detail_decode(a,n-1,&d,&o));
  free(all.row);count++;
 }
 fclose(f);assert(count>80);printf("fault details: %u replies as BMW's files read them\n",count);return 0;
}
