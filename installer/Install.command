#!/bin/bash
set -euo pipefail
if [[ "$(uname -m)" != arm64 ]]; then
    if [[ "$(sysctl -n sysctl.proc_translated 2>/dev/null || true)" == 1 ]]; then
        exec /usr/bin/arch -arm64 /bin/bash "$0" "$@"
    fi
    echo "This release needs an Apple Silicon Mac."
    exit 1
fi
cd "$(dirname "$0")"
export PATH="/opt/homebrew/opt/python@3.12/bin:/opt/homebrew/opt/cmake/bin:/opt/homebrew/bin:/opt/homebrew/sbin:/usr/bin:/bin:/usr/sbin:/sbin"
log="$HOME/Library/Logs/Black Mesa VR/Install.log"
mkdir -p "$(dirname "$log")"
echo "Black Mesa VR for macOS · Alpha 2"
echo "Installation log: $log"
install_vr() {
    echo "[1/4] Checking your Mac and installing missing build dependencies..."
    if [[ -d /Applications/Xcode.app/Contents/Developer ]]; then
        export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
    else
        export DEVELOPER_DIR="$(xcode-select -p 2>/dev/null || true)"
    fi
    if [[ -z "$DEVELOPER_DIR" ]] || ! xcrun --find clang >/dev/null || ! xcrun --show-sdk-path >/dev/null; then
        echo "Install Xcode or Apple's Command Line Tools first. Open Xcode once if prompted."
        exit 1
    fi
    if [[ ! -x /opt/homebrew/bin/brew ]]; then
        echo "Install Homebrew for Apple Silicon from https://brew.sh and try again."
        exit 1
    fi
    if [[ ! -f files/source.zip ]]; then
        echo "Extract the full Installer ZIP and open Install.command inside its folder."
        exit 1
    fi
    missing=()
    for package in python@3.12 cmake sdl2 sdl2_mixer freetype fontconfig curl openssl@3 libogg libvorbis libpng qt@5; do
        if [[ ! -d "/opt/homebrew/opt/$package" ]]; then missing+=("$package"); fi
    done
    if (( ${#missing[@]} )); then
        echo "Installing via Homebrew: ${missing[*]}"
        HOMEBREW_NO_INSTALL_CLEANUP=1 /opt/homebrew/bin/brew install "${missing[@]}"
    fi
    export GIT_TERMINAL_PROMPT=0 PYTHONDONTWRITEBYTECODE=1
    python3.12 -I -u files/install.py
}
trap 'echo "Installation stopped. See $log for details."' ERR
install_vr 2>&1 | tee "$log" | awk '/^\[ *[0-9]+\/[0-9]+\]/ && /Compiling/ {if (++n % 100 != 0) next} {print; fflush()}'
