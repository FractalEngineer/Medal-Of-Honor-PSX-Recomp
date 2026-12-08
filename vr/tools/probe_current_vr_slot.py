"""Run an isolated null-HMD save probe against the current Medal of Honor build."""

from __future__ import annotations

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "vr"))

from capture_stereo import command
from check_movement import wait_frames
from headless_steamvr import Compositor
from weapon_state import resume_if_paused


def game_pid() -> int:
    result = subprocess.run(
        [
            "powershell",
            "-NoProfile",
            "-Command",
            "Get-CimInstance Win32_Process "
            "-Filter \"Name='Medal_of_Honor__Recompiled.exe'\" | "
            "Where-Object { $_.ExecutablePath -like '*verify-current*' } | "
            "Sort-Object CreationDate -Descending | "
            "Select-Object -First 1 -ExpandProperty ProcessId",
        ],
        capture_output=True,
        text=True,
        creationflags=subprocess.CREATE_NO_WINDOW,
        check=True,
    )
    values = result.stdout.split()
    if len(values) != 1:
        raise RuntimeError(f"Expected one isolated game process: {result.stdout!r}")
    return int(values[0])


def wait_for_debug(process: subprocess.Popen[bytes]) -> None:
    deadline = time.monotonic() + 70
    while time.monotonic() < deadline:
        if process.poll() is not None:
            raise RuntimeError(f"VR launcher exited early: {process.returncode}")
        try:
            command("frame")
            return
        except (ConnectionError, OSError):
            time.sleep(0.2)
    raise TimeoutError("debug server did not become ready")


def counters() -> dict[str, int]:
    return {
        row["name"]: row["count"]
        for row in command("mod_counters")["counters"]
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--slot", type=int, required=True)
    parser.add_argument("--seconds", type=int, default=60)
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=Path("analysis/builds/verify-current"),
    )
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    out_rel = out.relative_to(ROOT)
    saves = out / "saves/openbios"
    saves.mkdir(parents=True)
    source = ROOT / "saves/openbios"
    for path in sorted(source.glob("*.pst")) + sorted(source.glob("*.thumb")):
        shutil.copyfile(path, saves / path.name)

    launcher_log = (out / "launcher.stdout.log").open("w")
    launcher_err = (out / "launcher.stderr.log").open("w")
    launch = [
        "powershell",
        "-NoProfile",
        "-ExecutionPolicy",
        "Bypass",
        "-File",
        str(ROOT / "vr/run_vr.ps1"),
        "-Headless",
        "-Slot",
        str(args.slot),
        "-Seconds",
        str(args.seconds + 45),
        "-BuildDirectory",
        str(args.build_dir),
        "-MemcardDirectory",
        str(out_rel / "saves"),
        "-LogDirectory",
        str(out_rel / "runtime"),
        "-WristHud",
        "-WristHudReplace",
        "-WeaponPoseDiagnostic",
        "-NoLaser",
        "-InternalResolution",
        "native",
    ]
    process = subprocess.Popen(
        launch,
        cwd=ROOT,
        stdout=launcher_log,
        stderr=launcher_err,
        creationflags=subprocess.CREATE_NO_WINDOW,
    )
    receipt: dict[str, object] = {
        "schema": 1,
        "slot": args.slot,
        "headset_acceptance": False,
        "complete": False,
    }
    try:
        wait_for_debug(process)
        pid = game_pid()
        receipt["pid"] = pid
        wait_frames(60)
        receipt["resume"] = resume_if_paused(command, wait_frames)
        wait_frames(30)
        for hand, x in (("left", -180), ("right", 180)):
            command(
                "openxr_hands_override",
                hand=hand,
                pose="grip",
                active=1,
                focused=1,
                flags=15,
                px_mm=x,
                py_mm=-180,
                pz_mm=-450,
                qz=707107 if hand == "left" else -707107,
                qw=707107,
            )
        wait_frames(8)
        receipt["start"] = {
            "counters": counters(),
            "openxr": command("openxr_stats"),
            "stereo": command("stereo_stats"),
        }
        compositor = Compositor(
            Path("C:/Program Files (x86)/Steam/steamapps/common/SteamVR")
        )
        try:
            deadline = time.monotonic() + args.seconds
            damage_before = receipt["start"]["counters"].get(
                "mohu.vr.hud.damage_screen_suppressed", 0
            )
            layer = receipt["start"]["openxr"].get("submitted_layer")
            while time.monotonic() < deadline:
                current = counters()
                xr = command("openxr_stats")
                if current.get("mohu.vr.hud.damage_screen_suppressed", 0) > damage_before:
                    dump = out / "damage-eyes"
                    dump.mkdir(exist_ok=True)
                    command("stereo_dump", path=dump.as_posix(), count=24)
                    receipt["damage_capture"] = compositor.capture(
                        out / "damage-compositor", pid, require_projection=True
                    )
                    receipt["damage_counters"] = current
                    receipt["damage_xr"] = xr
                    break
                if xr.get("submitted_layer") != layer:
                    receipt["layer_change"] = {
                        "from": layer,
                        "to": xr.get("submitted_layer"),
                        "xr": xr,
                        "counters": current,
                    }
                    compositor.capture(
                        out / "layer-change", pid, require_projection=False
                    )
                    layer = xr.get("submitted_layer")
                time.sleep(0.02)
        finally:
            compositor.close()
        receipt["end"] = {
            "counters": counters(),
            "openxr": command("openxr_stats"),
            "stereo": command("stereo_stats"),
            "render_pass": command("render_pass_stats"),
        }
        receipt["complete"] = True
    finally:
        try:
            command("quit")
        except (ConnectionError, OSError, RuntimeError):
            pass
        try:
            process.wait(timeout=45)
        except subprocess.TimeoutExpired:
            process.terminate()
            process.wait(timeout=15)
        launcher_log.close()
        launcher_err.close()
        (out / "receipt.json").write_text(
            json.dumps(receipt, indent=2) + "\n", encoding="utf-8"
        )
        print(json.dumps(receipt, indent=2))


if __name__ == "__main__":
    main()
