#include "moh_vr_launcher.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* trim(char* text) {
    while (*text && isspace((unsigned char)*text)) ++text;
    char* end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) *--end = '\0';
    return text;
}

static void unquote(char* value) {
    const size_t size = strlen(value);
    if (size >= 2 && value[0] == '"' && value[size - 1] == '"') {
        memmove(value, value + 1, size - 2);
        value[size - 2] = '\0';
    }
}

void moh_vr_launcher_read(MohVrLauncherSettings* settings, const char* path) {
    if (!settings) return;
    memset(settings, 0, sizeof(*settings));
    snprintf(settings->runtime, sizeof(settings->runtime), "current");
    if (!path || !path[0]) return;
    FILE* file = fopen(path, "rb");
    if (!file) return;

    int in_vr = 0;
    char line[512];
    while (fgets(line, sizeof(line), file)) {
        char* text = trim(line);
        if (!*text || *text == '#') continue;
        if (*text == '[') {
            char* close = strchr(text, ']');
            if (!close) continue;
            *close = '\0';
            in_vr = strcmp(trim(text + 1), "vr") == 0;
            continue;
        }
        if (!in_vr) continue;
        char* equal = strchr(text, '=');
        if (!equal) continue;
        *equal = '\0';
        char* key = trim(text);
        char* value = trim(equal + 1);
        value[strcspn(value, "#")] = '\0';
        value = trim(value);
        unquote(value);
        if (strcmp(key, "enabled") == 0) {
            settings->has_enabled = 1;
            settings->enabled = strcmp(value, "true") == 0 ||
                                strcmp(value, "1") == 0 ||
                                strcmp(value, "on") == 0;
        } else if (strcmp(key, "runtime") == 0) {
            snprintf(settings->runtime, sizeof(settings->runtime), "%s", value);
        }
    }
    fclose(file);
}

static int file_exists(const char* path) {
    FILE* file = fopen(path, "rb");
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int try_manifest(char* out, size_t capacity, const char* root,
                        const char* relative) {
    if (!root || !*root) return 0;
    snprintf(out, capacity, "%s\\%s", root, relative);
    return file_exists(out);
}

const char* moh_vr_launcher_runtime_manifest(const char* runtime) {
    static char manifest[1024];
    if (!runtime || !*runtime || strcmp(runtime, "current") == 0) return 0;
#ifdef _WIN32
    const char* program_files = getenv("ProgramFiles");
    const char* program_files_x86 = getenv("ProgramFiles(x86)");
    const char* local_app_data = getenv("LOCALAPPDATA");
    if (strcmp(runtime, "vdxr") == 0) {
        if (try_manifest(manifest, sizeof(manifest), program_files,
                "Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json") ||
            try_manifest(manifest, sizeof(manifest), program_files_x86,
                "Virtual Desktop Streamer\\OpenXR\\virtualdesktop-openxr.json") ||
            try_manifest(manifest, sizeof(manifest), local_app_data,
                "Programs\\VirtualDesktopStreamer\\OpenXR\\virtualdesktop-openxr.json"))
            return manifest;
    } else if (strcmp(runtime, "oculus") == 0) {
        if (try_manifest(manifest, sizeof(manifest), program_files,
                "Meta Horizon\\Support\\oculus-runtime\\oculus_openxr_64.json") ||
            try_manifest(manifest, sizeof(manifest), program_files,
                "Oculus\\Support\\oculus-runtime\\oculus_openxr_64.json"))
            return manifest;
    } else if (strcmp(runtime, "steamvr") == 0) {
        if (try_manifest(manifest, sizeof(manifest), program_files_x86,
                "Steam\\steamapps\\common\\SteamVR\\steamxr_win64.json") ||
            try_manifest(manifest, sizeof(manifest), program_files,
                "Steam\\steamapps\\common\\SteamVR\\steamxr_win64.json"))
            return manifest;
    }
#else
    (void)try_manifest;
    (void)file_exists;
#endif
    return 0;
}

static int process_env_set(const char* name) {
    const char* value = getenv(name);
    return value && *value;
}

static void set_env_if_unset(const char* name, const char* value) {
    if (process_env_set(name)) return;
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

int moh_vr_launcher_apply(void) {
    const char* launcher = getenv("RECOMPLAUNCHER");
    if (!launcher || !*launcher || strcmp(launcher, "0") == 0) return 0;
    if (process_env_set("PSX_VR_OPENXR") || process_env_set("PSX_OPENXR_ENABLE"))
        return 0;
    const char* path = getenv("MOH_LAUNCHER_CONFIG");
    if (!path || !*path) path = getenv("MOH_SETTINGS_PATH");
    if (!path || !*path) return 0;
    MohVrLauncherSettings settings;
    moh_vr_launcher_read(&settings, path);
    if (!settings.has_enabled || !settings.enabled) return 0;

    const char* manifest = moh_vr_launcher_runtime_manifest(settings.runtime);
    if (strcmp(settings.runtime, "current") != 0 && !manifest) {
        fprintf(stdout,
                "moh-vr: no OpenXR manifest for runtime '%s'; staying flat\n",
                settings.runtime);
        fflush(stdout);
        return 0;
    }
    if (manifest) set_env_if_unset("XR_RUNTIME_JSON", manifest);

    static const struct { const char* name; const char* value; } profile[] = {
        {"PSX_OPENXR", "1"},
        {"PSX_VR_OPENXR", "1"},
        {"PSX_VR_STEREO", "1"},
        {"PSX_VR_PROBE", "0"},
        {"PSX_VR_INTERP", "0"},
        {"PSX_VR_PROJECTIVE", "1"},
        {"PSX_STEREO_SHED", "0"},
        {"PSX_INTERNAL_RESOLUTION", "1080p"},
        {"PSX_DITHERING", "0"},
        {"PSX_VR_HEAD_FRUSTUM", "1"},
        {"PSX_VR_MOVEMENT", "1"},
        {"PSX_VR_MENU_SURFACE", "1"},
        {"PSX_VR_MENU_DISTANCE", "2"},
        {"PSX_VR_MENU_WIDTH", "2"},
        {"PSX_VR_MOVE_DEADZONE", "0.2"},
        {"PSX_VR_TURN_GAIN", "0.78"},
        {"PSX_VR_LASER_RAY", "1"},
        {"PSX_VR_LASER_DOT", "2"},
        {"PSX_VR_WEAPON_AIM", "1"},
        {"PSX_VR_WEAPON_MODEL_UNITS_PER_METER", "850"},
        {"PSX_VR_WEAPON_PROJECTION_SCALE", "16"},
        {"PSX_VR_WEAPON_PIVOT", "80,150,100"},
        {"PSX_VR_PASS_DRAW", "1"},
        {"PSX_VR_WORLD_SCALE", "3"},
        {"PSX_VR_IPD_MM", "67"},
        {"PSX_VR_UNITS_PER_METER", "716.4179104477612"},
        {"PSX_VR_HEAD_YAW", "0"},
        {"PSX_VR_HEAD_POSITION", "0,0,0"},
        {"PSX_VR_DRAW_MASK", "15"},
        {"PSX_VR_AUTHORED_FOCAL", "1"},
        {"PSX_VR_TEXT", "1"},
        {"PSX_VR_HUD_ICON", "1"},
        {"PSX_VR_DESKTOP_FOV", "0"},
    };
    for (size_t i = 0; i < sizeof(profile) / sizeof(profile[0]); ++i)
        set_env_if_unset(profile[i].name, profile[i].value);
    return 1;
}
