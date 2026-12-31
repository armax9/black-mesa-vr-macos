"""Launch from a private engine directory, reading the Steam library selected by Steam."""
import os
from pathlib import Path
import sys


def link(src, dst):
    if dst.is_symlink():
        if os.readlink(dst) == str(src):
            return
        dst.unlink()
    if not dst.exists():
        dst.symlink_to(src)


def mount(retail, game):
    if not (retail/'bms/gameinfo.txt').is_file() or not (retail/'bms/bms_misc_dir.vpk').is_file():
        raise SystemExit('Black Mesa content not found. Check the Steam installation.')
    for folder in ('hl2', 'platform', 'steam_input'):
        link(retail/folder, game/folder)
    for cfg in (retail/'bin').glob('*.cfg'):
        link(cfg, game/'bin'/cfg.name)
    # Keep the Steam saves in their usual location, even on a first launch.
    for folder in ('save', 'screenshots', 'cfg'):
        (retail/'bms'/folder).mkdir(exist_ok=True)
    for item in (retail/'bms').iterdir():
        name = item.name.lower()
        if name in ('bin', 'glbaseshaders_osx.cfg', 'mtlshadercache', 'console.log',
                    'demoheader.tmp', 'gamestate.txt', 'ranked.stats', 'stats.txt', 'voice_ban.dt'):
            continue
        if not name.startswith('.') and not name.endswith(('.log', '.cache')):
            link(item, game/'bms'/item.name)
    # An external library may move or a language pack may have been removed.
    for item in (game/'bms').iterdir():
        if item.is_symlink() and Path(os.readlink(item)).parent.name == 'bms' and not (retail/'bms'/item.name).exists():
            item.unlink()


def campaign_args(retail, args):
    # Steam may prepend its default -game. The engine uses the last one.
    slots = [i for i, value in enumerate(args) if value == '-game']
    if not slots or slots[-1]+1 >= len(args):
        return args
    selected = slots[-1]+1
    if args[selected].lower() != 'bshift':
        return args
    for folder in (retail/'bshift',
                   retail.parent.parent/'workshop/content/362890/2424633574/bshift'):
        if (folder/'gameinfo.txt').is_file():
            return args[:selected] + [str(folder)] + args[selected+1:]
    raise SystemExit('Install Black Mesa: Blue Shift in Steam Workshop or remove -game bshift.')


def main(argv):
    if len(argv) < 2 or Path(argv[1]).name.lower() != 'bms.exe':
        return
    if os.environ.get('SteamAppId', '362890') != '362890':
        raise SystemExit('Expected Black Mesa (362890).')
    retail = Path(os.environ.get('STEAM_COMPAT_INSTALL_PATH') or Path(argv[1]).parent).resolve()
    root = Path(__file__).resolve().parent/'game'
    support = Path.home()/'Library/Application Support'
    profile = support/'Black Mesa VR'
    profile.mkdir(parents=True, exist_ok=True)
    manifest = support/'MoltenVR/bin/moltenvr_openxr.json'
    if not manifest.is_file():
        raise SystemExit('Open MoltenVR and connect the headset before starting Black Mesa.')
    mount(retail, root)
    os.environ.update(SteamAppId='362890', LC_NUMERIC='C', XR_RUNTIME_JSON=str(manifest),
                      BMVR_BASE_ASSETS=str(retail/'bms'), BMVR_CAPTURE_PATH=str(profile/'captures'),
                      BMVR_NATIVE_SETTINGS=str(profile/'native-settings.cfg'),
                      BMVR_NATIVE_BINDS=str(profile/'native-bindings.cfg'),
                      BMVR_HAND_PROFILE=str(profile/'hand_poses.txt'))
    args = [x for x in argv[2:] if x not in ('-disabledxvk', '-forceuid3d9')]
    args = campaign_args(retail, args)
    defaults = ['-metal', '-vr', '-novid', '-windowed', '-w', '1600', '-h', '900',
                '+vr_first_person_uses_world_model', '0', '+r_drawviewmodel', '1',
                '+vr_render_hud_in_world', '1']
    if not {'+mtl_fence_stage', '+mtl_fence'}.intersection(args):
        defaults += ['+mtl_fence_stage', '1']
    os.chdir(root)
    os.execv('./bms_mac.sh', ['./bms_mac.sh', *defaults, *args])


if __name__ == '__main__':
    main(sys.argv[1:])
