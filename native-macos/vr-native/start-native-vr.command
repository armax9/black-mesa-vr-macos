#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
game="${BMVR_GAME:?Set BMVR_GAME to the installed Black Mesa folder}"
export LC_NUMERIC=C
mode=runtime
case "${1:-}" in
 --check) mode=check ;;
 --restore) mode=restore ;;
 --flat) mode=flat-runtime ;;
esac
if [[ "$mode" != runtime ]]; then
 exec /usr/bin/python3 -I "$root/native_install.py" "$game" "$mode"
fi
# Capture only when explicitly selected. Never write back to a Windows profile.
if [[ "${1:-}" == "--hand-editor" ]]; then
 shift
 export BMVR_FRAME_EXPORT_DIR="$root"
else
 unset BMVR_FRAME_EXPORT_DIR
fi
# Keep the author's presets separate from existing bindings and video defaults.
unset BMVR_AUTHOR_DEFAULTS
if [[ "${1:-}" == "--author-defaults" ]]; then
 shift
 unset BMVR_WINDOWS_CONFIG
 export BMVR_AUTHOR_DEFAULTS="stable-26768221.9"
 export BMVR_NATIVE_SETTINGS="$root/author-settings.cfg"
 export BMVR_NATIVE_BINDS="$root/author-bindings.cfg"
 export BMVR_HAND_PROFILE="$root/author-hand-poses.txt"
elif [[ "${1:-}" == "--windows-profile" ]]; then
 shift
 export BMVR_WINDOWS_CONFIG="${BMVR_WINDOWS_CONFIG:-$game/VR/config.txt}"
 if [[ ! -f "$BMVR_WINDOWS_CONFIG" || ! -r "$BMVR_WINDOWS_CONFIG" ]]; then
  echo "No readable Windows profile at $BMVR_WINDOWS_CONFIG"; exit 1
 fi
 export BMVR_NATIVE_SETTINGS="$root/windows-settings.cfg"
 export BMVR_NATIVE_BINDS="$root/windows-bindings.cfg"
 if [[ "$BMVR_NATIVE_SETTINGS" -ef "$BMVR_WINDOWS_CONFIG" || "$BMVR_NATIVE_BINDS" -ef "$BMVR_WINDOWS_CONFIG" ]]; then
  echo "Input and output profiles must be distinct"; exit 1
 fi
else
 unset BMVR_WINDOWS_CONFIG
 export BMVR_NATIVE_SETTINGS="$root/native-settings.cfg"
 export BMVR_NATIVE_BINDS="$root/native-bindings.cfg"
fi
/usr/bin/python3 -I "$root/native_install.py" "$game" runtime
export XR_RUNTIME_JSON="$HOME/Library/Application Support/MoltenVR/bin/moltenvr_openxr.json"
export BMVR_HAND_PROFILE="${BMVR_HAND_PROFILE:-$root/hand_poses.txt}"
export BMVR_CAPTURE_PATH="$root/captures"
export BMVR_BASE_ASSETS="$game/bms"
export SteamAppId=362890
# Only the VR Metal renderer uses this default. Keep the texture fences,
# but let vertex processing overlap the previous pass. Honour explicit overrides.
use_fragment_wait=1
for arg in "$@"; do
 if [[ "$arg" == "+mtl_fence_stage" || "$arg" == "+mtl_fence" ]]; then
  use_fragment_wait=0
  break
 fi
done
if [[ "$use_fragment_wait" == 1 ]]; then
 set -- +mtl_fence_stage 1 "$@"
fi
exec "$game/bms_mac.sh" -metal -vr -novid -windowed -w 1600 -h 900 -condebug +vr_first_person_uses_world_model 0 +r_drawviewmodel 1 +vr_render_hud_in_world 1 "$@"
