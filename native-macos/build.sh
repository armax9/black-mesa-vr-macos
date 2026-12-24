#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export DEVELOPER_DIR="${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}"
export PYTHONDONTWRITEBYTECODE=1
jobs="${JOBS:-6}"
case "${1:-}" in
 --prepare)
  shasum -c SHA256SUMS
  check_repo() {
   test "$(git -C "$1" rev-parse HEAD)" = "$2"
   test -z "$(git -C "$1" status --porcelain --untracked-files=normal)"
  }
  check_repo bms_osx c9ab102ea0facacade9bb7ce25ca6848ccb86006
  check_repo references/black-mesa-vr 28b0985b67160606c398cc81fd71d1fd41badd01
  check_repo references/OpenXR-SDK 24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8
  test "$(git -C bms_osx/lib rev-parse HEAD)" = 86a66ee92d9fda0a09f54a435e850faa7ab5d0fa
  for patch in "$PWD"/patches/0[1-4]-*.patch; do
    git -C references/black-mesa-vr apply --check "$patch"
  done
  git -C bms_osx apply --check "$PWD"/patches/05-engine-macos.patch
  git -C references/black-mesa-vr apply "$PWD"/patches/0[1-4]-*.patch
  git -C bms_osx apply "$PWD"/patches/05-engine-macos.patch
  exit ;;
 --bridge-only|--all) ;;
 *) echo 'Use --prepare once, then --bridge-only or --all.' >&2; exit 2 ;;
esac
test "$(uname -m)" = arm64
cmake -S references/OpenXR-SDK -B vr-native/openxr-build -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_BUILD_TYPE=Release -DDYNAMIC_LOADER=ON -DBUILD_LOADER=ON
cmake --build vr-native/openxr-build --target openxr_loader -j "$jobs"
cmake -S references/black-mesa-vr/platform/macos -B vr-native/input-build -DCMAKE_BUILD_TYPE=Release
cmake --build vr-native/input-build -j "$jobs"
ctest --test-dir vr-native/input-build --output-on-failure
cmake -S vr-native/backend -B vr-native/port-build -DBMVR_UPSTREAM_INPUT=ON -DCMAKE_BUILD_TYPE=Release
cmake --build vr-native/port-build --target bmvr_native_openxr -j "$jobs"
if [[ "$1" == --all ]]; then
 flags=()
 if [[ -n "${BMVR_STEAM_API:-}" ]]; then
  [[ "$BMVR_STEAM_API" == /* && -f "$BMVR_STEAM_API" ]] || exit 2
  flags+=("--bms-steam-api=$BMVR_STEAM_API")
 fi
 (cd bms_osx && python3.12 ./waf configure -T release --prefix='' --build-games=bms ${flags[@]+"${flags[@]}"} && python3.12 ./waf build -j "$jobs")
fi
