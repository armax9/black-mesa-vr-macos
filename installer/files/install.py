"""One local build. The only Steam change is a separate compatibility tool."""
import fcntl
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
DIGEST = '4de9a46a55a5410d99a94ea71791fb875c84b2b8eae9dfed7fb640fe96059e11'
TOOL = 'blackmesa_vr_native'
DISPLAY = 'Black Mesa VR (native macOS)'
MARK = '.bmvr-owner'
OWNER = 'armax9/black-mesa-vr-macos/steam-v1'
ROOT = Path.home()/'Library/Application Support'
DEST = ROOT/'Steam/compatibilitytools.d'/TOOL
SOURCES = (
    ('bms_osx', 'Yash-Singh1/bms_osx', 'c9ab102ea0facacade9bb7ce25ca6848ccb86006'),
    ('references/black-mesa-vr', 'Hochgeschwindigkeitsrennfahrer/black-mesa-vr', '28b0985b67160606c398cc81fd71d1fd41badd01'),
    ('references/OpenXR-SDK', 'KhronosGroup/OpenXR-SDK', '24a1f2b92d212501a2b1b8d30ffd53abf55fcfa8'),
)


def run(cwd, *args):
    sp.run(args, cwd=cwd, check=True)


def extract(work):
    archive = HERE/'source.zip'
    if hashlib.sha256(archive.read_bytes()).hexdigest() != DIGEST:
        raise SystemExit('Damaged source kit. Download the installer again.')
    with zipfile.ZipFile(archive) as kit:
        kit.extractall(work)
    return work/'Black-Mesa-VR-Native-macOS'


def build(kit):
    for folder, repo, commit in SOURCES:
        run(kit, 'git', 'init', '-q', folder)
        run(kit/folder, 'git', 'remote', 'add', 'origin', 'https://github.com/'+repo+'.git')
        run(kit/folder, 'git', 'fetch', '--depth=1', '--no-tags', 'origin', commit)
        run(kit/folder, 'git', 'checkout', '-q', '--detach', commit)
    run(kit/'bms_osx', 'git', 'submodule', 'update', '--init', '--recursive')
    run(kit, '/bin/bash', 'build.sh', '--prepare')
    print('[3/4] Building the game and VR support. This takes several minutes.')
    run(kit, '/bin/bash', 'build.sh', '--all')


def stage(kit):
    target = kit/'staged'
    if target.exists() or target.is_symlink():
        raise SystemExit('Expected an empty staging directory.')
    run(kit/'bms_osx', sys.executable, './waf', 'install', '-j', '6', '--destdir='+str(target))
    return target


def finish(kit, target):
    game = target/'game'
    for folder, library in [('port-build', 'libbmvr_native_openxr.dylib'),
                            ('openxr-build/src/loader', 'libopenxr_loader.dylib')]:
        out = game/'bin'/library
        shutil.copy2(kit/'vr-native'/folder/library, out)
        # CMake may record an absolute path into the temporary build.
        commands = sp.check_output(['otool', '-l', out], text=True)
        paths = re.findall(r'cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset', commands)
        for path in paths:
            if path.startswith('/'):
                run(game, 'install_name_tool', '-delete_rpath', path, out)
        if '@loader_path' not in paths:
            run(game, 'install_name_tool', '-add_rpath', '@loader_path', out)
        run(game, 'codesign', '--force', '--sign', '-', out)
    for name in ('bms_osx', 'bin/sourcevr.dylib', 'bin/libbmvr_native_openxr.dylib',
                 'bin/libopenxr_loader.dylib', 'bin/libtometal.dylib', 'bin/shaderapimetal.dylib',
                 'bms/bin/client.dylib', 'bms/bin/server.dylib'):
        run(game, 'lipo', '-verify_arch', 'arm64', game/name)
        run(game, 'codesign', '--verify', '--strict', game/name)
    vdf = target/'compatibilitytool.vdf'
    data = vdf.read_text()
    if data.count('"blackmesa_native"') != 1 or data.count('"Black Mesa (native macOS)"') != 1:
        raise SystemExit('Unexpected upstream Steam descriptor.')
    vdf.write_text(data.replace('"blackmesa_native"', '"'+TOOL+'"').replace('Black Mesa (native macOS)', DISPLAY))
    if not os.access(game/'bms_mac.sh', os.X_OK) or not (target/'toolmanifest.vdf').is_file():
        raise SystemExit('The Steam launcher was not built.')
    for file in ('run', 'play.py'):
        shutil.copyfile(HERE/file, target/file)
    (target/'run').chmod(0o755)
    (target/MARK).write_text(OWNER)


def owned(dest):
    mark = dest/MARK
    if dest.is_symlink() or mark.is_symlink() or not mark.is_file() or mark.read_text() != OWNER:
        raise SystemExit('Refusing to replace an unknown installation at '+str(dest))


def publish(target, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    owned(target)
    with tempfile.TemporaryDirectory(dir=dest.parent, prefix='.bmvr-') as name:
        new, old = Path(name)/'new', Path(name)/'old'
        shutil.copytree(target, new, symlinks=True)
        if os.path.lexists(dest):
            owned(dest)
            dest.rename(old)
        try:
            new.rename(dest)
        except BaseException:
            if old.exists():
                old.rename(dest)
            raise


def uninstall(dest, trash):
    if not os.path.lexists(dest):
        print('The VR Steam tool is not installed.')
        return
    owned(dest)
    trash.mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix='Black Mesa VR - ', dir=trash))
    dest.rename(folder/dest.name)
    print('VR tool moved to Trash. Saves and VR settings were kept. Restart Steam.')


def main():
    profile = ROOT/'Black Mesa VR'
    profile.mkdir(parents=True, exist_ok=True)
    with (profile/'.setup.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        if sp.run(['/usr/bin/pgrep', '-x', 'bms_osx'], stdout=sp.DEVNULL).returncode == 0:
            raise SystemExit('Quit Black Mesa first, then try again.')
        if sys.argv[1:] == ['--uninstall']:
            uninstall(DEST, Path.home()/'.Trash')
            return
        if os.path.lexists(DEST):
            owned(DEST)
        print('[2/4] Checking Alpha 2 and downloading pinned sources...')
        with tempfile.TemporaryDirectory(prefix='bmvr-', dir='/private/tmp') as tmp:
            kit = extract(Path(tmp))
            build(kit)
            print('[4/4] Preparing the Steam Play tool...')
            target = stage(kit)
            finish(kit, target)
            publish(target, DEST)
        print('Installed. Restart Steam with NotProton.')
        print('Black Mesa > Properties > Compatibility > Force a tool > '+DISPLAY)
        print('Install the Steam game if needed, connect MoltenVR, then press Play.')


if __name__ == '__main__':
    main()
