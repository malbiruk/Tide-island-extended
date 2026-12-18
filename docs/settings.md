# Settings

## When the island hides

- **When covered** (default): it slides away while a window lies over the spot where it sits, and comes back when the spot is free. Only driftwm tells flotsam where its windows are.
  On other compositors the island stays visible and keeps its space free.
- **Always**: it hides until the pointer moves to the screen edge where it sits. It stays while it shows music or the battery, unless that is turned off.
- **Never**: it stays visible and keeps its space free.

A hidden island comes out when the pointer moves to the screen edge where it sits, for notifications, for volume and brightness, and when a panel opens.

## Colors

flotsam reads `~/.config/flotsam/colors.json` and follows changes to it. Matugen, pywal and similar tools can write it from a template: plain JSON with Material
names such as `surface`, `on_surface` and `primary`.

## Caffeine button

It keeps the screen awake, and shows in the control center once a command is set for it. flotsam runs the command with `toggle`, and with `status`, where it has
to print `on` or `off`.

## Charge limit

If the laptop's kernel driver has one (`charge_control_end_threshold`, or Lenovo's conservation mode), the battery panel can set it. A small root helper writes
it through polkit. The person logged in at the machine needs no password for that.

## Power modes

They come from power-profiles-daemon or tuned-ppd. With TLP instead, switching asks for the password, and it is off until turned on.
