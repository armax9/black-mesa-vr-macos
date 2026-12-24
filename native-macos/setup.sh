#!/bin/bash
# Prepare a local build. Never modify Steam or the playable game.
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
[[ $(uname -m) == arm64 ]] || { echo "Use a native Apple Silicon shell."; exit 1; }
for tool in git cmake python3.12 shasum; do command -v "$tool" >/dev/null || { echo "Missing $tool"; exit 1; }; done
xcrun --find clang >/dev/null
flat="${1:-$HOME/Library/Application Support/Steam/compatibilitytools.d/blackmesa_native/game}"
[[ -x "$flat/bms_osx" && -x "$flat/bms_mac.sh" && -f "$flat/bms/bin/client.dylib" ]] || {
 echo 'Install and run the native flat bms_osx port first. See BUILD.md.' >&2; exit 1; }
for target in bms_osx references local-kit; do
 if [[ -e "$target" || -L "$target" ]]; then echo "Use a fresh extraction. Found $target." >&2; exit 1; fi
done
shasum -c SHA256SUMS >/dev/null
fetch() {
 git init -q "$1"
 git -C "$1" remote add origin "https://github.com/$2.git"
 git -C "$1" fetch --no-tags --depth=1 origin "$3"
 git -C "$1" checkout --quiet --detach "$3"
}
fetch bms_osx Yash-Singh1/bms_osx c9ab102ea0facacade9bb7ce25ca6848ccb86006
git -C bms_osx submodule update --init --recursive
fetch references/black-mesa-vr Hochgeschwindigkeitsrennfahrer/black-mesa-vr 28b0985b67160606c398cc81fd71d1fd41badd01
fetch references/OpenXR-SDK KhronosGroup/OpenXR-SDK 24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8
bash build.sh --prepare
if [[ -z "${BMVR_STEAM_API:-}" && -f "$flat/bin/libsteam_api.dylib" ]]; then
 export BMVR_STEAM_API="$(cd "$flat/bin" && pwd -P)/libsteam_api.dylib"
fi
bash build.sh --all
python3.12 -I package.py "$flat" "$PWD/local-kit"
echo 'Local kit ready. Follow README.md to launch or integrate with Steam.'
