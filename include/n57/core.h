#ifndef N57_CORE_H
#define N57_CORE_H
#include <stddef.h>
#include <stdint.h>
#define N57_VERSION "0.9.7.4"
#define N57_HISTORY 301
#define N57_PAGES 6
#define N57_LAYOUTS 6 /* Driving page: gauges, digital, bars, overview, G series, Sport */
#define N57_OVERVIEW 3
#define N57_GSERIES 4
#define N57_SPORT 5
#define N57_SETTINGS_ITEMS 17 /* 12, 13, 14: the pop-ups; 15: units; 16: the Sport layout by the lever */
/* The order on the screen: five sections. */
#define N57_SETTINGS_SECTIONS 5
extern const unsigned char n57_settings_order[N57_SETTINGS_ITEMS];
extern const unsigned char n57_settings_group[N57_SETTINGS_SECTIONS]; /* rows of each section */
#define N57_SETTINGS_ROWS 12  /* on the screen at once */
#define N57_WIRE_MAX 192
#define N57_KM_PER_MILE 1.609344
enum N57Signal {
 N57_RPM, N57_COOLANT, N57_OIL, N57_MAP, N57_BARO, N57_TORQUE,
 N57_BOOST_TARGET, N57_RAIL, N57_RAIL_TARGET, N57_IAT, N57_MAF,
 N57_INJECTION, N57_EGT, N57_EGT_DPF, N57_DPF_DIFF, N57_SOOT,
 N57_ASH, N57_REGEN, N57_REGEN_DISTANCE, N57_PEDAL,
 N57_CORR1, N57_CORR2, N57_CORR3, N57_CORR4, N57_CORR5, N57_CORR6,
 N57_IGNITION, N57_LAMBDA1, N57_LAMBDA2, N57_THROTTLE, N57_WASTEGATE, N57_FUEL_LOW,
 N57_BOOST, N57_POWER,
 /* CSV export only: never on screen, read only while logging. */
 N57_DPF_DIFF_FLT, N57_DPF_DIFF_RAW,
 /* Battery and charging. After the export channels: the numbers in logs, settings and profiles stay.
  * N57_BATTERY is the voltage the engine ECU measures; the other three only some ECUs give. */
 N57_BATTERY, N57_BATT_A, N57_BATT_T, N57_CHARGE,
 N57_OIL_BAR, /* 0 in a car whose engine has no sensor for it */
 /* Never on screen: the reader uses them to put the others right. The friction of the engine, taken off the torque of the
  * petrol ECUs that give it without; and the number of cylinders. */
 N57_TORQUE_LOSS, N57_CYLINDERS,
 N57_SIGNALS
};
#define N57_CARDS N57_TORQUE_LOSS /* the signals before this one can be on screen */
typedef unsigned long long N57Mask; /* one bit per signal: more than 32 signals */
#define N57_BIT(id) ((N57Mask)1<<(id))
#define N57_RANGE(first,end) (N57_BIT(end)-N57_BIT(first))
#define N57_FILTER_MASK N57_RANGE(N57_EGT_DPF,N57_PEDAL)
#define N57_DRIVE_MASK (N57_RANGE(N57_RPM,N57_MAP)|N57_BIT(N57_TORQUE)|N57_BIT(N57_POWER)|N57_BIT(N57_BOOST))
#define N57_DRIVE_SLOTS 6
#define N57_PAGE_SLOTS 20 /* most values on one page */
#define N57_TABS 10       /* most pages of the graphic view: 8 of the user and Settings */
#define N57_BATT_MASK N57_RANGE(N57_BATTERY,N57_CARDS)
#define N57_HELP_MASK N57_RANGE(N57_CARDS,N57_SIGNALS)
#define N57_ENGINE_MASK (N57_BATT_MASK|N57_BIT(N57_MAP)|N57_RANGE(N57_BOOST_TARGET,N57_EGT)|N57_RANGE(N57_PEDAL,N57_IGNITION))
#define N57_EXPORT_MASK N57_RANGE(N57_DPF_DIFF_FLT,N57_BATTERY)
/* Signals a profile may read: measured values and export-only channels, not derived ones. */
#define N57_READABLE(id) ((id)<N57_BOOST || ((id)>=N57_DPF_DIFF_FLT && (id)<N57_SIGNALS))
#define N57_PETROL_MASK N57_RANGE(N57_IGNITION,N57_BOOST) /* shown on the DPF page slot */
#define N57_LIVE(id) ((id)<N57_BOOST || ((id)>=N57_BATTERY && (id)<N57_CARDS)) /* read from the ECU for the screen */
#define N57_CARD(id) ((id)<N57_DPF_DIFF_FLT || ((id)>=N57_BATTERY && (id)<N57_CARDS)) /* can be shown */
#define N57_READ_MASK ((N57_BIT(N57_BOOST)-1u)|N57_BATT_MASK) /* derived signals are never read */
/* Units on screen. Samples, limits, the CSV log and the screens file are always in those of n57_definition. */
enum N57Units { N57_UNITS_CAR, N57_UNITS_METRIC, N57_UNITS_US, N57_UNITS_MODES };
enum N57PowerUnit { N57_POWER_KW, N57_POWER_CV, N57_POWER_HP, N57_POWER_UNITS };
#define N57_CAR_F 1u     /* what the settings of the car ask for; none of them = C, bar, km */
#define N57_CAR_KPA 2u
#define N57_CAR_PSI 4u
#define N57_CAR_MILES 8u
enum N57Quality { N57_MISSING, N57_VALID, N57_REJECTED };
enum N57Source { N57_DIAG=1, N57_CIC=2, N57_DEMO=3 };
enum N57Page { N57_DRIVE, N57_ENGINE, N57_DPF, N57_CHARTS, N57_SETTINGS, N57_FAULTS };
enum N57Command { N57_CMD_NONE, N57_CMD_EXIT, N57_CMD_LOG, N57_CMD_EXPORT,
                  N57_CMD_IMPORT, N57_CMD_STOCK,
                  N57_CMD_MONITOR,
                  N57_CMD_LANGUAGE,
                  N57_CMD_TIMES,
                  N57_CMD_CHECK,N57_CMD_PULL }; /* the Monitor tab was rearranged: save it */ /* screens file: take the one on the USB drive, back to the usual pages */
