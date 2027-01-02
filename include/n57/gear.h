#ifndef N57_GEAR_H
#define N57_GEAR_H
#include "core.h"
/* The control unit of the automatic gearbox: which read-only request comes next and what the answers say.
 * E series with GS19B or GS19D (six gears), and the F series with the eight gears of ZF. A car with a manual gearbox
 * has no such unit, and after four requests without an answer it is left alone. */
#define N57_GEAR_UNIT 0x18u
enum { N57_GEAR_RAWS=9 };
typedef struct {
 unsigned kind,tries,silent,off;
 unsigned raw[N57_GEAR_RAWS],refused,hurry; /* last answer of each request, 0x100 = none yet; one bit each: not known, to be asked at once */
 uint32_t at[N57_GEAR_RAWS],next;
 unsigned item,program,changed;       /* the request on its way; the program of the time before */
} N57GearScan; /* all zero to begin */
/* Bytes of the next request, 0 = nothing now. mode 1: the gear is on the screen; 2: the Gearbox page is; 3: another tab, for its colours. */
unsigned n57_gear_request(N57GearScan *s,uint32_t now,int mode,unsigned char out[3]);
/* rc as cfw_car_query. 1 = *g was brought up to date. */
int n57_gear_reply(N57GearScan *s,int rc,const unsigned char *bytes,unsigned size,uint32_t now,N57Gear *g);
/* The raw answers as text, for the log. */
void n57_gear_text(const N57GearScan *s,char *out,size_t cap);
#endif
