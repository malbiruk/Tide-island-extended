<h1 align="center">Flotsam</h1>

<p align="center">A small island at the edge of your Wayland screen that opens into the panels you need.</p>

<p align="center">
  <img src="docs/preview/hero.webp" width="100%" alt="The island at the top of the screen with the playing track, sound bars and the clock, above two windows">
</p>

At rest it shows the time, the playing track, unread notifications and a low battery. It opens into:

- **Control center**: Wi-Fi, Bluetooth, brightness, sound with a mixer, microphone, tray, screen recorder, power menu
- **Notifications**: Flotsam is the notification daemon, with a history and Do Not Disturb
- **Music player**. The island itself shows synced lyrics if you turn them on.
- **Battery**: time left, health, power modes, charge limit
- **Glance**: CPU, memory, network, storage
- **Clipboard history**, **file shelf**, **calendar** with notes, **timer**, and **weather** if you turn it on

Small bubbles next to the island show when something uses the camera or the microphone.

| | |
| :---: | :---: |
| <img src="docs/preview/control-center.webp" alt="Control center"> | <img src="docs/preview/calendar.webp" alt="Calendar"><br><img src="docs/preview/timer.webp" alt="Timer"> |
| <img src="docs/preview/player.webp" alt="Music player"><br><img src="docs/preview/notification.webp" alt="Notification"> | <img src="docs/preview/glance.webp" alt="Glance"> |

<img src="docs/preview/file-shelf.webp" width="100%" alt="File shelf with three files">