struct N57Screens;
struct N57Dpf;
struct N57Timer;
struct N57Check;
struct N57Pull;
typedef struct { const char *name, *unit; double min, max; uint32_t ttl; } N57Definition;
typedef struct { double value; uint32_t stamp; unsigned source, quality; } N57Sample;
/* Where the car is and how fast it goes, as the CIC says. Only for the CSV log. */
typedef struct { double lat, lon, speed; uint32_t stamp, speed_stamp; unsigned known, speed_known; } N57Place;
#define N57_PLACE_MS 5000u /* older ones are not written */
typedef struct { double value[3]; unsigned valid; uint32_t stamp; } N57Point;
/* Front left, front right, rear left, rear right. */
#define N57_TYRES 4u
#define N57_TYRE_BAR 1u
#define N57_TYRE_TEMP 2u
#define N57_TYRE_MS 60000u /* older ones are not shown */
typedef struct { float bar,temp; unsigned has; uint32_t stamp; float target; /* bar, what the car was set to; 0 = not known */ } N57Tyre;
/* The automatic gearbox. Its unit is only asked while the Live tab is in front. */
enum { N57_GEAR_NONE, N57_GEAR_D, N57_GEAR_S, N57_GEAR_M };
typedef struct {
 unsigned known,place;   /* place: 'P', 'R', 'N', 'D' or 0 */
 unsigned gear,mode;     /* 1 to 8 in D, or 0; N57_GEAR_* */
 unsigned sport;         /* the lever is at D/S or M, or the Sport button is on */
 unsigned converter;     /* 0 open, 1 regulating, 2 locked, 3 not known */
 unsigned has_oil;float oil;uint32_t stamp; /* C */
 unsigned turbine,engine; /* rpm, each side of the converter; 0 not known. Steps of 32 on the E series */
} N57Gear;
/* What the gearbox did since the monitor was opened, for the Gearbox page. */
typedef struct { uint32_t ms[9],stamp; unsigned last,changes,has_oil; float oil; } N57GearBook;
/* The highest values from D/S until the lever went back; then shown for a moment. */
typedef struct { unsigned on,show; uint32_t since,ended; float power,torque,boost,oil; /* kW, Nm, bar, C; 0 none */ } N57SportRun;
#define N57_RUN_LEAST_MS 20000u /* shorter ones are not worth it */
#define N57_RUN_SHOW_MS 6000u
/* BMW: 74 to 90 C is usual for the oil of a warm gearbox, and a fault is stored at 145. Hot is a guide value of this app. */
#define N57_HOT_GEARBOX 125.0f
#define N57_WARM_GEARBOX 60.0f
#define N57_GEAR_MS 4000u /* older ones are not shown */
/* What was learned about an engine while it ran, kept for each engine ECU: the tops of the power and torque scales follow
 * the highest values, and some values are only there in a part of the engines with the same ECU. */
