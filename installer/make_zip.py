"""Package the reviewed Alpha 2 source kit and the Finder launchers."""
from pathlib import Path
import hashlib
import stat
import sys
import zipfile

root = Path(__file__).resolve().parent
kit = Path(sys.argv[1]).resolve()
if hashlib.sha256(kit.read_bytes()).hexdigest() != '4de9a46a55a5410d99a94ea71791fb875c84b2b8eae9dfed7fb640fe96059e11':
    raise SystemExit('Use the original Native Alpha 2 release ZIP.')
out = kit.parent/'Black-Mesa-VR-macOS-Alpha-2-Installer.zip'
with zipfile.ZipFile(out, 'w') as archive:
    for name in ('Install.command', 'Uninstall.command', 'files/install.py', 'files/run',
                 'files/play.py', 'files/source.zip'):
        source = kit if name == 'files/source.zip' else root/name
        info = zipfile.ZipInfo('Black Mesa VR Alpha 2/'+name)
        info.create_system = 3
        mode = 0o755 if name.endswith('.command') or name == 'files/run' else 0o644
        info.external_attr = (stat.S_IFREG | mode) << 16
        archive.writestr(info, source.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(out) as archive:
    assert archive.testzip() is None
digest = hashlib.sha256(out.read_bytes()).hexdigest()
out.with_suffix('.zip.sha256').write_text(f'{digest}  {out.name}\n')
print(digest, out.name)
