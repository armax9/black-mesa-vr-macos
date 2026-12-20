"""Opt-in Steam Play integration for the pinned bms_osx launcher."""
from pathlib import Path
import os, sys, shlex, hashlib, tempfile, subprocess

def require(test, text):
    if not test:
        raise SystemExit(text)

def change(tool, game, launcher, mode):
    run = tool / 'run'
    backup = tool / 'run.before-bmvr-native'
    require(not run.is_symlink() and run.is_file() and not backup.is_symlink(), 'Missing or unsupported Steam Play tool')
    current = run.read_bytes()
    base = backup.read_bytes() if backup.exists() else current
    require(hashlib.sha256(base).hexdigest() == '7c0d242acc81d0fdc0e2735bab0ead78744e19f1f6f4ad8e9c8e7fb5d9e3d809',
            'Unrecognized bms_osx Steam Play script. Use the direct launcher instead.')
    text = base.decode()
    begin = text.index('# The game')
    end = text.index('# The Windows launch')
    pos = text.index('echo "  $launcher"')
    block = ('if [ "$app" = 362890 ] && [ "$game" -ef ' + shlex.quote(str(game)) + ' ]; then\n'
             '  export BMVR_GAME="$game"\n'
             '  cd "$game" || exit 1\n'
             '  exec /bin/bash ' + shlex.quote(str(launcher)) + ' "$@"\nfi\n')
    modified = (text[:begin] + text[end:pos] + block + text[begin:end] + text[pos:]).encode()
    require(current in (base, modified), 'Launcher changed or different kit location. Refusing to overwrite.')
    if mode == 'enable':
        require(launcher.is_file(), 'Run setup.sh first.')
        subprocess.run(['/bin/bash', str(launcher), '--check'], check=True, env=dict(os.environ, BMVR_GAME=str(game)))
        if not backup.exists():
            with backup.open('xb') as f:
                f.write(base)
    output = modified if mode == 'enable' else base
    if current != output:
        with tempfile.TemporaryDirectory(dir=tool) as tmp:
            new = Path(tmp)/'run'
            new.write_bytes(output)
            new.chmod(run.stat().st_mode & 0o777)
            subprocess.run(['/bin/sh', '-n', str(new)], check=True)
            require(run.read_bytes() == current, 'Steam tool changed, aborting')
            os.replace(new, run)
    print('Steam Play VR enabled.' if mode == 'enable' else 'Original Steam Play launcher restored.')

if __name__ == '__main__':
    require(len(sys.argv)==2 and sys.argv[1] in ('enable','disable') and os.environ.get('BMVR_GAME'),
            'Export BMVR_GAME first. Then run python3.12 -I steam.py enable or disable.')
    change(Path.home()/'Library/Application Support/Steam/compatibilitytools.d/blackmesa_native',
           Path(os.environ['BMVR_GAME']).resolve(strict=True),
           Path(__file__).resolve().parent/'local-kit/start-native-vr.command',sys.argv[1])
