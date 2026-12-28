/* The Faults tab: the BMW Diagnostics logic (src/faults/) on a page of the graphic view. */
#ifndef N57_FAULTS_H
#define N57_FAULTS_H
#define FAULTS_VISIBLE 7  /* list rows on the screen */
#define FAULTS_BUTTONS 3  /* actions kept above the list */
typedef struct {
    char text[128];
    char note[128];      /* the description of a fault in a unit's list */
    int kind;            /* bd_kind */
    int cursor;          /* the highlighted one */
} FaultRow;
typedef struct {
    int page;            /* bd_page */
    FaultRow button[FAULTS_BUTTONS], row[FAULTS_VISIBLE];
    unsigned buttons, rows, top, total;
    char status[256];    /* the text above the list */
    int focus, refused;
} FaultScreen;
void faults_language(int spanish);
/* A key on the Faults tab. 0: not ours. 1: used. 2: used, and faults_run() will ask the car. */
int faults_key(unsigned key, unsigned steps);
void faults_run(void);                /* the press that faults_key held back */
int faults_busy(void);                /* a job is running */
void faults_refuse(void);             /* the CSV log is on: the car cannot be asked now */
void faults_screen(FaultScreen *out);
unsigned long faults_serial(void);    /* changes when the page has to be drawn again */
#endif
