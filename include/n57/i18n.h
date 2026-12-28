/* German, French and Italian, laid over the English of the screens. Spanish is the source
 * language of the app (text.h gives the English). */
#ifndef N57_I18N_H
#define N57_I18N_H
#include <stddef.h>
enum { N57_LANG_AUTO, N57_LANG_EN, N57_LANG_ES, N57_LANG_DE, N57_LANG_FR, N57_LANG_IT, N57_LANGS };
extern unsigned n57_language; /* the one in use, never AUTO */
/* The language for the user's choice and the CIC's own code (mmi.language). */
unsigned n57_language_for(unsigned choice, unsigned cic);
/* Each known English phrase replaced; unchanged (the same pointer) in English and Spanish. */
const char *n57_translate(const char *english, char *out, size_t cap);
/* Only when the whole string is known: for rows that are mostly catalog text. */
const char *n57_translate_exact(const char *english);
#endif
