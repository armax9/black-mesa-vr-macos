# Black Mesa VR for Apple Silicon

This alpha kit contains five source patches, a native OpenXR bridge, build tools and the local installer. Game assets, SDK binaries, personal settings and compiled libraries are excluded. Use a purchased Steam copy and follow each upstream project's terms. Keep the generated local kit private.

The engine patch incorporates [Cordo52’s macOS changes](https://github.com/Yash-Singh1/bms_osx/pull/1) at `373d805a972c432f9c03177e9be6d837310f6c79`. These changes are already in patch 05.

## Prerequisites

Use Apple Silicon macOS with full Xcode, Git, CMake, Python 3.12 and the dependencies listed by [bms_osx](https://github.com/Yash-Singh1/bms_osx). Install SDL2, SDL2_mixer, FreeType, fontconfig, curl, OpenSSL 3, libogg, libvorbis, libpng and Qt 5. For the flat installation, check out c9ab102ea0facacade9bb7ce25ca6848ccb86006 in a separate bms_osx clone, update its submodules and follow the upstream build and Steam Play instructions before adding VR. You need MoltenVR as the OpenXR runtime for gameplay.

The automatic setup uses the Steam library from your clean native installation if available. The manual engine build normally downloads a Steamworks redistributable. To build offline after cloning, export `BMVR_STEAM_API` with the absolute path to a compatible arm64 libsteam_api.dylib before running `--all`.

## Prepare a fresh checkout

Unzip into an empty working directory. Run these commands there. Leave existing working trees alone.

```bash
git clone https://github.com/Yash-Singh1/bms_osx.git bms_osx
git -C bms_osx checkout --detach c9ab102ea0facacade9bb7ce25ca6848ccb86006
git -C bms_osx submodule update --init --recursive
git clone https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr.git references/black-mesa-vr
git -C references/black-mesa-vr checkout --detach 28b0985b67160606c398cc81fd71d1fd41badd01
git clone https://github.com/KhronosGroup/OpenXR-SDK.git references/OpenXR-SDK
git -C references/OpenXR-SDK checkout --detach 24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8
bash build.sh --prepare
bash build.sh --all
```

The lib submodule should be at 86a66ee92d9fda0a09f54a435e850faa7ab5d0fa. Prepare checks the archive hashes, repository revisions and uncommitted changes before applying patches. Run it once. Use `bash build.sh --bridge-only` for the loader, controller replay and native bridge alone. Packaging requires the full build.

## Create and run a local kit

Set CLEAN_BMS to the root containing bin and bms of a clean native flat install. Set BMVR_GAME to the root of your playable native game. Keep an untouched copy for recovery. Close the game first.

```bash
export CLEAN_BMS="/path/to/clean/native/Black Mesa"
export BMVR_GAME="/path/to/playable/Black Mesa"
python3.12 -I package.py "$CLEAN_BMS" "$PWD/local-kit"
bash local-kit/start-native-vr.command --check
```

The output path must be new. Packaging works on copies and signs them locally. Check mode verifies the installation without starting the game. Keep BMVR_GAME exported in each terminal session.

```bash
bash local-kit/start-native-vr.command
```

The launcher installs VR libraries and starts the game. Use `--author-defaults` for a separate author profile, `--flat` for flat mode or `--restore` for one-step recovery. Keep the kit and backup folders together. The automated checks cover selected behavior. Gameplay, timing and full campaign compatibility still need hardware testing.

### Optional queued rendering on macOS

Use `bash local-kit/start-native-vr.command -bmvr_multicore` to test the Source material queue. The switch applies to this session only. It leaves the saved value of `mat_queue_mode` unchanged. The console reports `MulticoreMode active (queued eye copy)` when the game schedules its first queued submission. Omit the switch to return to synchronous rendering. The performance impact depends on the scene. The headset still needs a live comfort check.

### Metal compatibility

The VR launcher sets `+mtl_fence_stage 1` unless you pass an explicit `+mtl_fence_stage` or `+mtl_fence` option. Use `bash local-kit/start-native-vr.command +mtl_fence_stage 0` to test the original setting. Flat mode is unchanged.
