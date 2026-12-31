#ifndef N57_TYRES_H
#define N57_TYRES_H
#include "core.h"
/* The control unit of the tyre pressure monitor (RDC): which read-only request comes next and what the answer says.
 * Cars with the flat tyre monitor (RPA) have no such unit, and after four requests without an answer it is left alone. */
#define N57_TYRE_UNIT 0x20u
#define N57_TYRE_REST_MS 10000u /* between two rounds */
typedef struct { unsigned kind,at,found,silent,off; } N57TyreScan; /* all zero to begin */
/* Bytes of the next request, 0 = ask no more. */
unsigned n57_tyre_request(const N57TyreScan *s,unsigned char out[3]);
/* rc as cfw_car_query. 1 = a value for tyre *which. */
int n57_tyre_reply(N57TyreScan *s,int rc,const unsigned char *bytes,unsigned size,unsigned *which,N57Tyre *out);
#endif
