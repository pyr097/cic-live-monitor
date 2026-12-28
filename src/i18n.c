#include <string.h>
#include "n57/i18n.h"

static const char *const table[][4] = {
#include "i18n_table.h"
};
#define ROWS (sizeof table / sizeof *table)
unsigned n57_language = N57_LANG_EN;

unsigned n57_language_for(unsigned choice, unsigned cic)
{
    if (choice > N57_LANG_AUTO && choice < N57_LANGS) return choice;
    switch (cic) { /* BMW's coding values */
    case 1: return N57_LANG_DE;
    case 4: case 16: return N57_LANG_ES;
    case 5: return N57_LANG_IT;
    case 6: case 15: return N57_LANG_FR;
    default: return N57_LANG_EN;
    }
}

static int letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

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
    out[n] = 0;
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
