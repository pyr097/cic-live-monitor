/* Cursor and scrolling over the rows of the diagnosis core. */
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "transport.h"
#include "n57/faults.h"

static BdApp *app;
static char rows[BD_ROWS_MAX][BD_ROW_MAX];
static int count, cursor, top, focus, spanish, refused, pending = -1;
/* The rows as they are shown: the page's actions first, then the list and its text. `cursor` and
 * `top` count in this order; `order` leads back to the core's row. */
static int order[BD_ROWS_MAX], total, buttons, heading;
static unsigned long view = ~0ul;
static volatile unsigned long serial;

static void changed(void) { serial++; }
unsigned long faults_serial(void) { return serial; }

/* The catalog is read when the tab is first shown. */
static int ready(void)
{
    BdConfig cfg;
    if (app) return 1;
    memset(&cfg, 0, sizeof cfg);
    bd_car_transport(&cfg.transport);
    cfg.refresh = changed;
    app = bd_create(&cfg);
    if (app) bd_language(app, spanish);
    return app != NULL;
}

static int kind_at(int i) { return bd_kind(app, order[i]); }

/* The text before the list's first entry is the page's status line, not a row of it. */
static void arrange(void)
{
    int i, page = bd_page(app);
    total = buttons = heading = 0;
    for (i = 0; i < count; i++) if (bd_group(app, i) == 1 && buttons < FAULTS_BUTTONS) { order[total++] = i; buttons++; }
    i = 0;
    if (page < 2) for (; i < count && bd_group(app, i) != 2; i++) if (bd_group(app, i) == 0) heading++;
    for (i = 0; i < count; i++) {
        int g = bd_group(app, i), before = 0, k;
        if (g == 1) continue;
        if (g == 0 && page < 2) {
            for (k = 0; k < i; k++) if (bd_group(app, k) == 2) before = 1;
            if (!before) continue;
        }
        order[total++] = i;
    }
}

static int listed(void) { return total - buttons; }

static void show_cursor(void)
{
    int at = cursor - buttons;
    if (at < 0) return;                    /* a button is always on the screen */
    if (at < top) top = at;
    if (at >= top + FAULTS_VISIBLE) top = at - FAULTS_VISIBLE + 1;
}

static void load(void)
{
    unsigned long now;
    int i;
    if (!ready()) { count = total = buttons = 0; return; }
    count = bd_rows(app, rows, (int)BD_ROWS_MAX);
    arrange();
    now = bd_view(app);
    if (now != view) {
        view = now; top = 0; cursor = 0;
        /* A unit opens on its first fault; everywhere else on the first button (Cancel on the question). */
        if (bd_page(app) == 1) {
            for (i = buttons; i < total; i++) if (kind_at(i)) { cursor = i; break; }
            if (i == total && buttons > 1) cursor = 1;
        }
    }
    if (cursor >= total) cursor = total ? total - 1 : 0;
    if (top > listed() - FAULTS_VISIBLE) top = listed() > FAULTS_VISIBLE ? listed() - FAULTS_VISIBLE : 0;
}

/* To the next action. Text past the last one scrolls into view; past either end it wraps round,
 * so the buttons are one turn away from the bottom of a long list. */
static void move(int step)
{
    int i, k;
    for (i = cursor + step; i >= 0 && i < total; i += step) if (kind_at(i)) break;
    if (step < 0 && top > 0 && (i < buttons)) { /* text above the first entry: show it first */
        for (k = cursor - 1; k >= buttons; k--) if (kind_at(k)) break;
        if (k < buttons) { top--; return; }
    }
    if (i >= 0 && i < total) { cursor = i; show_cursor(); return; }
    if (step > 0 && top + FAULTS_VISIBLE < listed()) { top++; return; }
    for (i = step > 0 ? 0 : total - 1; i >= 0 && i < total; i += step)
        if (kind_at(i)) { cursor = i; if (i < buttons) top = 0; show_cursor(); return; }
}

void faults_language(int on)
{
    spanish = on;
    if (app) { bd_language(app, on); changed(); }
}

int faults_busy(void) { return app && !bd_idle(app); }
void faults_refuse(void) { pending = -1; refused = 1; changed(); }

void faults_run(void)
{
    if (app && pending >= 0) bd_select(app, pending);
    pending = -1;
    changed();
}

int faults_key(unsigned key, unsigned steps)
{
    int forward = key == 10 || key == 13;
    load();
    if (!app) return 0;
    if (!focus) {                          /* the keys still change tabs until the list is entered */
        if (key != 8 && key != 9 && key != 10) return 0;
        focus = 1; changed();
        return 1;
    }
    if (key == 11 || key == 12) { focus = 0; changed(); return 0; }
    refused = 0;
    if (key == 2) {
        if (count && bd_has_back(app)) bd_select(app, 0);
        else focus = 0;
    } else if (key == 8) {
        int row = total ? order[cursor] : -1, kind = bd_kind(app, row);
        show_cursor();
        if (kind == 2 || kind == 4) { pending = row; return 2; }
        if (kind) bd_select(app, row);
    } else if (key == 9 || key == 10 || key == 13 || key == 14) {
        if (!steps) steps = 1;
        while (steps--) move(forward ? 1 : -1);
    }
    changed();
    return 1;
}

static void fill(FaultRow *out, int i)
{
    snprintf(out->text, sizeof out->text, "%s", rows[order[i]]);
    if (!bd_fault_text(app, order[i], out->note, sizeof out->note)) out->note[0] = 0;
    out->kind = kind_at(i);
    out->cursor = focus && i == cursor;
}

void faults_screen(FaultScreen *out)
{
    int i, left;
    memset(out, 0, sizeof *out);
    load();
    if (!app) return;
    out->page = bd_page(app);
    for (i = 0; i < buttons; i++) fill(&out->button[out->buttons++], i);
    for (i = buttons + top; i < total && out->rows < FAULTS_VISIBLE; i++) fill(&out->row[out->rows++], i);
    for (i = 0, left = heading; i < count && left; i++) {
        size_t n = strlen(out->status);
        if (bd_group(app, i)) continue;
        snprintf(out->status + n, sizeof out->status - n, "%s%s", n ? "   -   " : "", rows[i]);
        left--;
    }
    out->top = (unsigned)top; out->total = (unsigned)listed();
    out->focus = focus; out->refused = refused;
}
