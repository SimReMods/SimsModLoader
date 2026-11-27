# seasons_autoupdater

`mods\seasons_autoupdater.dll`: one DLL for every game (Legacy Collection from Steam / EA app, Complete Collection),
shipped in `seasons-DO-NOT-DOWNLOAD.zip`.

At start a background thread GETs `https://api.github.com/repos/SimReMods/Seasons/releases/latest`, compares its
`tag_name` with the installed version and, when the release is newer, shows its `name` in a Yes / No box that opens
`https://github.com/SimReMods/Seasons/releases/latest`.

- Opt-in: nothing happens unless `<game>\autoupdater.txt` exists (any content). The Seasons installer creates it when
  the player ticks the box and deletes it when not.
- Installed version: `<game>\SeasonsSetup\version.txt` (Windows 10 / 11 installer), else the `version <v>` line of
  `<game>\SeasonsSetup\STATE9X.TXT` (Windows 98 / XP / 7 installer). Neither: no check.
- Versions compare like the installer's `VersionUtil`: `1.2.3[.4]`, a release is newer than its pre-releases,
  pre-release tags in natural order (`prerelease10` > `prerelease9`).
- `/releases/latest` skips releases marked as pre-release on GitHub.
- HTTPS through the system only (api.github.com needs TLS 1.2 with AES-GCM): WinINet; on Windows 7 without IE11 WinHTTP
  with TLS 1.2 (KB3140245). Older than Windows 7: skipped. Built with rt98, so it still loads on Windows 98 / XP.
- Every failure is one line in `mod.log`; nothing waits for the network.
