"""Transactional native library switcher for an existing bms_osx install."""
import contextlib
import fcntl
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
BASE = tuple('bin/'+name+'.dylib' for name in
             ('launcher','BlackMesaUI','stdshader_dx9','vphysics','sourcevr','engine','libtometal','shaderapimetal','datacache','materialsystem','filesystem_stdio','soundemittersystem')) + (
             'bms/bin/server.dylib','bms/bin/client.dylib')
EXTRA = ('bin/libbmvr_native_openxr.dylib','bin/libopenxr_loader.dylib')
FILES = BASE + EXTRA

def require(test, message):
    if not test:
        raise ValueError(message)

def sha(path):
    if path.is_symlink():
        raise ValueError('Refusing to replace a symlink: '+str(path))
    if not path.exists():
        return None
    require(path.is_file(),'Not a regular file: '+str(path))
    h=hashlib.sha256()
    with path.open('rb') as f:
        for buf in iter(lambda:f.read(1024*1024),b''):
            h.update(buf)
    return h.hexdigest()

def validate(table, names):
    require(isinstance(table,dict) and set(table)==set(names),'Unexpected list of libraries')
    require(all(isinstance(x,str) and len(x)==64 and all(y in '0123456789abcdef' for y in x)
                for x in table.values()),'Invalid library digest')
    return table

def save(path,data):
    with tempfile.NamedTemporaryFile('w',dir=path.parent,delete=False) as f:
        json.dump(data,f,indent=2,sort_keys=True)
        f.flush()
        os.fsync(f.fileno())
    os.replace(f.name,path)

def verify(src,table):
    for name,digest in table.items():
        p=src/name
        require(sha(p)==digest,'Library missing or changed: '+str(p))
        subprocess.run(['/usr/bin/codesign','--verify','--strict',str(p)],check=True)

def manifest(root):
    data={}
    for mode,names in [('runtime',FILES),('flat-runtime',BASE)]:
        src=root/mode/'game'
        data[mode]=validate({n:sha(src/n) for n in names},names)
        verify(src,data[mode])
    save(root/'runtime-manifest.json',data)

def published(root,mode):
    names=BASE if mode=='flat-runtime' else FILES
    data=json.loads((root/'runtime-manifest.json').read_text())
    table=validate(data[mode],names)
    src=root/mode/'game'
    verify(src,table)
    return src,table

def verify_idle(names):
    require(not any(Path(name.strip()).name=='bms_osx' for name in names.splitlines()),
            'Close Black Mesa before changing native libraries.')

def idle():
    verify_idle(subprocess.check_output(['/bin/ps','-axo','comm='],text=True,errors='replace'))

def preflight(game):
    for folder in ('bin','bms','bms/bin'):
        p=game/folder
        require(p.is_dir() and not p.is_symlink(),'Expected native directory: '+str(p))
    for file in ('bms_mac.sh','bms_osx'):
        p=game/file
        require(p.is_file() and os.access(p,os.X_OK),'Missing native launcher: '+str(p))

def readstate(work, key):
    state=json.loads((work/key).read_text())
    require(isinstance(state,dict),'Invalid backup record')
    loc=state['location']
    require(isinstance(loc,str) and loc.startswith('set-') and Path(loc).name==loc,'Bad backup name')
    folder=work/loc
    require(not folder.is_symlink() and folder.is_dir(),'Backup not found')
    for sub in ('old','new','undo'):
        for branch in ('','bin','bms','bms/bin'):
            require(not (folder/sub/branch).is_symlink(),'Unsafe backup directory')
    old,new=state['old'],state['new']
    require(isinstance(old,dict) and isinstance(new,dict),'Invalid backup tables')
    require(0<len(old)<=len(FILES) and set(old)==set(new) and set(old)<=set(FILES),'Unexpected backup entries')
    for table in (old,new):
        values={k:v for k,v in table.items() if v is not None}
        validate(values,values)
    for name in old:
        require(sha(folder/'old'/name)==old[name],'Damaged backup: '+name)
    return folder,old,new

def replace(game,source,name,digest):
    target=game/name
    if digest is None:
        if target.exists():
            target.unlink()
    else:
        require(sha(source/name)==digest,'Staged library changed: '+name)
        os.replace(source/name,target)

