#ifndef N57_DYN_H
#define N57_DYN_H
#include "core.h"
/* How the car moves: accelerations, steering, brake pressure and wheel speeds. Which read-only request comes next and what
 * the answers say. E series: the stability control (DSC) gives all of it. F series: the accelerations and the steering
 * come from the chassis management (ICM), the rest from the DSC. A car that does not answer is asked again and again, each
 * time a little later: a lost answer must not end it. */
#define N57_DSC_UNIT 0x29u
#define N57_ICM_UNIT 0x1cu
enum { N57_DYN_ITEMS=5 };
typedef struct {
 unsigned kind,tries,silent,off,flags,item,refused; /* flags: what differs between the units of the E series */
 unsigned index,other,heard; /* of the unit; the other way of asking was tried; there have been values */
 uint32_t at[N57_DYN_ITEMS],next,speed_at;float speed; /* of the car, for units without a sensor along it */
} N57DynScan; /* all zero to begin */
/* Bytes of the next request and the unit it is for, 0 = nothing now. */
unsigned n57_dyn_request(N57DynScan *s,uint32_t now,unsigned *unit,unsigned char out[3]);
/* rc as cfw_car_query. 1 = *d has new accelerations; the other values are kept in it until then. */
int n57_dyn_reply(N57DynScan *s,int rc,const unsigned char *bytes,unsigned size,uint32_t now,N57Dyn *d);
#endif
