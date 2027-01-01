#include "proto.h"
#include "detail.h"
#include <stdio.h>
#include <string.h>

const unsigned char BD_REQ_KWP_IDENT[2] = {0x1a, 0x80};
const unsigned char BD_REQ_KWP_DTC[4] = {0x18, 0x02, 0xff, 0xff};
const unsigned char BD_REQ_KWP_CLEAR[3] = {0x14, 0xff, 0xff}; /* as FS_LOESCHEN of the KWP units */
const unsigned char BD_REQ_UDS_IDENT[3] = {0x22, 0xf1, 0x50};
const unsigned char BD_REQ_UDS_DTC[3] = {0x19, 0x02, 0x0c};   /* pending or confirmed */
const unsigned char BD_REQ_UDS_CLEAR[4] = {0x14, 0xff, 0xff, 0xff};

int bd_ident_kwp(const unsigned char *r, unsigned n, unsigned *diag, char var[5])
{
    static const char hex[] = "0123456789ABCDEF";
    if (!r || n < 14u || r[0] != 0x5a || r[1] != 0x80) return -1;
    *diag = (unsigned)r[10] << 8 | r[11];
    var[0] = hex[r[12] >> 4]; var[1] = hex[r[12] & 15u];
    var[2] = hex[r[13] >> 4]; var[3] = hex[r[13] & 15u]; var[4] = 0;
    return 0;
}

int bd_ident_uds(const unsigned char *r, unsigned n, unsigned long *index)
{
    if (!r || n != 6u || r[0] != 0x62 || r[1] != 0xf1 || r[2] != 0x50) return -1;
    *index = (unsigned long)r[3] << 16 | (unsigned long)r[4] << 8 | r[5];
    return 0;
}

/* Of a cut reply (BD_CUT) the whole records are kept. */

int bd_dtc_kwp(const unsigned char *r, unsigned n, BdDtc *out, unsigned max, unsigned *total)
{
    unsigned i, count;
    if (!r || n < 2u || r[0] != 0x58 || (n != 2u + 3u * r[1] && !(n == BD_CUT && 2u + 3u * r[1] > n))) return -1;
    count = r[1];
    if (total) *total = count;
    if (count > (n - 2u) / 3u) count = (n - 2u) / 3u;
    for (i = 0; i < count && i < max; i++) {
        out[i].code = (unsigned long)r[2 + 3 * i] << 8 | r[3 + 3 * i];
        out[i].status = r[4 + 3 * i];
    }
    return (int)(count < max ? count : max);
}

int bd_dtc_uds(const unsigned char *r, unsigned n, BdDtc *out, unsigned max, unsigned *total)
{
    unsigned i, count, faults = 0;
    if (!r || n < 3u || r[0] != 0x59 || r[1] != 0x02 || ((n - 3u) % 4u && n != BD_CUT)) return -1;
    count = (n - 3u) / 4u;
    for (i = 0; i < count; i++) {
        const unsigned char *p = r + 3 + 4 * i;
        if (!BD_UDS_FAULT(p[3])) continue;
        if (faults < max) {
            out[faults].code = (unsigned long)p[0] << 16 | (unsigned long)p[1] << 8 | p[2];
            out[faults].status = p[3];
        }
        faults++;
    }
    if (total) *total = faults;
    return (int)(faults < max ? faults : max);
}

void bd_uw_text(const BdUw *u, const unsigned char *p, char out[48])
{
    unsigned long raw = 0;
    unsigned k;
    double v;
    for (k = 0; k < u->width; k++) raw = (raw << 8 | p[k]) & 0xffffffffUL;
    if (u->kind == 2) {
        for (k = 0; k < u->width && k < 20u; k++) out += sprintf(out, "%02X", p[k]);
        return;
    }
    if (u->kind != 1) v = (double)raw;
    else v = u->width == 1 ? (double)(signed char)raw : u->width == 2 ? (double)(short)raw : (double)(int)(unsigned)raw;
    v = v * u->mul / u->div + u->add;
    sprintf(out, v > 99999.0 || v < -99999.0 ? "%.0f" : "%.2f", v);
}

static const BdUw *named(const BdUnits *all, unsigned long id)
{
    unsigned a = 0, b = all->n;
    while (a < b) {
        unsigned m = (a + b) / 2u;
        if (all->row[m].id == id) return &all->row[m].u;
        if (all->row[m].id < id) a = m + 1u; else b = m;
    }
    return NULL;
}

