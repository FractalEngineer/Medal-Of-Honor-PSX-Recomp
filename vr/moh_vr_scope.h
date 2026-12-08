#pragma once

#include "mod_plugins.h"

#include <stdint.h>

#define MOH_VR_SCOPE_WEAPON_ID 5u
#define MOH_VR_SCOPE_ZOOM 2.5

/* The scoped rifle consumes the held right grip as a host-side focal zoom.
 * It deliberately does not enter the native R2/ADS path. */
int moh_vr_scope_held(const PSXModOpenXRInput* input, unsigned weapon_id,
                      int paused);

/* Zoom both eye focal lengths while preserving asymmetric centres, pose and
 * interpupillary distance. */
int moh_vr_scope_apply_zoom(PSXModRenderView* view, double zoom);
