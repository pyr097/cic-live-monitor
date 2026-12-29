#ifndef N57_CHECK_H
#define N57_CHECK_H
#include "core.h"
/* The engine check at idle and the recorder of a hard acceleration. Only state and arithmetic. */
#define N57_CHECKS 12u
#define N57_CHECK_MS 20000u
#define N57_CHECK_FILE_BYTES 512u
/* Guide limits for a warm diesel at idle. Not BMW figures. */
#define N57_LIMIT_CORRECTION 1.5   /* mg per cycle, either way */
#define N57_LIMIT_PRESSURE 0.10    /* rail and boost: share away from the target */
#define N57_LIMIT_DPF 15.0         /* hPa */
#define N57_LIMIT_WARM 75.0        /* coolant, C */
enum { N57_ITEM_INJECTORS, N57_ITEM_RAIL, N57_ITEM_BOOST, N57_ITEM_DPF, N57_ITEM_COOLANT, N57_ITEMS };
enum { N57_UNKNOWN, N57_GOOD, N57_LOOK };
enum { N57_CHECK_NONE, N57_CHECK_WAIT, N57_CHECK_MEASURE };
enum { N57_WHY_DATA, N57_WHY_ENGINE, N57_WHY_COLD, N57_WHY_IDLE, N57_WHY_REGEN };
/* Values averaged over the check. */
enum { N57_AT_CORR, N57_AT_RAIL=6, N57_AT_RAIL_TARGET, N57_AT_BOOST, N57_AT_BOOST_TARGET, N57_AT_DPF, N57_AT_ASH, N57_AT };
typedef struct { uint32_t time; unsigned good, look; } N57CheckRecord; /* bit per item */
typedef struct N57Check {
 unsigned state, why, left;            /* left: seconds still to measure */
 uint32_t began, lost;
 double sum[N57_AT]; unsigned n[N57_AT]; uint32_t stamp[N57_AT];
 unsigned done;                        /* there is a result of this session */
 unsigned verdict[N57_ITEMS];
 float value[N57_AT];                  /* averages of the last check; negative count = no value */
 unsigned has;                         /* bit per averaged value */
 N57CheckRecord record[N57_CHECKS]; unsigned count; /* newest first */
 /* The coolant over the drive. */
 unsigned seen, cold, warm, dropped;
 uint32_t cold_at, warm_at, coolant_at;
 float coolant;
 unsigned serial;                      /* changes with anything on the screen */
} N57Check;

enum { N57_PULL_OFF, N57_PULL_ARMED, N57_PULL_RUNNING, N57_PULL_DONE };
enum { N57_TRACE_BOOST, N57_TRACE_BOOST_TARGET, N57_TRACE_RAIL, N57_TRACE_RAIL_TARGET, N57_TRACES };
#define N57_PULL_MS 10000u
#define N57_PULL_POINTS 101u
typedef struct { uint16_t ms; float value; } N57PullPoint;
typedef struct N57Pull {
 unsigned state, left;
 uint32_t began, released;
 N57PullPoint point[N57_TRACES][N57_PULL_POINTS];
 unsigned n[N57_TRACES]; uint32_t stamp[N57_TRACES];
 float peak[N57_TRACES], exhaust, rpm_from, rpm_to; /* negative = never seen */
 unsigned serial;
} N57Pull;

/* Whether the engine gives what each of them needs. */
int n57_has_check(const N57Model *m);
int n57_has_pull(const N57Model *m);
N57Mask n57_check_mask(void);
N57Mask n57_pull_mask(void);

void n57_check_start(N57Check *c);
void n57_check_cancel(N57Check *c);
/* speed: km/h, negative = unknown. Returns 1 when a check has just finished (save it). */
int n57_check_feed(N57Check *c, const N57Model *m, double speed, uint32_t now, uint32_t unix_time);
/* Follows the coolant whenever it is being read. */
void n57_check_coolant(N57Check *c, const N57Model *m, uint32_t now);
unsigned n57_check_coolant_verdict(const N57Check *c, uint32_t now);
int n57_check_read(N57Check *c, const char *text);
int n57_check_write(const N57Check *c, char *out, size_t cap); /* bytes, or -1 */

void n57_pull_arm(N57Pull *p);
void n57_pull_cancel(N57Pull *p);
void n57_pull_feed(N57Pull *p, const N57Model *m, uint32_t now);
#endif