Flotsam is based on [Tide Island](https://github.com/enhaoswen/Tide-island) by [@enhaoswen](https://github.com/enhaoswen) and
[Tide Island Extended](https://github.com/Bimbok/Tide-island-extended) by [@Bimbok](https://github.com/Bimbok). They made the island, its animations and most of
the panels. See [what is different](#what-is-different-from-tide-island).

## Who it is for

You run a Wayland compositor without a panel of its own, such as driftwm, Hyprland, niri or Sway, and want one small thing instead of a bar.

- It can't run in GNOME, which lacks the layer-shell protocol.
- KDE, Xfce and other desktops already have a panel and notifications, so the service doesn't start there. You can still start it with `flotsam`.
- It replaces mako, dunst or swaync. Turn them off.

I use it every day on driftwm on Fedora. On other compositors it does what they have the protocols for, see [Compositors](#compositors).

## Install

```bash
git clone https://github.com/malbiruk/flotsam
cd flotsam
./install.sh
```

Run it as your own user. It asks before it starts and needs your sudo password. It installs the packages it needs, builds Flotsam, puts it into `/usr` and starts it as a user
service. At the end it asks whether to remove the packages that were only needed for building. Keep the folder for updates and for removing it. At the first start Flotsam
Settings opens.

| Distribution | What to expect |
| --- | --- |
| Arch and derivatives | Quickshell comes from the repositories. One to two minutes. |
| Fedora 43 and newer | The installer builds Quickshell 0.3.2 too. 3 to 7 minutes on a fast laptop, with 4 to 5 GB of memory. |
| Ubuntu 26.04 and newer, openSUSE Tumbleweed | Like Fedora. |
| Debian 13 | Like Fedora, but Quickshell needs a newer `wayland-protocols` from [backports](https://backports.debian.org/Instructions/). The installer says what to do. |
| Debian 12, Ubuntu 24.04 and what is based on them, such as Linux Mint 22 | Not supported. Their Qt is older than 6.6. |
| Silverblue, Bazzite and other systems with a read-only `/usr` | Not supported. |
| Others | Install Quickshell 0.3 or newer, Qt 6.6 or newer and the [build tools](CONTRIBUTING.md#build-and-test) yourself, then run `./install.sh --skip-deps`. |

`./install.sh --check-deps` shows what is there and what is missing, `--dry-run` what an install would do, `--help` the other options.

**It doesn't start?** See `journalctl --user -u flotsam -b`. The service needs a session that gives `WAYLAND_DISPLAY` to systemd and then starts `graphical-session.target`. If yours
doesn't, put `flotsam` into your compositor's autostart. Its messages are then not in the journal. Run `flotsam` in a terminal to see them.

### Update

```bash
git pull
./install.sh
```

### Coming from Tide Island

Run the installer. It replaces a Tide Island that was installed from source. A Tide Island package you have to remove yourself.

At the first start Flotsam copies your settings to `~/.config/flotsam`. The old folder stays, without the sudo password that Tide Island could store there. The island hides
as before. Weather stays on unless you had turned it off. Lyrics are on, for every track. You can turn them off in the settings.

What you have to change:

| Before | Now |
| --- | --- |
| `quickshell ipc -p /usr/share/tide-island call tide toggleControlCenter` | `flotsam toggleControlCenter` |
| `tide-island` in an autostart | `flotsam` |
| `~/.config/tide-island/colors.json`, if a program writes it | `~/.config/flotsam/colors.json` |
| Shortcuts made in Tide Island's settings | Remove the line in your compositor's config that loads them (`source = ...` in Hyprland, `include ...` in niri) and bind the [commands](#use) yourself. |

The installer prints the lines in `~/.config` that still have the old names.

### Remove

```bash
./install.sh --uninstall
```

It asks whether to remove the Quickshell it built and the packages that were only needed for building. It lists the other packages it had installed and leaves them, since other programs
may use them by now. `--uninstall --remove-deps` removes them all, apart from those that something else needs, and prints the command for the libraries that came with them.

Your settings stay in `~/.config/flotsam`, and the clipboard history in `~/.cache/cliphist`.

## Use

- Right click on the island opens the control center, middle click the clipboard history.
- Left click on the track, the bell or the battery opens what belongs to it.
- Drag the island away from its edge for the glance.
- Drag files onto it for the file shelf.
- In the control center, click the time for the timer, the date for the calendar and the battery for the battery panel. In the calendar, click a day to write a note.
- `Escape` or a click outside closes a panel. The file shelf stays until `Escape` or a click on its background.

Flotsam binds no keys. Bind these in your compositor, for example in Sway with `bindsym $mod+c exec flotsam toggleControlCenter`:

| Command | What it does |
| --- | --- |
| `flotsam toggleControlCenter` | opens and closes the control center |
| `flotsam toggleNotificationCenter` | notifications |
| `flotsam toggleClipboard` | clipboard history |
| `flotsam togglePlayer` | music player |
| `flotsam toggleGlance` | glance |
| `flotsam toggleCalendar`, `toggleWeather`, `toggleFileShelf`, `togglePrivacy`, `togglePowerMenu` | the panel in the name |
| `flotsam showTimer` | opens the timer |
| `flotsam recorder toggle` | starts and stops a recording |
| `flotsam island toggle` | hides and shows the island |

`quickshell ipc -p /usr/share/flotsam show` lists all of them. Those of the target `tide` work without its name, as above.

## When the island hides

- **When covered** (default): it slides away while a window lies over the spot where it sits, and comes back when the spot is free. Only driftwm tells Flotsam where its windows are.
  On other compositors the island stays visible and keeps its space free.
- **Always**: it hides until you move the pointer to the screen edge where it sits. It stays while it shows music or the battery, unless you turn that off.
- **Never**: it stays visible and keeps its space free.

A hidden island comes out when you move the pointer to the screen edge where it sits, for notifications, for volume and brightness, and when you open a panel.

## What goes online

There are no statistics and no update check for Flotsam itself.

| What | When | Who gets what |
| --- | --- | --- |
| Weather | off until you turn it on, then every 30 minutes by default | `wttr.in` sees your IP address and the town you entered. Without a town it finds you by the address. |
| Synced lyrics | off until you turn them on | `lrclib.net` and `api.lrc.cx` get title, artist, album and length of each track. If they have no synced lyrics within 1.8 seconds, NetEase, QQ Music and Kugou get title and artist, and Musixmatch if you set `MUSIXMATCH_API_KEY`. |
| Covers | while a player has a track | If the player gives a web address for the cover, as Spotify does, Flotsam loads it from there. |
| Update count | only on Arch with `pacman-contrib`, when you open the glance | `checkupdates` asks your pacman mirrors. |

The installer downloads packages from your distribution and, where it has to build Quickshell, its source from `git.outfoxxed.me` or GitHub.

**On your disk:** `cliphist` keeps what you copy in `~/.cache/cliphist`, starting with the first start of Flotsam. Without `cliphist` there is no clipboard history. Recordings are in
`~/Videos/ScreenRecordings`, calendar notes in `~/.config/flotsam`.

## Settings

Everything is in Flotsam Settings, which you can open from your launcher or with `flotsam-settings`. Changes apply at once. It writes `~/.config/flotsam/userconfig.json`, which you
can also edit by hand. Comments in it are lost at the next save.

**Colors**: Flotsam reads `~/.config/flotsam/colors.json` and follows changes to it. Matugen, pywal and similar tools can write it from a template of yours: plain JSON with Material
names such as `surface`, `on_surface` and `primary`.

**Caffeine button**: it keeps the screen awake, and shows in the control center once you set a command for it. Flotsam runs the command with `toggle`, and with `status`, where it has
to print `on` or `off`.

**Charge limit**: if the laptop's kernel driver has one (`charge_control_end_threshold`, or Lenovo's conservation mode), the battery panel can set it. A small root helper writes
it through polkit. The person logged in at the machine needs no password for that.

**Power modes**: they come from power-profiles-daemon or tuned-ppd. If you have TLP instead, switching asks for your password, and it is off until you turn it on.

## Compositors

| Protocol | Needed for |
| --- | --- |
| `wlr-layer-shell` | everything |
| `ext-background-effect-v1` | blur behind the island |
| `wlr-screencopy` | screen recorder |
| `ext-data-control-v1` or `wlr-data-control` | clipboard history |
| `xdg-activation-v1` | a notification can raise its window |

The installer adds `cliphist`, `wl-clipboard` and `cava` (the bars next to the track) where your distribution has them. Install `wf-recorder` for the screen recorder, and
`gtklock` or `swaylock` for Lock in the power menu. For another locker, set its command in the settings. If you dictate with `voxtype`, the island shows it.

A panel opened by a command shows on the first screen that has an island, because Wayland doesn't say which screen has the focus.

To get "When covered" on your compositor, see [CONTRIBUTING.md](CONTRIBUTING.md#another-compositor).

## Memory and CPU

At rest, five minutes after the start, with nothing playing:

| | Memory (PSS) | CPU time per minute | Wakeups per second |
| --- | --- | --- | --- |
| Flotsam 0.1.0 | 140 MiB | 28 ms | 2 |
| waybar 0.14.0 | 32 MiB | 13 ms | 1 |
| noctalia 5.8.0 | 213 MiB | 77 ms | 7 |
| DankMaterialShell 2.1.2 | 461 MiB | 154 ms | 37 |
| Quickshell 0.3.2 with one empty window | 87 MiB | 0 | 0 |

- Opening the panels adds about 30 MiB, which stay after they close. It doesn't grow further: 168 MiB after the first round of panels, 172 MiB after the sixth.
- An hour with a track playing and notifications coming in ended at 158 MiB.
- While sound plays and the bars next to the track move, Flotsam uses 13 % of one core. That is without a GPU.

Measured in December 2026 in a virtual machine (4 cores of a Ryzen AI 9 HX 370, 4 GiB) with Fedora 43, driftwm 0.23.0 and one 1920x1080 display. It has no GPU, so everything is
drawn by the CPU, and the memory for that counts too. Each program ran alone in a fresh session with its default settings. Memory is the PSS of all its processes, which splits shared memory among the programs that use it. noctalia and
DankMaterialShell ran from Arch packages with a newer Qt and Mesa, where the empty Quickshell window takes 154 MiB.

## What is different from Tide Island

Compared with Tide Island Extended:

- Not in Flotsam: the Hyprland and niri parts (workspaces, window overview, shortcut editor), the app launcher and search, the equalizer, night light, instant replay, the wallpaper
  picker, the notch style and the lock screen.
- New: Flotsam is the notification daemon itself, hides when a window covers it, can sit at the bottom edge, and shows the battery only when it is low.
- Changed: lyrics and weather are off until you turn them on. The charge limit and TLP go through polkit, so no password is stored and no system file is open to everybody. The
  recorder uses `wf-recorder`.

It doesn't follow either of them. Single fixes may be taken over, with their author.

## Help

[Open an issue](https://github.com/malbiruk/flotsam/issues), one topic each, with your distribution, your compositor and the output of `journalctl --user -u flotsam -b`. Please ask before you
start on a larger change.

## License and thanks

Copyright (C) 2026 enhaoswen, Bimbok, malbiruk and contributors. [GPL-3.0](LICENSE), like both Tide Islands. The fonts and the lyrics program have their own licences, see
[THIRD_PARTY.md](THIRD_PARTY.md).

Thanks to [@enhaoswen](https://github.com/enhaoswen) for Tide Island, to [@Bimbok](https://github.com/Bimbok) for Tide Island Extended, to
[@gozhuimeng](https://github.com/gozhuimeng) and [@LatifKovani](https://github.com/LatifKovani), whom Tide Island thanks for their work, to everyone else in the git history, and to
[Quickshell](https://quickshell.org), which Flotsam runs on.
