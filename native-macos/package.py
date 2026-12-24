"""Build a local runtime next to the source patches. Never modify the Steam copy."""
from pathlib import Path
import runpy,subprocess as sp,sys,shutil,tempfile,os
root=Path(__file__).resolve().parent
def run(*a):
 return sp.check_output(a,text=True)
def require(cond,msg):
 if not cond: raise ValueError(msg)
def deps(f):
 return [l.strip().split(' (compatibility')[0] for l in run('otool','-L',f).splitlines()[1:]]
def package(workspace,dst,flat,templates):
 api=runpy.run_path(str(templates/'native_install.py'))
 base=api['BASE']
 files=api['FILES']
 require(not dst.exists(),'Choose a new output directory')
 require(flat.is_dir() and (flat/'bin').is_dir(),'Pass the root of a clean flat bms_osx install')
 for name in base: require((flat/name).is_file() and not (flat/name).is_symlink(),'Missing flat library '+name)
 require(not any((flat/n).exists() for n in api['EXTRA']),'Use a flat runtime with no VR additions')
 with tempfile.TemporaryDirectory(dir=dst.parent) as tmp:
  pack=Path(tmp)/'bundle'
  vr=pack/'runtime/game'
  ordinary=pack/'flat-runtime/game'
  for name in base:
   src=flat/name
   out=ordinary/name
   out.parent.mkdir(parents=True,exist_ok=True)
   shutil.copy2(src,out)
   if sp.run(['codesign','--verify','--strict',out],capture_output=True).returncode:
    sp.run(['codesign','--force','--sign','-',out],check=True)
  for n in files:
   lib=vr/n
   lib.parent.mkdir(exist_ok=True,parents=True)
   if n==api['EXTRA'][0]: src=workspace/'vr-native/port-build'/lib.name
   elif n==api['EXTRA'][1]: src=workspace/'vr-native/openxr-build/src/loader'/lib.name
   else:src=workspace/'bms_osx/build/game'/n
   shutil.copy2(src,lib)
   require('arm64' in run('lipo','-archs',lib),'Missing arm64 slice')
   edits=[]
   for dep in deps(lib):
    if dep.startswith(('/System/','/usr/lib/','@')):continue
    require(dep.startswith(('/opt/homebrew/','/usr/local/')),dep)
    if '.framework/' in dep:
     s=dep.split('/');idx=next(i for i,v in enumerate(s) if v.endswith('.framework'))
     name='/'.join(s[idx:])
     check=flat/'bin/thirdparty/qt5/lib'/name
    else:
     name=Path(dep).name
     check=flat/'bin'/name
    require(check.is_file(),'Not bundled by this bms_osx install: '+name)
    edits+=['-change',dep,'@rpath/'+name]
   cmds=run('otool','-l',lib)
   for prefix in ('@executable_path/bin','@executable_path/bin/thirdparty/qt5/lib'):
    if 'path '+prefix+' (offset ' not in cmds:edits+=['-add_rpath',prefix]
   if edits:sp.run(['install_name_tool',*edits,lib],check=True)
   require(all(d.startswith(('/System/','/usr/lib/','@')) for d in deps(lib)),n)
   sp.run(['codesign','--force','--sign','-',lib],check=True)
  for name in ('native_install.py','start-native-vr.command'):
   shutil.copy2(templates/name,pack/name)
  (pack/'start-native-vr.command').chmod(0o755)
  api['manifest'](pack)
  api['published'](pack,'runtime');api['published'](pack,'flat-runtime')
  os.rename(pack,dst)
 print(f'PASS {len(files)} signed VR libraries, {len(base)} flat libraries, local paths and manifest')
if __name__=='__main__':
 if len(sys.argv)!=3:sys.exit('Usage: python3 package.py /path/to/clean/native/game /path/to/new/output')
 package(root,Path(sys.argv[2]).absolute(),Path(sys.argv[1]).resolve(),root/'vr-native')
