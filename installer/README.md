# Alpha 2 installer source

For installation, use the [installer ZIP](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.2/Black-Mesa-VR-macOS-Alpha-2-Installer.zip) and [player guide](../native-macos/README.md).

To reproduce the archive, download the [original Alpha 2 source kit](https://github.com/armax9/black-mesa-vr-macos/releases/download/macos-v0.1.0-alpha.2/Black-Mesa-VR-Native-macOS-v0.1.0-alpha.2.zip) and run the following from this directory.

```sh
python3 make_zip.py /path/to/Black-Mesa-VR-Native-macOS-v0.1.0-alpha.2.zip
```

The packager verifies the published SHA-256 and embeds that kit under `files/source.zip`. Only the two Finder commands, three helpers and the unchanged source kit enter the ZIP. Compiled libraries and game assets stay local.

The installer builds one runtime in a temporary directory, signs the OpenXR libraries locally, verifies arm64 binaries and registers a separate Steam Play tool under `blackmesa_vr_native`. It leaves Steam’s compatibility selection to the player. On launch, Steam supplies the library path. The launcher links game content and saves to the private runtime and reads VR preferences from `~/Library/Application Support/Black Mesa VR/`.