def copy(src,dst,name,digest):
    if digest is None:
        return
    p=dst/name
    p.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(src/name,p)
    require(sha(p)==digest,'Staging failed: '+name)

def rollback(game,work):
    folder,old,new=readstate(work,'pending.json')
    # Never touch an externally changed file after an interruption.
    for name in old:
        require(sha(game/name) in (old[name],new[name]),'External change during recovery: '+name)
    for name,digest in old.items():
        if sha(game/name)==digest:
            continue
        copy(folder/'old',folder/'undo',name,digest)
        replace(game,folder/'undo',name,digest)
    (work/'pending.json').unlink()
    retire(folder)

def retire(folder):
    # Keep unrelated files, even in an old transaction directory.
    for prefix in ('old','new','undo'):
        for n in FILES:
            p=folder/prefix/n
            if p.is_file() and not p.is_symlink():
                with contextlib.suppress(OSError):p.unlink()
        for sub in ('bms/bin','bms','bin',''):
            with contextlib.suppress(OSError):(folder/prefix/sub).rmdir()
    with contextlib.suppress(OSError):folder.rmdir()

def prepare(game,src,desired,work,commit=replace):
    prior=None
    if (work/'previous.json').exists():
        prior,_,_=readstate(work,'previous.json')
    current={name:sha(game/name) for name in desired}
    old={n:h for n,h in current.items() if desired[n]!=h}
    if not old:
        return 0
    new={name:desired[name] for name in old}
    folder=Path(tempfile.mkdtemp(prefix='set-',dir=work))
    try:
        for name in old:
            copy(game,folder/'old',name,old[name])
            copy(src,folder/'new',name,new[name])
        idle()
        require(all(sha(game/name)==h for name,h in current.items()),'Game changed during staging')
        save(work/'pending.json',{'location':folder.name,'old':old,'new':new})
        for name in old:
            commit(game,folder/'new',name,new[name])
        require(all(sha(game/name)==h for name,h in desired.items()),'Library verification failed')
        os.replace(work/'pending.json',work/'previous.json')
    except BaseException:
        if (work/'pending.json').exists():
            rollback(game,work)
        elif not (work/'previous.json').exists() or readstate(work,'previous.json')[0]!=folder:
            retire(folder)
        raise
    if prior and prior!=folder:
        retire(prior)
    return len(old)

def switch(game,mode,root=ROOT,commit=replace):
    require(mode in ('runtime','flat-runtime','restore','check'),'Unknown mode')
    preflight(game)
    work=game/'.bmvr-native'
    require(not work.is_symlink(),'Unsafe backup path')
    for entry in ('lock','previous.json','pending.json'):
        require(not (work/entry).is_symlink(),'Unsafe backup record')
    if mode=='check':
        src,desired=published(root,'runtime')
        require(not (work/'pending.json').exists(),'Recovery pending. Run the normal launcher with the game closed.')
        return sum(sha(game/n)!=v for n,v in desired.items())
    idle()
    work.mkdir(mode=0o700,exist_ok=True)
    with (work/'lock').open('a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        if (work/'pending.json').exists():
            rollback(game,work)
            if mode=='restore':
                return -1
        if mode=='restore':
            require((work/'previous.json').exists(),'No earlier switch recorded.')
            folder,desired,expected=readstate(work,'previous.json')
            require(all(sha(game/n)==h for n,h in expected.items()),'Game changed since the last switch. Restore cancelled.')
            src=folder/'old'
        else:
            src,desired=published(root,mode)
        return prepare(game,src,desired,work,commit)

if __name__=='__main__':
    try:
        if sys.argv[1:]==['--manifest']:
            manifest(ROOT)
        else:
            require(len(sys.argv)==3,'Usage: native_install.py GAME MODE')
            count=switch(Path(sys.argv[1]).resolve(),sys.argv[2])
            if sys.argv[2]=='check':
                print('VR kit verified. Different libraries:',count)
            elif sys.argv[2]!='runtime':
                print('Recovered interrupted installation.' if count<0 else 'Changed libraries: '+str(count))
    except (OSError,ValueError,TypeError,KeyError,subprocess.CalledProcessError) as error:
        sys.exit('Black Mesa VR: '+str(error))
