#include <string.h>
#include "n57/i18n.h"

static const char *const table[][8] = {
#include "i18n_table.h"
};
#define ROWS (sizeof table / sizeof *table)
#define CIC_RUSSIAN 17u
unsigned n57_language = N57_LANG_EN;

unsigned n57_language_for(unsigned choice, unsigned cic)
{
    if (choice > N57_LANG_AUTO && choice < N57_LANGS) return choice;
    switch (cic) { /* BMW's coding values */
    case 1: return N57_LANG_DE;
    case 4: case 16: return N57_LANG_ES;
    case 5: return N57_LANG_IT;
    case 6: case 15: return N57_LANG_FR;
    case 7: case 8: return N57_LANG_NL; /* Flemish, Dutch */
    case 14: return N57_LANG_PT;
    case CIC_RUSSIAN: return N57_LANG_RU;
    case 18: return N57_LANG_PL;
    default: return N57_LANG_EN;
    }
}

unsigned n57_language_bmw(unsigned lang, unsigned cic)
{
    return lang == N57_LANG_RU && cic != CIC_RUSSIAN ? N57_LANG_EN : lang;
}

static int letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

/* The length without a UTF-8 letter that was cut in two. */
static size_t whole(const char *s, size_t n)
{
    size_t i = n;
    while (i && ((unsigned char)s[i - 1] & 0xc0) == 0x80) i--;
    if (i && (unsigned char)s[i - 1] >= 0xc0) {
        unsigned char c = (unsigned char)s[i - 1];
        if (n - i + 1 < (c >= 0xf0 ? 4u : c >= 0xe0 ? 3u : 2u)) return i - 1;
    }
    return n;
}

void n57_upper(char *out, const char *s, size_t cap)
{
    size_t n = 0;
    while (*s && n + 1 < cap) {
        unsigned char a = (unsigned char)*s++, b = (unsigned char)*s;
        if (a >= 'a' && a <= 'z') a = (unsigned char)(a - 32);
        else if ((a == 0xd0 || a == 0xd1 || (a >= 0xc3 && a <= 0xc5)) && b >= 0x80 && n + 2 < cap) {
            if (a == 0xd0 && b >= 0xb0) b = (unsigned char)(b - 0x20);                /* a..p */
            else if (a == 0xd1 && b < 0x90) { a = 0xd0; b = (unsigned char)(b + 0x20); } /* r..ya */
            else if (a == 0xd1 && b == 0x91) { a = 0xd0; b = 0x81; }                  /* yo */
            else if (a == 0xc3 && b >= 0xa0 && b != 0xb7 && b != 0xbf) b = (unsigned char)(b - 0x20); /* Latin-1 */
            else if (a == 0xc4 && (b == 0x85 || b == 0x87 || b == 0x99)) b--;         /* Polish */
            else if (a == 0xc5 && (b == 0x82 || b == 0x84 || b == 0x9b || b == 0xba || b == 0xbc)) b--;
            out[n++] = (char)a;
            a = b;
            s++;
        }
        out[n++] = (char)a;
    }
    out[whole(out, n)] = 0;
}

const char *n57_translate(const char *s, char *out, size_t cap)
{
    unsigned column;
    size_t n = 0, i, k;
    int inside = 0; /* in the middle of a word nothing matches */
    if (n57_language < N57_LANG_DE || !s || !*s || !cap) return s;
    column = n57_language - N57_LANG_DE + 1;
    while (*s && n + 1 < cap) {
        if (!inside) {
            for (i = 0; i < ROWS; i++) {
                const char *key = table[i][0];
                if (*s != *key) continue;
                k = strlen(key);
                if (!strncmp(s, key, k) && !(letter(key[k - 1]) && letter(s[k]))) break;
            }
            if (i < ROWS) {
                const char *v = table[i][column];
                while (*v && n + 1 < cap) out[n++] = *v++;
                s += strlen(table[i][0]);
                continue;
            }
        }
        inside = letter(*s);
        out[n++] = *s++;
    }
    out[whole(out, n)] = 0;
    return out;
}

const char *n57_translate_exact(const char *s)
{
    size_t i;
    if (n57_language < N57_LANG_DE) return s;
    for (i = 0; i < ROWS; i++)
        if (!strcmp(s, table[i][0])) return table[i][n57_language - N57_LANG_DE + 1];
    return s;
}