#define N57_ENGINES 6u
#define N57_ENGINE_BYTES 512u
#define N57_OIL_WAIT_MS 8000u /* running this long without oil pressure: there is no sensor */
enum { N57_OIL_ASK, N57_OIL_SEEN, N57_OIL_NONE };
typedef struct {
 char ecu[24];float power,torque; /* kW, Nm */
 unsigned boost,oil;              /* boost was seen; N57_OIL_* (NONE is not kept in the file) */
} N57Engine;
/* The Overview layout: three boxes on either side of the car and a value at each wheel. N57_SIGNALS = empty. */
typedef struct { unsigned box[6],corner[4]; } N57Overview;
/* What the Live tab warns of, the most important first: one bit each. */
enum { N57_WARN_COOLANT=1u, N57_WARN_OIL=2u, N57_WARN_TYRE=4u /* and the next three bits */, N57_WARN_BATTERY=64u,
       N57_WARN_FILTER=128u /* cleaning itself */, N57_WARN_GEARBOX=256u /* oil */ };
/* The last good temperatures, C, for whoever has set no limits of his own. BMW's training manuals start to protect the
 * petrol engines at 117 (coolant) and 148 to 150 (oil); no figure for the diesels was found. Below the others the engine
 * is still cold. */
#define N57_MAX_COOLANT 116.0
#define N57_MAX_OIL 147.0
#define N57_WARM_COOLANT 80.0
#define N57_WARM_OIL 75.0
/* In front of the Monitor tab. The first three are the cards of the last one. */
enum { N57_VIEW_NONE, N57_VIEW_CHECK, N57_VIEW_PULL, N57_VIEW_TIMES, N57_VIEW_TESTS, N57_VIEW_GEARBOX };
typedef struct {
 N57Sample sample[N57_SIGNALS];
 N57Point history[N57_HISTORY];
 N57Mask available;
 unsigned secondary;
 unsigned moved; /* Settings is in front only because the ECU was lost: back to the values when it answers */
 /* The Monitor tab: the user's choice (mon_count 0 = the usual one), the highlighted card
  * (0 = the Edit button) and, while editing, every value with the shown ones first. */
 unsigned lang_choice; /* N57_LANG_*: AUTO follows the CIC */
 unsigned mon_count,mon_at,edit,edit_at,edit_held,edit_serial,arr_n,arr_shown;
 unsigned char mon[N57_PAGE_SLOTS],arr[N57_SIGNALS];
 unsigned history_head, history_count, page, selected, detail, demo;
 unsigned units, car_units; /* enum N57Units, N57_CAR_* */
 unsigned favorites[3], favorite_slot, power, logging, log_error, layout;
 double limits[3]; /* Personal upper limits: coolant C, oil C, relative boost bar. 0=off. */
 uint32_t history_stamp;
 double peaks[N57_SIGNALS];
 unsigned peak_valid[N57_SIGNALS];
 char identity[96], status[96];
 N57Place place;
 const struct N57Screens *screens;unsigned screens_serial; /* pages of the user (screens.h) or NULL; serial changes with them */
 char screens_note[64];                                   /* what came of the last import */
 unsigned spanish;
 unsigned popups;                    /* N57_POP_* */
 unsigned dpf_at,dpf_history,times_armed; /* DPF page: 0 = History button; times_armed: clearing asked once */
 const struct N57Dpf *dpf;const struct N57Timer *timer; /* or NULL */
 unsigned view_at,view_button; /* N57_VIEW_*; the highlighted button or card */
 N57Tyre tyre[N57_TYRES];
 N57Gear gear;N57GearBook book;N57SportRun run;
 unsigned by_lever;              /* the lever brings the Sport layout */
 unsigned layout_back,sport_was; /* the layout to return to, plus 1; what the lever said the last time */
 const struct N57Check *check;const struct N57Pull *pull; /* or NULL */
 N57Engine engine[N57_ENGINES];unsigned engines; /* the latest one first */
 struct {double value[3];uint32_t stamp;unsigned count;} above[3]; /* power, torque, boost: samples in a row */
 uint32_t oil_since;unsigned oil_waits;
} N57Model;
extern const N57Definition n57_definition[N57_SIGNALS];
void n57_init(N57Model *m, int demo);
int n57_sample(N57Model *m, unsigned id, double value, uint32_t stamp, unsigned source);
int n57_valid(const N57Model *m, unsigned id, uint32_t now);
void n57_derive(N57Model *m, uint32_t now);
void n57_tick(N57Model *m, uint32_t now);
void n57_demo(N57Model *m, uint32_t now);
int n57_key(N57Model *m, unsigned key, unsigned steps, unsigned pressed);
void n57_available(N57Model *m,N57Mask mask);
unsigned n57_setting_visible(const N57Model *m,unsigned index);
unsigned n57_first_setting(const N57Model *m);
unsigned n57_visible(const N57Model *m,unsigned page);
/* Pages of the graphic view from left to right, visible or not. Returns how many. */
unsigned n57_page_order(const N57Model *m,unsigned out[N57_TABS]);
/* The page the graphic view opens with. */
unsigned n57_first_page(const N57Model *m);
unsigned n57_interval(unsigned id, unsigned page);
/* The cards of the Tests page this engine can do. Returns how many. */
unsigned n57_tests(const N57Model *m,unsigned views[4]);
void n57_overview(const N57Model *m,N57Overview *o);
/* Follows the values; 1 = something new was learned, to be saved. */
int n57_learn(N57Model *m,uint32_t now);
int n57_engines_write(const N57Model *m,char *out,size_t cap);
int n57_engines_read(N57Model *m,const char *text);
/* Without the values that this engine does not have, as far as it is known. */
N57Mask n57_known(const N57Model *m,N57Mask mask);
int n57_top_rpm(const N57Model *m,int dial);
/* Top of the scale of power or torque, in the unit on screen: 300 hp and 600 Nm, more once the engine gave more. */
int n57_top(const N57Model *m,unsigned id);
/* The gearbox has answered lately. */
int n57_geared(const N57Model *m,uint32_t now);
/* Sport layout when the lever goes to D/S, and back. Only on the Live tab; a layout chosen by hand stays until the lever
 * moves again. */
