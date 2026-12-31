# Install Black Mesa VR on macOS

You need an Apple Silicon Mac, [Black Mesa on Steam](https://store.steampowered.com/app/362890/), [NotProton](https://github.com/NotProtonNot/NotProton) for Steam Play and [MoltenVR](https://github.com/MoltenVR/MoltenVR-Preview). Before installing, set up [Homebrew](https://brew.sh/) and [Xcode](https://developer.apple.com/xcode/) or the Xcode Command Line Tools. Use an internet connection and back up your saves. No separate installation of the flat macOS port is needed.

## First launch

1. [Download the Alpha 4 installer](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.4/Black-Mesa-VR-macOS-Alpha-4-Installer.zip) and unzip it. Keep the folder together.
2. Double-click **Install.command**. Leave the window open until it says **Installed**. The first build takes several minutes.
3. Restart Steam with NotProton. Open **Black Mesa → Properties → Compatibility**, enable **Force the use of a specific Steam Play compatibility tool** and select **Black Mesa VR (native macOS)**.
4. Install Black Mesa in Steam if needed. Connect your headset in MoltenVR and press **Play**.

The installer checks the included Alpha 4 source kit, downloads pinned revisions and builds everything locally. It uses Homebrew to install any missing build dependencies, including Python 3.12, CMake and Qt 5. Steam supplies the game data, including games installed on external drives.

## Optional campaigns

For Black Mesa Blue Shift, install Steam Workshop item 2424633574 and add **-game bshift** to the launch options. A local bshift folder with gameinfo.txt takes priority. Clear the launch option to return to the base game. The launcher path has been tested with sample folders. Full add-on gameplay still needs verification.

## Switching versions

- **Already using the manual kit?** Close Black Mesa and leave your old kit in place. Select the new VR tool in Steam. It runs separately from the original **Black Mesa (native macOS)** tool. Existing manual VR preferences are not imported.
- **Reinstall or update** by closing the game and opening the new `Install.command`. VR preferences stay in `~/Library/Application Support/Black Mesa VR/`. Saves and the game's own configuration use the Steam game folder.
- **Remove VR** by choosing your previous compatibility tool in Steam, quitting the game and opening `Uninstall.command`. It moves only this VR tool to Trash. It leaves Steam, the game, saves, VR settings and Homebrew packages in place.

## Troubleshooting

- **Only the flat tool appears** — quit Steam completely and restart it with NotProton. Check the last lines of `~/Library/Logs/Black Mesa VR/Install.log` if the VR tool is missing.
- **Play returns to Steam** — connect MoltenVR first. Check `~/Library/Logs/Black Mesa VR/Launch.log` and the latest game log in `~/Library/Logs/Black Mesa/`.
- **Rendering artifacts** — try `+mtl_fence_stage 0` in Steam launch options and restart the game.

When reporting an issue, include the map, headset, Mac chip, macOS version and whether you see it in the headset or the mirror. Remove personal paths and identifiers from logs.

## Credits and source

Based on [Black Mesa VR](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/tree/5a7f8cccf7689238b420a79429a3741ba399ec1b), [bms_osx](https://github.com/Yash-Singh1/bms_osx/tree/c9ab102ea0facacade9bb7ce25ca6848ccb86006) and the [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK). See [changelog](CHANGELOG.md), [notices](notices/), [controller license](vr-native/backend/quest_touch_plus/LICENSE) and [manual developer build](BUILD.md). Keep generated game libraries private.
