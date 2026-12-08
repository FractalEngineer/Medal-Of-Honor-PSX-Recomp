#include "moh_vr_launcher.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int expect(int condition, const char* what) {
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", what);
        return 1;
    }
    return 0;
}

static void set_env(const char* name, const char* value) {
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

int main(void) {
    int failures = 0;
    const char* path = "moh_vr_launcher_test.toml";
    FILE* file = fopen(path, "wb");
    if (!file) return 1;
    fputs(
        "[mkb]\n"
        "look_sensitivity = 7\n"
        "\n"
        "[vr]\n"
        "enabled = true\n"
        "runtime = \"current\"\n",
        file);
    fclose(file);

    MohVrLauncherSettings settings;
    moh_vr_launcher_read(&settings, path);

    failures += expect(settings.has_enabled && settings.enabled,
                       "vr.enabled read");
    failures += expect(strcmp(settings.runtime, "current") == 0,
                       "vr.runtime read");
    failures += expect(moh_vr_launcher_runtime_manifest("current") == 0,
                       "current runtime has no manifest override");

    const char* missing = "moh_vr_launcher_missing.toml";
    moh_vr_launcher_read(&settings, missing);
    failures += expect(!settings.has_enabled && !settings.enabled,
                       "missing file stays flat");
    failures += expect(strcmp(settings.runtime, "current") == 0,
                       "missing file defaults to current");

    set_env("RECOMPLAUNCHER", "1");
    set_env("MOH_LAUNCHER_CONFIG", path);
    set_env("PSX_VR_OPENXR", "");
    set_env("PSX_OPENXR_ENABLE", "");
    failures += expect(moh_vr_launcher_apply() == 1, "launcher profile applied");
    const char* stereo = getenv("PSX_VR_STEREO");
    const char* projection = getenv("PSX_VR_WEAPON_PROJECTION_SCALE");
    failures += expect(stereo && strcmp(stereo, "1") == 0, "stereo enabled");
    failures += expect(projection && strcmp(projection, "16") == 0,
                       "weapon projection scale applied");

    set_env("PSX_VR_OPENXR", "1");
    failures += expect(moh_vr_launcher_apply() == 0,
                       "explicit VR environment wins");

    set_env("RECOMPLAUNCHER", "");
    set_env("MOH_LAUNCHER_CONFIG", "");
    set_env("PSX_VR_OPENXR", "");
    remove(path);

    if (!failures) printf("moh_vr_launcher_test: ok\n");
    return failures ? 1 : 0;
}
