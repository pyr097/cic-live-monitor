/* Extended KWP fault data (FS_LESEN_DETAIL): layout + environment values.
 * Layouts come from catalog/detail/<SGBD>.txt, written only for SGBDs whose
 * decoding was verified against the EdiabasLib oracle (tools/bmw_detail.py). */
#ifndef BD_DETAIL_H
#define BD_DETAIL_H
#define BD_DETAIL_UW 24u

typedef struct {
    unsigned width;           /* bytes */
    int kind;                 /* 0 unsigned, 1 signed, 2 hex */
    double mul, div, add;
    char unit[12], name[64];
} BdUw;

typedef struct {
    int hfk, lz, km, uw;      /* body offsets (body[0] follows the status byte), -1 none */
    unsigned scale;           /* km per count */
    unsigned n;
    BdUw u[BD_DETAIL_UW];
} BdDetail;

typedef struct {
    int has_hfk, has_lz, has_km;
    unsigned hfk, lz;
    unsigned long km;
    unsigned n;
    char text[BD_DETAIL_UW][48];   /* formatted value per environment entry */
} BdDetailOut;

/* The values an engine ECU can name in its reply by themselves: all U lines of a file, sorted by id. */
typedef struct { unsigned long id; BdUw u; } BdNamed;
typedef struct { BdNamed *row; unsigned n; } BdUnits;
/* One value as text. */
void bd_uw_text(const BdUw *u, const unsigned char *p, char out[48]);
/* MSx (petrol, E series): r = 61 0A 01 code16 status body, four values of one byte with the low byte of their id 58xx.
 * UDS: ext = 59 06 ... (or size 0), r = 59 04 code24 status, then records of ids and data. Mileages of the further
 * records in km[]. The units come from `all`; d gets those of the values shown. Returns 0, or -1 (wrong shape). */
int bd_detail_msx(const unsigned char *r, unsigned n, const BdUnits *all, BdDetail *d, BdDetailOut *out);
#define BD_RECORDS 4u
int bd_detail_uds(const unsigned char *ext, unsigned en, const unsigned char *r, unsigned n, const BdUnits *all,
                  BdDetail *d, BdDetailOut *out, unsigned long km[BD_RECORDS], unsigned *records);
/* r = 57 01 code16 status body... Returns 0, or -1 (wrong shape / length). */
int bd_detail_decode(const unsigned char *r, unsigned n, const BdDetail *d, BdDetailOut *out);
#endif
