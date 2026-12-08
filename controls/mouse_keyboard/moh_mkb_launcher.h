#pragma once

#include <stddef.h>

/* Optional RecompLauncher overrides for the mouse/keyboard mod.
 *
 * RecompLauncher starts the game directly (--no-launcher) and cannot rewrite
 * mods/state.toml, which belongs to the player and the in-game Mods page. When
 * the launcher started us (RECOMPLAUNCHER is set) it passes its own config
 * file through MOH_LAUNCHER_CONFIG; the mod reads [mkb] and [mkb_bindings] from
 * that file and applies them over the saved selection for this launch only.
 *
 * The parser is deliberately a small TOML subset: the launcher writes plain
 * `key = value` lines in those two tables, and a full TOML dependency is not
 * warranted for three keys and twenty bindings.
 *
 * Binding values may be either the mod's native tokens ("key:26,mouse:3") or
 * friendly names from the launcher UI ("W", "Left Mouse", "Wheel Up"). */

typedef struct MohMkbBindingOverride {
    char id[48];
    char value[192];
} MohMkbBindingOverride;

typedef struct MohMkbLauncherSettings {
    int has_look_sensitivity;
    int look_sensitivity;
    int has_aim_sensitivity;
    int aim_sensitivity;
    int has_aimed_zoom;
    int aimed_zoom;
    int binding_count;
    MohMkbBindingOverride bindings[32];
} MohMkbLauncherSettings;

void moh_mkb_launcher_read(MohMkbLauncherSettings* settings, const char* path);

/* 0 when the key is absent or has no integer value. */
int moh_mkb_launcher_integer(const MohMkbLauncherSettings* settings,
                             const char* key, int* found);

/* Convert one override binding to the mod's token format. Returns 1 when the
 * table had an entry for this id (even when it is empty). */
int moh_mkb_launcher_binding_tokens(const MohMkbLauncherSettings* settings,
                                    const char* id, char* out, size_t capacity);
