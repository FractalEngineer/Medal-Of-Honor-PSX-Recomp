# Wrist Damage Marker Handoff - 2026-11-02

## Status

**SUPERSEDED BY OPERATOR DECISION: THE HIT MARKER IS REMOVED.**

On 2026-11-03 the operator directed that the hit-marker work be reverted. The
native damage packet is unlinked during VR gameplay and no marker is composited
into the wrist HUD. Do not reintroduce the marker unless the operator asks for
it explicitly. The remainder of this document is retained as failure history.

Current Release executable:

`build-release/Medal_of_Honor__Recompiled.exe`

SHA-256:

`E5F4DB7A1DF3B2DF84E04C35EFDA951E8CCD1E948CD02A67F28AE8981BC3EEA4`

Current marker-removal evidence:

`analysis/runtime/verification-three-slots-20261102/slot2-hit-marker-removed-1/damage-wrist-crop.png`

The operator's screenshot is visually the same failure as that capture.

## User-Visible Failure

The red native damage marker is still not being presented like a native damage
indicator on the left-wrist compass. In the latest capture it appears as a
large, broad red wedge over the middle of the compass. It destroys compass
readability and does not match the intended native marker appearance.

Prior operator feedback rejected the earlier attempts as:

- Too large, touching or overflowing the compass/health-ring area.
- Apparently leaning or clipping into the compass.
- Too low and too small after a shrink-and-center attempt.
- Still visibly wrong after restoring native size and recentering it.

Do not describe this behavior as fixed without explicit physical-headset
confirmation from the operator.

## Important Correction

The current implementation does **not** create a separate OpenXR triangle
surface. The compass, marker, and health ring are all composed into the same
left-wrist RGBA texture, which is then uploaded once with
`PSX_MOD_OPENXR_SURFACE_FACE_HEAD`.

Therefore, the remaining defect is not a separate marker plane or a simple
3D angle problem. It is the content, size, shape, placement, or interpretation
of the native damage packet inside the 2D wrist texture. Treat "make it
coplanar" as satisfied structurally by the single-texture composition, but do
not treat that as visual acceptance.

## Current Implementation

Relevant files and behavior:

- `vr/psx_vr_stereo.c`
  - `vr_native_damage_packet()` matches the exact five-word packet:
    `04000000 20000040 002C003C 001E001E 001E0058`.
  - `vr_hud_unlink_health()` removes matching damage nodes from the submitted
    native OT during VR gameplay. This suppression is independent of whether
    the wrist HUD surface succeeds.
  - `vr_capture_native_hud()` captures only the normal wrist compass/health
    artwork and performs no damage overlay capture.
- `vr/moh_vr_hud.c`
  - Contains only the native HUD cutout and wrist-surface code.
  - No damage overlay storage, composition transform, notification API, or
    failure disables the left wrist HUD.
- `vr/test_native_hud.c`
  - Contains the focused native HUD cutout, fallback, stale-frame and
    projection tests; marker-specific tests were removed.

The wrist marker transforms described below are historical and must not be
restored.

## Attempts Already Rejected

1. **Raw native packet at original screen coordinates**
   - Evidence: `slot2-hit-marker-5`.
   - Packet vertices were copied without any 2D placement transform.
   - Operator rejected the visible overflow/clipping.

2. **Shrink and center to a small panel sprite**
   - Source was scaled to approximately 44x11 and centered in the panel.
   - Evidence: `slot2-hit-marker-7`.
   - Operator rejected it as offset too low and too small.

3. **Restore native 58x14 size and recenter with inferred bounds**
   - Initial version inferred the source bounds from nonzero pixels in the
     damage matte. Matte padding made that placement unstable.
   - The final current version fixes the source rectangle explicitly and keeps
     native size.
   - Evidence: `slot2-hit-marker-9`.
   - Operator rejected the resulting large red wedge.

4. **Underground comparison**
   - Underground uses the same native packet replay and single-texture
     composition.
   - Its saved `hud-left.png` also shows the native red packet over the upper
     compass and explicitly has `"headset_acceptance": false`.
   - It is not a trustworthy visual reference for fixing this game.

## Verification Already Run

The following pass, but do not confuse them with visual acceptance:

```powershell
& 'C:\Users\titan\.local\share\retcomm\toolchains\cmake-clang-v1\latest\bin\clang.exe' `
  -std=c11 -Wall -Wextra -Werror -Ivr -Ipsxrecomp/runtime/include `
  vr/test_native_hud.c vr/moh_vr_hud.c -o "$env:TEMP\moh-test-native-hud.exe"
& "$env:TEMP\moh-test-native-hud.exe"

python -m unittest discover -s vr/tests -p "test_*.py"
cmake --build build-release --target psx-runtime --parallel 2
```

Slot 02 under-fire run `slot2-hit-marker-9` completed with:

- 42 completed stereo pairs.
- 11 successful native wrist-marker uploads.
- 24 screen-space damage suppressions.
- Zero native-surface submissions.
- Zero XR begin/view failures.
- Zero wrist-surface failures.

These counters prove the routing works, not that the resulting artwork is
correct.

## Hard Constraints

- Do not alter the gameplay flat-frame refusal or mission-end frontend gating
  unless a new regression directly breaks it.
- Preserve the sniper rifle ID `5` held-grip zoom and normal movement.
- Keep exactly one damage marker: left wrist only.
- Keep the single left-wrist texture composition. Do not add another OpenXR
  surface or a tilted marker plane.
- Preserve the required layer order:
  1. Compass/background.
  2. Native red damage marker.
  3. Solid health ring.
- Suppress the screen-space marker only after the wrist upload succeeds.
- Preserve the native screen marker as fallback if tracking is stale, the pose
  is invalid, or the surface upload fails.
- Do not modify the operator's saves or preferences.

## Recommended Investigation

Do not continue changing scale/offset by eye. Establish the intended native
reference first:

1. Capture the same Slot 02 damage pulse in flat/native 512x240 output and save
   the unmodified health/compass HUD frame. Determine exactly how the red
   triangle is meant to relate to the compass: size, origin, opacity, and
   whether only a fragment is normally visible.
2. Capture the left HUD texture immediately before and after damage composition
   from the current VR path. Compare the actual decoded marker rectangle with
   the captured native frame.
3. Determine whether the packet is a full marker or only one contribution to a
   larger native effect. Trace the producer around `0x80060AFC`, the compass
   node, and the health-ring packets instead of assuming the five-word polygon
   is the complete art.
4. Check whether the red packet is already present in the normal HUD matte. If
   so, fix that path instead of compositing a second copy.
5. Only after finding the reference geometry, implement one deterministic
   composition. Avoid inferred matte bounds and avoid pixel-heuristic scaling.

## Acceptance

The operator must confirm in the headset that the left wrist shows one native
red damage marker, correctly sized and positioned on the compass face, with no
clipping or overflow, and with the compass below it and the health ring above
it. Also verify that Slot 01 still refuses the gameplay flat frame and Slot 04
still reaches the mission-end menu.
