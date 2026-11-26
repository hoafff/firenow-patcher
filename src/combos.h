#ifndef FNP_COMBOS_H
#define FNP_COMBOS_H

#include "build_config.h"
#include "patch_engine.h"

#define FNP_MAX_SAVED_COMBOS  32U
#define FNP_COMBO_NAME_CAP    64U

typedef struct {
    char    name[FNP_COMBO_NAME_CAP];
    bool    toggles[FNP_TOGGLE_COUNT];
    uint8_t tiers[FNP_TIER_COUNT]; // 1-based (1 = Gốc/OFF)
} SavedCombo;

typedef struct {
    SavedCombo items[FNP_MAX_SAVED_COMBOS];
    size_t     count;
} ComboStore;

void   fnp_combo_init(SavedCombo *c, const char *name);
void   fnp_combo_capture(SavedCombo *c, const char *name, const PatchState *st);
size_t fnp_combo_count_items(const SavedCombo *c);

void fnp_combos_init(ComboStore *store);
int  fnp_combos_find(const ComboStore *store, const char *name);
bool fnp_combos_load(ComboStore *store, const char *path);
bool fnp_combos_save(const ComboStore *store, const char *dir_path, const char *file_path,
                     char *err_buf, size_t err_cap);

// Pure parse/serialize helpers (unit-testable without disk)
void   fnp_combos_parse_text(ComboStore *store, const char *text);
size_t fnp_combos_serialize(const ComboStore *store, char *out, size_t cap);

#endif // FNP_COMBOS_H
