# seasons_autoupdater

`mods\seasons_autoupdater.dll`: one DLL for every game (Legacy Collection from Steam / EA app, Complete Collection),
shipped in `seasons-DO-NOT-DOWNLOAD.zip`.

At start it asks the GitHub API for the newest Seasons release, compares its `tag_name` with the installed version
and, when the release is newer, shows its `name` in a Yes / No box that opens the release's page. Two tracks, by the
installed version:

- a release (no "prerelease" in the version): `https://api.github.com/repos/SimReMods/Seasons/releases/latest`, the
  latest full release only (it skips releases marked as pre-release on GitHub); the box opens
  `https://github.com/SimReMods/Seasons/releases/latest`
- a pre-release ("prerelease" anywhere in the version, any case): `.../releases?per_page=10`, the highest version among
  the newest 10 releases, pre-releases and full releases alike (drafts are not listed); the box opens that release's
  `html_url` when it is a `https://github.com/SimReMods/Seasons/releases/` page

Details:

- Opt-in: nothing happens unless `<game>\autoupdater.txt` exists (any content). The Seasons installer creates it when
  the player ticks the box and deletes it when not.
- Installed version: `<game>\SeasonsSetup\version.txt` (Windows 10 / 11 installer), else the `version <v>` line of
  `<game>\SeasonsSetup\STATE9X.TXT` (Windows 98 / XP / 7 installer). Neither: no check.
- Versions: `1.2.3[.4]` (missing parts are 0, so `1.0` is `1.0.0`), then the text after `-`. For one version a
  `prerelease` suffix is older than any other suffix, which is older than the full release
  (`1.0-prerelease5` < `1.0-beta` < `1.0`); suffixes compare in natural order (`prerelease10` > `prerelease9`).
- HTTPS through the system only (api.github.com needs TLS 1.2 with AES-GCM): WinINet; on Windows 7 without IE11 WinHTTP
  with TLS 1.2 (KB3140245). Older than Windows 7: skipped. Built with rt98, so it still loads on Windows 98 / XP.
- The box and the game: a Windows message box cannot show over the fullscreen game, so the game waits up to 1 s for
  GitHub and, when the answer comes in time, shows the box before it goes on loading. A slower answer lets the game
  load; the box is shown when the answer comes (it may stay behind a fullscreen game) and the update is noted in
  `there_is_an_update.txt` (version tag, name, page). The next start then shows the box at once, before loading, without
  asking GitHub, and deletes the file; a noted version that is no longer newer than the installed one is just deleted.
  The file is kept in the game folder (Complete Collection) or in Documents (Legacy Collection).
- Every failure is one line in `mod.log`.
