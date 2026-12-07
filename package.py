"""Assemble the release zips from the built DLLs, the mods' data and the release READMEs: one zip per mod per game.

    python package.py [--version 1.2.3]   -> dist/<mod>_<platform>.zip, e.g. eyedropper_steam.zip, eyedropper_ea.zip,
                                             eyedropper_cc.zip; <mod>-DO-NOT-DOWNLOAD.zip for every game in one (ALL_GAMES:
                                             seasons, util_tatt_outofbounds; for installers, not for players)

platform: steam = The Sims Legacy Collection from Steam, ea = the same from the EA app, cc = The Sims Complete Collection.
Each zip holds the loader (winmm.dll), mods/<mod>_<platform>.dll, the mod's data and its README, filled in for that game
and with the version (--version, else the MOD_VERSION environment variable, else 0.0.0) on its first line.

modloader_98_xp.zip: the loader for Windows 98 / XP (gimex_loader.dll, Complete Collection only) and its README.

The names carry no version, so .../releases/latest/download/<name> always gets the newest release.

Run after the build.bat files. Entry names use forward slashes; files are added in sorted order with a fixed
timestamp, so the same inputs always give the same zip.
"""
import argparse
import os
import sys
import zipfile

ROOT = os.path.dirname(os.path.abspath(__file__))
FIXED_TIME = (2000, 1, 1, 0, 0, 0)

# platform: (build subfolder of its DLL, the game in the README)
PLATFORMS = {
    'steam': ('', 'The Sims Legacy Collection from Steam (version 1.10.7.0)'),
    'ea': ('ea', 'The Sims Legacy Collection from the EA app (version 1.10.7)'),
    'cc': ('cc', 'The Sims Complete Collection (2003)'),
}

# mod folder: (README template in release/, platforms, zip name suffix)
PACKAGES = {
    'visit_lots': ('README-MOD.txt', ('steam', 'ea', 'cc'), ''),
    'multistory': ('README-MULTISTORY.txt', ('steam', 'ea'), ''),
    'eyedropper': ('README-EYEDROPPER.txt', ('steam', 'ea', 'cc'), ''),
    'all_cheats': ('README-ALLCHEATS.txt', ('steam', 'ea', 'cc'), ''),
    'catalog_badges': ('README-CATALOGBADGES.txt', ('steam', 'ea', 'cc'), ''),
    'trees_anywhere': ('README-TREESANYWHERE.txt', ('steam', 'ea', 'cc'), ''),
    'mod_options': ('README-MODOPTIONS.txt', ('steam', 'ea', 'cc'), ''),
}

# mods shipped as one <mod>-DO-NOT-DOWNLOAD.zip for every game: the loader, every game's DLL (the loader loads the one
# for the running game) and the README. For installers (seasons: github.com/SimReMods/Seasons), not for players.
ALL_GAMES = {
    'seasons': 'README-SEASONS.txt',
    'util_tatt_outofbounds': 'README-TATT.txt',
}
# one DLL for every game (no suffix) shipped in a mod's ALL_GAMES zip: mods/<name>/build/<name>.dll
ALL_GAMES_EXTRA = {
    'seasons': ('seasons_autoupdater',),
}


def collect_all_games(mod):
    files = {'winmm.dll': os.path.join(ROOT, 'modloader', 'build', 'winmm.dll')}
    for platform, (sub, _) in PLATFORMS.items():
        dll = '%s_%s.dll' % (mod, platform)
        files['mods/' + dll] = os.path.join(ROOT, 'mods', mod, 'build', sub, dll)
    for extra in ALL_GAMES_EXTRA.get(mod, ()):
        files['mods/%s.dll' % extra] = os.path.join(ROOT, 'mods', extra, 'build', '%s.dll' % extra)
    return files


def collect(mod, platform, readme):
    sub, _ = PLATFORMS[platform]
    dll = '%s_%s.dll' % (mod, platform)
    files = {
        'winmm.dll': os.path.join(ROOT, 'modloader', 'build', 'winmm.dll'),
        'mods/' + dll: os.path.join(ROOT, 'mods', mod, 'build', sub, dll),
    }
    data = os.path.join(ROOT, 'mods', mod, 'data')
    for base, _, names in os.walk(data):
        for name in names:
            if name.lower().startswith('orig_'):          # the game's own art, kept next to ours for reference only
                continue
            path = os.path.join(base, name)
            files[os.path.relpath(path, data).replace(os.sep, '/')] = path
    return files


def readme_text(template, mod, platform, version):
    game = PLATFORMS[platform][1]
    text = open(os.path.join(ROOT, 'release', template), encoding='utf-8').read()
    cracked = '' if platform == 'cc' else '; cracked versions are not supported'   # the Legacy builds only
    win98 = WIN98XP_NOTE if platform == 'cc' and mod in MODS_98XP else ''
    for key, value in (('{WIN98XP}', win98), ('{VERSION}', version), ('{GAME_UPPER}', game.upper()), ('{GAME}', game), ('{CRACKED}', cracked),
                       ('{DLL}', '%s_%s.dll' % (mod, platform))):
        text = text.replace(key, value)
    return text.replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8')


def write_zip(out, files, readme_name, readme):
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        entries = dict(files)
        entries[readme_name] = None
        for arc in sorted(entries):
            info = zipfile.ZipInfo(arc, FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            if entries[arc] is None:
                content = readme
            else:
                with open(entries[arc], 'rb') as f:
                    content = f.read()
            z.writestr(info, content)
            print('%9d  %s' % (len(content), arc))
    print('wrote', out)


# the Windows 98 / XP loader: gimex_loader.dll (modloader/build/98/gimex.dll, renamed by the player to gimex.dll)
LOADER_98XP = ('modloader_98_xp.zip', 'README-98XP.txt',
               {'gimex_loader.dll': os.path.join(ROOT, 'modloader', 'build', '98', 'gimex.dll')})
# Complete Collection builds that run on Windows 98 / XP (built with rt98): their README gets {WIN98XP}
MODS_98XP = ('visit_lots', 'eyedropper', 'seasons', 'catalog_badges', 'mod_options', 'trees_anywhere')
WIN98XP_NOTE = ('Windows 98 / XP: winmm.dll needs Windows 7 or newer. Install this zip, then follow the README of\n'
                'modloader_98_xp.zip (the loader for older Windows).\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--version', default=os.environ.get('MOD_VERSION') or '0.0.0')
    a = ap.parse_args()
    version = a.version[1:] if a.version[:1] in 'vV' else a.version
    jobs = []
    for mod, (readme, platforms, suffix) in PACKAGES.items():
        for platform in platforms:
            jobs.append(('%s_%s%s.zip' % (mod, platform, suffix), collect(mod, platform, readme), readme,
                         readme_text(readme, mod, platform, version)))
    name, readme, files = LOADER_98XP
    jobs.append((name, files, readme, readme_text(readme, 'modloader', 'cc', version)))
    for mod, readme in ALL_GAMES.items():
        jobs.append(('%s-DO-NOT-DOWNLOAD.zip' % mod, collect_all_games(mod), readme, readme_text(readme, mod, 'cc', version)))
    missing = [p for _, files, _, _ in jobs for p in files.values() if not os.path.isfile(p)]
    if missing:
        sys.exit('missing (run the build.bat files first): ' + ', '.join(missing))
    os.makedirs(os.path.join(ROOT, 'dist'), exist_ok=True)
    for name, files, readme, text in jobs:
        write_zip(os.path.join(ROOT, 'dist', name), files, readme, text)


if __name__ == '__main__':
    main()
