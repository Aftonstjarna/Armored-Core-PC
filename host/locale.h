#ifndef HOST_LOCALE_H
#define HOST_LOCALE_H

#define AC_LOC_MAX_LOCALES 32

#define AC_LOC_HAS_VOICE   (1u << 0)
#define AC_LOC_HAS_SUB     (1u << 1)
#define AC_LOC_HAS_FONT    (1u << 2)
#define AC_LOC_HAS_MENUS   (1u << 3)
#define AC_LOC_HAS_STRINGS (1u << 4)
#define AC_LOC_HAS_FMV     (1u << 5)

typedef struct {
    char code[16];     /* lowercase canonical code, e.g. "en", "jp", "es" */
    char name[32];     /* uppercase display name for menus, e.g. "ENGLISH" */
    char encoding[16]; /* "ascii", "sjis", "utf8" */
    char dir[1024];    /* resolved locale root dir; "" for built-in "en" */
    int literal_braces;/* 1 when '{' and '}' render as glyphs (e.g. PT-BR custom font) */
    unsigned int caps;
} AcLocaleInfo;

/* Scan locale directories (assets/ac1/locale/<code>/ plus legacy undub/ fallback for "jp").
 * Returns total registered locale count (always >= 1 for built-in "en"). */
int Host_LocaleScan(const char *assets_dir, const char *exe_dir, const char *data_dir);

int Host_LocaleCount(void);
const AcLocaleInfo *Host_LocaleGet(int idx);
const AcLocaleInfo *Host_LocaleFind(const char *code);
int Host_LocaleHasCap(const char *code, unsigned int cap);
int Host_LocaleHasAnyCap(const char *code, unsigned int cap_mask);
int Host_LocaleCountWithCap(unsigned int cap);
int Host_LocaleCountWithAnyCap(unsigned int cap_mask);
const char *Host_LocaleDir(const char *code);
const char *Host_LocaleDisplayName(const char *code);
const char *Host_LocaleNextWithCap(const char *cur_code, unsigned int cap, int delta, int include_off);
const char *Host_LocaleNextWithAnyCap(const char *cur_code, unsigned int cap_mask, int delta, const char *leading_special);

/* UI strings table loaded from <ui_locale_dir>/strings.ini. */
int Host_LocaleSetUi(const char *code);
const char *Host_LocaleUiCode(void);
int Host_LocaleLiteralBraces(void);
const char *Host_LocaleStr(const char *key, const char *fallback_en);
const char *Host_LocaleTranslate(const char *en_text);

/* Mod UI string overrides (checked before active locale strings.ini). */
void Host_LocaleClearModOverrides(void);
void Host_LocaleSetModOverride(const char *key, const char *val);

#endif /* HOST_LOCALE_H */
