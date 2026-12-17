#!/usr/bin/env bash
# Runs the configured launcher (first argument) against a fake quickshell.
set -euo pipefail

LAUNCHER="$1"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

fail() {
  echo "$*" >&2
  exit 1
}

autostart_check() {
  XDG_CURRENT_DESKTOP="$1" bash "$LAUNCHER" --autostart-check
}

for desktop in GNOME GNOME-Classic KDE COSMIC X-Cinnamon Cinnamon XFCE MATE LXQt LXDE Budgie Pantheon Unity Deepin DDE \
    ubuntu:GNOME pop:GNOME Budgie:GNOME sway:KDE; do
  if autostart_check "$desktop"; then
    fail "the island autostarts in XDG_CURRENT_DESKTOP=$desktop"
  fi
done
for desktop in "" sway Hyprland niri river wlroots labwc gnome kde GNOMEX Hyprland:sway :; do
  autostart_check "$desktop" || fail "the island does not autostart in XDG_CURRENT_DESKTOP=$desktop"
done

echo "Launcher tests passed."