static void keep(BdDetail *d, BdDetailOut *out, const BdUw *u, const unsigned char *p)
{
    if (out->n >= BD_DETAIL_UW) return;
    d->u[out->n] = *u;
    bd_uw_text(u, p, out->text[out->n++]);
    d->n = out->n;
}

int bd_detail_msx(const unsigned char *r, unsigned n, const BdUnits *all, BdDetail *d, BdDetailOut *out)
{
    const unsigned char *b = r + 6;
    unsigned i;
    memset(d, 0, sizeof *d);
    memset(out, 0, sizeof *out);
    if (!r || n < 35u || r[0] != 0x61 || r[1] != 0x0a || r[2] != 1) return -1;
    out->has_hfk = out->has_lz = out->has_km = 1;
    out->hfk = b[1]; out->lz = b[28];
    out->km = ((unsigned long)b[3] << 8 | b[4]) * 8UL;
    for (i = 0; i < 4u; i++) {
        const BdUw *u = named(all, 0x5800UL | b[6u + 2u * i]);
        if (u && u->width == 1) keep(d, out, u, b + 5u + 2u * i);
    }
    return 0;
}

int bd_detail_uds(const unsigned char *ext, unsigned en, const unsigned char *r, unsigned n, const BdUnits *all,
                  BdDetail *d, BdDetailOut *out, unsigned long km[BD_RECORDS], unsigned *records)
{
    unsigned p = 6, count;
    memset(d, 0, sizeof *d);
    memset(out, 0, sizeof *out);
    *records = 0;
    if (en >= 10u && ext[0] == 0x59 && ext[1] == 0x06 && ext[6] == 1 && ext[8] == 2) { out->has_hfk = 1; out->hfk = ext[9]; }
    if (!r || n < 6u || r[0] != 0x59 || r[1] != 0x04) return out->has_hfk ? 0 : -1;
    while (p + 2u <= n && *records < BD_RECORDS) {
        int first = !*records;
        count = r[p + 1u]; p += 2u;
        (*records)++; km[*records - 1u] = ~0UL;
        while (count--) {
            unsigned long id;
            unsigned width;
            const BdUw *u = NULL;
            if (p + 2u > n) return 0;
            id = (unsigned long)r[p] << 8 | r[p + 1u]; p += 2u;
            if (id == 0x1700 || id == 0x1702) width = 3;
            else if (id == 0x1701) width = 4;
            else if (id == 0x1731) width = 1;
            else {
                u = named(all, id);
                if (!u) return 0;                       /* its length is not known: nothing after it either */
                width = u->width;
            }
            if (p + width > n) return 0;
            if (id == 0x1700) {
                km[*records - 1u] = (unsigned long)r[p] << 16 | (unsigned long)r[p + 1u] << 8 | r[p + 2u];
                if (first) { out->has_km = 1; out->km = km[0]; }
            } else if (u && first) keep(d, out, u, r + p);
            p += width;
        }
    }
    return 0;
}

int bd_detail_decode(const unsigned char *r, unsigned n, const BdDetail *d, BdDetailOut *out)
{
    const unsigned char *b;
    unsigned body, i, p, need;
    memset(out, 0, sizeof *out);
    if (!r || n < 6u || r[0] != 0x57 || r[1] != 0x01 || !d) return -1;
    b = r + 5; body = n - 5u;
    need = (unsigned)d->uw;
    for (i = 0; i < d->n; i++) need += d->u[i].width;
    if (d->uw < 0 || body != need) return -1;
    if (d->hfk >= 0) { out->has_hfk = 1; out->hfk = b[d->hfk]; }
    if (d->lz >= 0) { out->has_lz = 1; out->lz = b[d->lz]; }
    if (d->km >= 0) { out->has_km = 1; out->km = ((unsigned long)b[d->km] << 8 | b[d->km + 1]) * d->scale; }
    p = (unsigned)d->uw;
    for (i = 0; i < d->n; i++) {
        const BdUw *u = &d->u[i];
        bd_uw_text(u, b + p, out->text[i]);
        p += u->width;
    }
    out->n = d->n;
    return 0;
}
