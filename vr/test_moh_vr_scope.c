#include "moh_vr_scope.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

int main(void) {
    PSXModOpenXRInput input = {0};
    input.struct_size = sizeof input;
    input.focused = 1;
    input.squeeze_active[1] = 1;
    input.squeeze[1] = .55f;
    assert(moh_vr_scope_held(&input, 5, 0));
    input.squeeze[1] = .549f;
    assert(!moh_vr_scope_held(&input, 5, 0));
    input.squeeze[1] = 1;
    assert(!moh_vr_scope_held(&input, 4, 0));
    assert(!moh_vr_scope_held(&input, 5, 1));
    input.focused = 0;
    assert(!moh_vr_scope_held(&input, 5, 0));
    input.focused = 1;
    input.squeeze[1] = NAN;
    assert(!moh_vr_scope_held(&input, 5, 0));

    PSXModRenderView view = {0};
    view.struct_size = sizeof view;
    view.fx_q16 = 50000;
    view.fy_q16 = 60000;
    view.cx_delta_q16 = 1234;
    view.cy_delta_q16 = -567;
    const double rotation[9] = {1,0,0,0,1,0,0,0,1};
    memcpy(view.rotation, rotation, sizeof rotation);
    assert(moh_vr_scope_apply_zoom(&view, MOH_VR_SCOPE_ZOOM));
    assert(view.fx_q16 == 125000 && view.fy_q16 == 150000);
    assert(view.cx_delta_q16 == 1234 && view.cy_delta_q16 == -567);
    assert(!moh_vr_scope_apply_zoom(NULL, MOH_VR_SCOPE_ZOOM));
    assert(!moh_vr_scope_apply_zoom(&view, 0.5));
    return 0;
}
