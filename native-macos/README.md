# Black Mesa VR · Native macOS Alpha 2

Play the Steam edition of Black Mesa in VR on Apple Silicon. The game runs natively on the Mac, renders both eyes with Metal and sends frames to [MoltenVR](https://github.com/MoltenVR/MoltenVR-Preview) over OpenXR. Development hardware includes an M3 Max and a Quest 3.

This unofficial port combines [Black Mesa VR](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr/tree/28b0985b67160606c398cc81fd71d1fd41badd01) by Hochgeschwindigkeitsrennfahrer and contributors with [bms_osx](https://github.com/Yash-Singh1/bms_osx/tree/c9ab102ea0facacade9bb7ce25ca6848ccb86006) by Yash-Singh1 and contributors. The native bridge uses the [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK). Thanks to all three projects and the MoltenVR team.

**Source release · local build required.** Download the [Alpha 2 build kit](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.2/Black-Mesa-VR-Native-macOS-v0.1.0-alpha.2.zip). Game content and compiled engine libraries stay on your Mac. No CrossOver, Windows DLLs or SteamVR required. For the archived CrossOver source see [the main branch](https://github.com/armax9/black-mesa-vr-macos/tree/main).

## What you can try

- Stereo rendering, head tracking, tracked hands, motion aiming and wrist HUD.
- Weapon selection, reload interactions, melee and physical climbing.
- Navigate menus with the stick. Use A to confirm and B to go back.
- Carry objects in your off hand while keeping a weapon ready. The latest changes also help you step off a ladder at the top.

See the [Alpha 2 changelog](CHANGELOG.md) for dual-object carrying, the loading screen, the new upstream revision, performance measurements and known limits. Back up your saves before testing.

## Upgrading from Alpha 1

Close the game. If you enabled Steam integration, quit Steam and run `python3.12 -I steam.py disable` in the old kit with BMVR_GAME set. Switch back to flat mode from that kit using `bash local-kit/start-native-vr.command --flat`. Keep your old kit and saves. Extract Alpha 2 into a fresh folder and resume at step 3 below. Enable Steam integration from the new folder only after the direct launch works.

## First launch

1. Own [Black Mesa on Steam](https://store.steampowered.com/app/362890/). Install [NotProton](https://github.com/NotProtonNot/NotProton) and follow [the native port setup](https://github.com/Yash-Singh1/bms_osx/blob/c9ab102ea0facacade9bb7ce25ca6848ccb86006/README.md) using the pinned engine revision in [BUILD.md](BUILD.md). Launch the flat game once from Steam with the native tool, then quit the game. Keep an untouched copy of the native installation.
2. Install full Xcode, CMake, Git, Python 3.12 and the listed [build dependencies](BUILD.md). Set up MoltenVR and connect the headset.
3. Extract the build kit to a permanent, writable folder. In Terminal, change to the folder containing setup.sh. If using the repository, start in native-macos. Run the following once.

```bash
bash setup.sh
```

This downloads the pinned source revisions, applies five patches, builds locally and creates local-kit. By default it reads the clean flat libraries from the blackmesa_native Steam Play tool. For a different clean installation, run `bash setup.sh "/path/to/clean/native/Black Mesa"` instead. For individual steps or a failed build see [BUILD.md](BUILD.md).

4. In Steam, open **Manage → Browse local files**. Set BMVR_GAME to that actual game folder, including its full path. Keep Steam running. Run from the same directory as setup.sh.

```bash
export BMVR_GAME="/path/to/SteamLibrary/steamapps/common/Black Mesa"
bash local-kit/start-native-vr.command --check
bash local-kit/start-native-vr.command
```

A nonzero number of different libraries before the first switch is expected. The launcher backs up changed files, switches libraries and starts the game. In a new Terminal, set BMVR_GAME again. If tracking fails, check the MoltenVR session and the runtime manifest at `~/Library/Application Support/MoltenVR/bin/moltenvr_openxr.json`.

## Optional Steam Play button

After the direct launch works, close the game and quit Steam. With BMVR_GAME still set, run the following and restart Steam with NotProton.

```bash
python3.12 -I steam.py enable
```

Keep the local kit in place. This only handles the selected Black Mesa directory and the known native Steam Play script. An unknown script is left untouched. If the script differs, use the direct launcher.

## Return to flat mode

Close the game. If you enabled Steam integration, quit Steam and run the first command before moving the kit. The second command restores the packaged flat libraries. Then start Steam again.

```bash
python3.12 -I steam.py disable
bash local-kit/start-native-vr.command --flat
```

For a one-step rollback of the last library switch, use `bash local-kit/start-native-vr.command --restore` instead of `--flat`. Keep the .bmvr-native backup folder in the game directory until recovery is complete.

## Reporting problems

Include the map name, headset, Mac chip, macOS version, build number, steps to reproduce and whether the issue appears in the headset, desktop mirror or both. Remove personal paths and identifiers from logs. Please keep reports for this unofficial build separate from upstream issues.

See [upstream notices](notices/) and the [controller profile license](vr-native/backend/quest_touch_plus/LICENSE). The source projects retain their respective terms. Keep generated game libraries and game content private.