void n57_follow_gear(N57Model *m,uint32_t now);
/* Keeps the times in each gear and the highest values of a drive in D/S. Called all the time. */
void n57_gear_keep(N57Model *m,uint32_t now);
/* Engine speed minus turbine speed in rpm. 0 = not known. */
int n57_slip(const N57Model *m,uint32_t now,double *slip);
/* The warning to show first. */
unsigned n57_first_warning(unsigned warnings);
/* The layout that was chosen, without the one the lever brought. */
unsigned n57_chosen_layout(const N57Model *m);
/* Whether any tyre has a value, and whether one has too little pressure. */
int n57_tyres(const N57Model *m,uint32_t now);
int n57_tyre_low(const N57Model *m,unsigned which,uint32_t now);
/* N57_WARN_*. before: the result of the last time, so that a value that trembles at its limit does not blink. */
unsigned n57_warnings(const N57Model *m,uint32_t now,unsigned before);
/* The highest good temperature of the coolant or the oil: the user's or the usual one. */
double n57_hottest(const N57Model *m,unsigned id);
/* Coolant or oil that has not reached its temperature, as the rounded number on the screen says. */
int n57_cold(const N57Model *m,unsigned id,uint32_t now);
/* Speed of the car in km/h, or -1. The CIC need not repeat a value that does not change, so a car that stood still still does. */
double n57_speed(const N57Model *m,uint32_t now);
/* Signals of the Driving page, most important first. An engine without some of the usual six
 * gets others it does have in their place. Returns how many, up to N57_DRIVE_SLOTS. */
unsigned n57_drive_signals(const N57Model *m,unsigned ids[N57_DRIVE_SLOTS]);
/* Signals of a page in reading order, also those the engine does not have. Returns how many. */
unsigned n57_page_signals(const N57Model *m,unsigned page,unsigned ids[N57_PAGE_SLOTS]);
/* Bit mask of the signals the current screen needs (page cards, chart favorites, personal
 * alert limits, plus the inputs of derived values). The collector reads nothing else. */
N57Mask n57_needed(const N57Model *m);
int n57_wire_sample(char *out, size_t cap, unsigned id, const N57Sample *s);
/* Packets that carry values: S one, P RPM and torque of the same reply, X value lost. */
int n57_wire_is_value(const char *wire);
int n57_wire_read(N57Model *m, const char *wire, size_t bytes);
/* A value in the units on screen, and back. */
double n57_convert(const N57Model *m, unsigned id, double value);
int n57_decimals(const N57Model *m, unsigned id);
/* Ends of a scale, given in the units of the definition: to those on screen, round when they are other ones. */
void n57_scale(const N57Model *m, unsigned id, float *min, float *max);
double n57_display_value(const N57Model *m, unsigned id);
const char *n57_display_unit(const N57Model *m, unsigned id);
/* Above the user's own limit for the boost. */
int n57_boost_high(const N57Model *m,uint32_t now);
#endif
