# From Tide Island

## Coming from Tide Island

Run the installer. It replaces a Tide Island that was installed from source. A Tide Island package has to be removed separately.

At the first start flotsam copies the settings to `~/.config/flotsam`. The old folder stays, without the sudo password that Tide Island could store there. The island hides
as before. Weather stays on unless it was turned off. Lyrics are on, for every track, and can be turned off in the settings.

To change:

| Tide Island | flotsam |
| --- | --- |
| `quickshell ipc -p /usr/share/tide-island call tide toggleControlCenter` | `flotsam toggleControlCenter` |
| `tide-island` in an autostart | `flotsam` |
| `~/.config/tide-island/colors.json`, if a program writes it | `~/.config/flotsam/colors.json` |
| Shortcuts made in Tide Island's settings | Remove the line in the compositor's config that loads them (`source = ...` in Hyprland, `include ...` in niri) and bind the [commands](../README.md#quick-start) by hand. |

The installer prints the lines in `~/.config` that still have the old names.

## What is different from Tide Island

Compared with Tide Island Extended:

- Not in flotsam: the Hyprland and niri parts (workspaces, window overview, shortcut editor), the app launcher and search, the equalizer, night light, instant replay, the wallpaper
  picker, the notch style and the lock screen.
- New: flotsam is the notification daemon itself, hides when a window covers it, can sit at the bottom edge, and shows the battery only when it is low.
- Changed: lyrics and weather are off until turned on. The charge limit and TLP go through polkit, so no password is stored and no system file is open to everybody. The
  recorder uses `wf-recorder`. A left click on the island opens the control center and a right click the glance. In Tide Island a left click opened the player and a right click the control center.

It doesn't follow either of them. Single fixes may be taken over, with their author.
