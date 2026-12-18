# Privacy

There are no statistics and no update check for flotsam itself.

| What | When | Who gets what |
| --- | --- | --- |
| Weather | off until turned on, then every 30 minutes by default | `wttr.in` sees the IP address and the town entered. Without a town it finds the location by the address. |
| Synced lyrics | off until turned on | `lrclib.net` and `api.lrc.cx` get title, artist, album and length of each track. If they have no synced lyrics within 1.8 seconds, NetEase, QQ Music and Kugou get title and artist, and Musixmatch if `MUSIXMATCH_API_KEY` is set. |
| Covers | while a player has a track | If the player gives a web address for the cover, as Spotify does, flotsam loads it from there. |
| Update count | only on Arch with `pacman-contrib`, when the glance opens | `checkupdates` asks the pacman mirrors. |

The installer downloads packages from the distribution and, where it has to build Quickshell, its source from `git.outfoxxed.me` or GitHub.

**On disk:** `cliphist` keeps what you copy in `~/.cache/cliphist`, starting with the first start of flotsam. Without `cliphist` there is no clipboard history. Recordings are in
`~/Videos/ScreenRecordings`, calendar notes in `~/.config/flotsam`.
