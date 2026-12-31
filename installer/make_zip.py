"""Package the reviewed Alpha 4 source kit and the Finder launchers."""
from pathlib import Path
import hashlib
import stat
import sys
import zipfile

root = Path(__file__).resolve().parent
kit = Path(sys.argv[1]).resolve()
if hashlib.sha256(kit.read_bytes()).hexdigest() != '9585584be34a20f568e9b4816a9b671d733ad0d2fd83f4ee6def3bca5277b4e8':
    raise SystemExit('Use the original Native Alpha 4 release ZIP.')
out = kit.parent/'Black-Mesa-VR-macOS-Alpha-4-Installer.zip'
with zipfile.ZipFile(out, 'w') as archive:
    for name in ('Install.command', 'Uninstall.command', 'files/install.py', 'files/run',
                 'files/play.py', 'files/source.zip'):
        source = kit if name == 'files/source.zip' else root/name
        info = zipfile.ZipInfo('Black Mesa VR Alpha 4/'+name)
        info.create_system = 3
        mode = 0o755 if name.endswith('.command') or name == 'files/run' else 0o644
        info.external_attr = (stat.S_IFREG | mode) << 16
        archive.writestr(info, source.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(out) as archive:
    assert archive.testzip() is None
digest = hashlib.sha256(out.read_bytes()).hexdigest()
out.with_suffix('.zip.sha256').write_text(f'{digest}  {out.name}\n')
print(digest, out.name)
