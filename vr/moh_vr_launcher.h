#pragma once

/* VR launch selection from the launcher's config file.
 *
 * The stand-alone VR scripts pass the whole profile through the environment.
 * RecompLauncher cannot set environment variables per setting, so it writes
 * [vr] into its launcher config and starts the game directly. This module
 * applies the same launch profile the scripts use, only when RECOMPLAUNCHER
 * is set and no explicit VR environment is present. */
typedef struct MohVrLauncherSettings {
    int has_enabled;
    int enabled;
    char runtime[32];
} MohVrLauncherSettings;

void moh_vr_launcher_read(MohVrLauncherSettings* settings, const char* path);

/* Resolve a named runtime to its OpenXR manifest, or NULL for "current". */
const char* moh_vr_launcher_runtime_manifest(const char* runtime);

/* Apply the launcher's VR profile to the process environment. Returns 1 when
 * a VR profile was applied, 0 when the game should stay flat. */
int moh_vr_launcher_apply(void);
