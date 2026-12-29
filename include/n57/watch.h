#ifndef N57_WATCH_H
#define N57_WATCH_H
#include "core.h"
/* What the app looks for while its screen is closed: pop-ups and the history of the particulate
 * filter. Only state and arithmetic: no BMW calls, files or threads. */
#define N57_REGENS 12u
#define N57_SOOTS  12u
#define N57_DPF_FILE_BYTES 1024u
enum { N57_POP_DPF=1, N57_POP_WARN=2, N57_POP_WARM=4, N57_POP_ALL=7 };
enum { N57_SAY_REGEN, N57_SAY_REGEN_DONE, N57_SAY_REGEN_STOPPED, N57_SAY_COOLANT, N57_SAY_OIL, N57_SAY_WARM, N57_SAYS };
enum { N57_REGEN_DONE, N57_REGEN_STOPPED, N57_REGEN_UNSEEN };
#define N57_OIL_WARM 74.0

typedef struct {
 uint32_t time;                      /* clock of the CIC, seconds; 0 = unknown */
 float km,minutes,soot_from,soot_to; /* km since the one before; negative = unknown */
 unsigned kind;
} N57Regen;
typedef struct N57Dpf {
 N57Regen regen[N57_REGENS];unsigned count; /* newest first */
 float soot[N57_SOOTS];unsigned soots;      /* at the start of each drive, newest first */
 float km;                                  /* since the last regeneration, as last seen; negative = never */
 unsigned open;N57Regen current;            /* a regeneration that had not ended */
 unsigned serial;                           /* changes with the contents */
} N57Dpf;
typedef struct {
 unsigned on,ending,pending,hot,cold,warm_said,soot_taken;
 uint32_t began,ended;
} N57Watch;

void n57_dpf_clear(N57Dpf *d);
int n57_dpf_read(N57Dpf *d,const char *text);                 /* 0 = read */
int n57_dpf_write(const N57Dpf *d,char *out,size_t cap);      /* bytes, or -1 */
/* The signals to read while no screen shows them. */
N57Mask n57_watch_mask(const N57Model *m);
/* Looks at the last values. Returns 1 when the history has to be saved. */
int n57_watch(N57Watch *w,N57Dpf *d,const N57Model *m,uint32_t now,uint32_t unix_time);
/* The next pop-up to show, or -1. */
int n57_watch_take(N57Watch *w);
/* Text of a pop-up; lang: N57_LANG_*. UTF-8, for the BMW fonts: use
 * n57_language_bmw(). Polish without its own letters, which that font may not have on every CIC. */
const char *n57_watch_text(int what,unsigned lang);
#endif
