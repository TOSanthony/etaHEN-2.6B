#include "nanodns_i18n.h"

#include <stdatomic.h>
#include <string.h>

extern int sceSystemServiceParamGetInt(int param_id, int *value);

typedef struct nanodns_tr_entry {
    const char *key;
    const char *en;
    const char *fr;
} nanodns_tr_entry;

static const nanodns_tr_entry kTranslations[] = {
    {"title", "nanoDNS", "nanoDNS"},
    {"about_title", "About", "A propos"},
    {"about_desc",
     "Managed DNS proxy (drakmor/nanoDNS): blocks PlayStation update/telemetry domains and "
     "forwards everything else to your configured upstream resolvers. Edit "
     "/data/nanodns/nanodns.ini for overrides, exceptions and upstream servers.",
     "Proxy DNS gere (drakmor/nanoDNS) : bloque les domaines de mise a jour/telemetrie "
     "PlayStation et transmet le reste a tes resolveurs configures. Modifie "
     "/data/nanodns/nanodns.ini pour les redirections, exceptions et serveurs amont."},
    {"enabled_title", "Enabled", "Active"},
    {"enabled_desc",
     "Start the DNS proxy on port 53, listening on the addresses set in nanodns.ini.",
     "Demarre le proxy DNS sur le port 53, sur les adresses definies dans nanodns.ini."},
    {"restart_title", "Restart Proxy", "Redemarrer le proxy"},
    {"restart_desc",
     "Stop and start the DNS proxy, re-reading nanodns.ini.",
     "Arrete puis relance le proxy DNS, en relisant nanodns.ini."},
};

#define TRANSLATION_COUNT (sizeof(kTranslations) / sizeof(kTranslations[0]))

static atomic_int g_current_lang = ATOMIC_VAR_INIT(NANODNS_LANG_EN);
static atomic_int g_initialized = ATOMIC_VAR_INIT(0);

bool nanodns_i18n_refresh(void) {
    int sys_lang = 1;
    if (sceSystemServiceParamGetInt(1, &sys_lang) < 0) {
        if (!atomic_load_explicit(&g_initialized, memory_order_relaxed)) {
            atomic_store_explicit(&g_current_lang, NANODNS_LANG_EN, memory_order_relaxed);
            atomic_store_explicit(&g_initialized, 1, memory_order_relaxed);
            return true;
        }
        return false;
    }

    /* 2 = French (CA/FR system language ids). */
    nanodns_lang_t resolved =
        (sys_lang == 2 || sys_lang == 22) ? NANODNS_LANG_FR : NANODNS_LANG_EN;

    nanodns_lang_t old_lang =
        (nanodns_lang_t)atomic_load_explicit(&g_current_lang, memory_order_relaxed);
    int was_inited = atomic_load_explicit(&g_initialized, memory_order_relaxed);

    atomic_store_explicit(&g_current_lang, resolved, memory_order_relaxed);
    atomic_store_explicit(&g_initialized, 1, memory_order_relaxed);

    return (!was_inited) || (old_lang != resolved);
}

nanodns_lang_t nanodns_i18n_get_lang(void) {
    if (!atomic_load_explicit(&g_initialized, memory_order_relaxed)) {
        nanodns_i18n_refresh();
    }
    return (nanodns_lang_t)atomic_load_explicit(&g_current_lang, memory_order_relaxed);
}

const char *nanodns_tr(const char *key) {
    if (!key) return "";
    nanodns_lang_t lang = nanodns_i18n_get_lang();
    for (size_t i = 0; i < TRANSLATION_COUNT; ++i) {
        if (strcmp(kTranslations[i].key, key) == 0) {
            return (lang == NANODNS_LANG_FR) ? kTranslations[i].fr : kTranslations[i].en;
        }
    }
    return key;
}
