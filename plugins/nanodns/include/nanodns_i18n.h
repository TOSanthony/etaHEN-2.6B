#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum nanodns_lang {
    NANODNS_LANG_EN = 0,
    NANODNS_LANG_FR = 1,
} nanodns_lang_t;

/* Initialize / refresh the current system language. Returns true if it changed. */
bool nanodns_i18n_refresh(void);

nanodns_lang_t nanodns_i18n_get_lang(void);

/* Translate a key to the current language's string. */
const char *nanodns_tr(const char *key);

#ifdef __cplusplus
}
#endif
