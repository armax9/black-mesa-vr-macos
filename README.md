# Black Mesa VR for macOS

Play Black Mesa in VR on Apple Silicon. Your Mac renders both eyes with Metal and streams the game to your headset through OpenXR and MoltenVR. The development setup pairs an M3 Max with a Quest 3. Alpha 3 has passed automated checks with simulated tracking. Headset feedback is welcome.

**[Download the Alpha 3 installer for Mac](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.3/Black-Mesa-VR-macOS-Alpha-3-Installer.zip)** · [Release notes](https://github.com/armax9/black-mesa-vr-macos/releases/tag/macos-v0.1.0-alpha.3) · [Setup and troubleshooting](https://github.com/armax9/black-mesa-vr-macos/blob/macos-native/native-macos/README.md)

## Play through Steam

You need an Apple Silicon Mac, [Black Mesa on Steam](https://store.steampowered.com/app/362890/), [NotProton](https://github.com/NotProtonNot/NotProton) for Steam Play and [MoltenVR](https://github.com/MoltenVR/MoltenVR-Preview). Before installing, set up [Homebrew](https://brew.sh/) and [Xcode](https://developer.apple.com/xcode/) or the Xcode Command Line Tools.

1. [Download the Alpha 3 installer](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.3/Black-Mesa-VR-macOS-Alpha-3-Installer.zip) and unzip it. Keep the folder together.
2. Double-click **Install.command**. Leave the window open until it says **Installed**. The first build takes several minutes.
3. Restart Steam with NotProton. Open **Black Mesa → Properties → Compatibility**, enable **Force the use of a specific Steam Play compatibility tool** and select **Black Mesa VR (native macOS)**.
4. Install Black Mesa in Steam if needed. Connect your headset in MoltenVR and press **Play**.

The installer uses Homebrew for missing dependencies and builds the native engine and VR mod together on your Mac. You only need to choose the Steam tool once. Back up your saves before trying the alpha.

## In the headset

- Aim, reload and swing the crowbar with tracked controllers. Check health and ammo on your wrists.
- Grab supplies with the trigger and bring health kits to your chest. Carry an object in each hand, turn valves and climb ladders.
- Navigate menus with the stick. Press A to confirm and B to go back.
- Keep looking around while the next map loads on a dark background.

## About the port

This unofficial port combines [Black Mesa VR](https://github.com/Hochgeschwindigkeitsrennfahrer/black-mesa-vr) with [Yash-Singh1’s bms_osx](https://github.com/Yash-Singh1/bms_osx). The [macos-native branch](https://github.com/armax9/black-mesa-vr-macos/tree/macos-native) contains the [native patches and OpenXR bridge](https://github.com/armax9/black-mesa-vr-macos/tree/macos-native/native-macos) and [installer](https://github.com/armax9/black-mesa-vr-macos/tree/macos-native/installer). Full campaign testing is still in progress.
