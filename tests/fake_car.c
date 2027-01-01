/* A car for the Faults tab on this computer: two units with made-up faults. Jobs run at once. */
#include <string.h>
#include <cicfw/app.h>
#include "../src/faults/transport.h"
int fake_clears;
static CfwJobFn job;static void *job_arg;
int cfw_job(CfwJobFn work,CfwJobFn done,void *arg){(void)done;job=work;job_arg=arg;return 0;} /* like CFW: not inside the caller */
void fake_run_job(void){CfwJobFn w=job;job=0;if(w)w(job_arg);}
static int t_open(void *c,int clear){(void)c;(void)clear;return 0;}
static void t_close(void *c){(void)c;}
static int cleared[256],engine_asked;
static int t_query(void *c,unsigned target,const unsigned char *req,unsigned n,
                   unsigned char *r,unsigned *rn,unsigned *nrc,unsigned ms)
{
 static const unsigned char dde[]={0x58,2,0x48,0x0a,0x20,0x48,0x0b,0xe0};
 (void)c;(void)ms;*nrc=0;
 if(target!=0x12 && target!=0x40)return 2;
 if(req[0]==0x1a && target==0x12 && !engine_asked++)return 2; /* the engine misses the first request */
 if(req[0]==0x1a){memset(r,0,14);r[0]=0x5a;r[1]=0x80;if(target==0x12){r[11]=0x10;r[12]=0x57;r[13]=0x44;}*rn=14;return 0;}
 if(req[0]==0x14){
  if(n!=3 || req[1]!=0xff || req[2]!=0xff)return 1; /* the request of BMW for KWP units */
  cleared[target]=1;fake_clears++;r[0]=0x54;*rn=1;return 0;}
 if(req[0]==0x17 && target==0x12){ /* the freeze frame of fault 480A of this DDE: 12345*8 km */
  memset(r,0x50,47);r[0]=0x57;r[1]=1;r[2]=req[1];r[3]=req[2];r[4]=0x20;r[10]=0x30;r[11]=0x39;*rn=47;return 0;
 }
 if(req[0]==0x18){
  if(target==0x12 && !cleared[target]){memcpy(r,dde,sizeof dde);*rn=sizeof dde;}
  else {r[0]=0x58;r[1]=0;*rn=2;}
  return 0;
 }
 return 1;
}
void bd_car_transport(BdTransport *t)
{
 memset(t,0,sizeof *t);t->open=t_open;t->query=t_query;t->close=t_close;
}
