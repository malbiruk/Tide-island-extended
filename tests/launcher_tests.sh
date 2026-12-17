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

# A PATH with only the tools the launcher needs, and a fake quickshell that logs its arguments.
TOOLS="$TMP_DIR/tools"
mkdir -p "$TOOLS"
for tool in bash readlink dirname basename; do
  ln -s "$(command -v "$tool")" "$TOOLS/$tool"
done
FAKE="$TMP_DIR/fake"
mkdir -p "$FAKE"
cat > "$FAKE/quickshell" <<'FAKE_QUICKSHELL'
#!/bin/bash
echo "$*" >> "$QUICKSHELL_LOG"
# The ipc call succeeds only when an island "runs".
[[ "$1" != "ipc" || -n "${ISLAND_RUNS:-}" ]]
FAKE_QUICKSHELL
chmod +x "$FAKE/quickshell"
export QUICKSHELL_LOG="$TMP_DIR/quickshell.log"
export FLOTSAM_QML_PATH="$TMP_DIR/share/flotsam"
export WAYLAND_DISPLAY=wayland-1

launch() {
  : > "$QUICKSHELL_LOG"
  env PATH="$1" "${@:2}" "$TOOLS/bash" "$LAUNCHER" --some-flag
}

launch "$FAKE:$TOOLS" || fail "the launcher failed with quickshell there"
[[ "$(cat "$QUICKSHELL_LOG")" == "ipc -p $FLOTSAM_QML_PATH call island show
-p $FLOTSAM_QML_PATH --some-flag" ]] || fail "unexpected quickshell calls: $(cat "$QUICKSHELL_LOG")"

launch "$FAKE:$TOOLS" ISLAND_RUNS=1 || fail "the launcher failed with an island running"
[[ "$(cat "$QUICKSHELL_LOG")" == "ipc -p $FLOTSAM_QML_PATH call island show" ]] \
  || fail "a second island was started: $(cat "$QUICKSHELL_LOG")"

# Also from the user service (systemd sets SYSTEMD_EXEC_PID to the launcher's PID).
: > "$QUICKSHELL_LOG"
# shellcheck disable=SC2016 # $$ is the PID that exec hands on to the launcher.
env PATH="$FAKE:$TOOLS" ISLAND_RUNS=1 "$TOOLS/bash" -c 'SYSTEMD_EXEC_PID=$$ exec "$0" "$1"' "$TOOLS/bash" "$LAUNCHER" \
  || fail "the launcher failed in the service with an island running"
[[ "$(cat "$QUICKSHELL_LOG")" == "ipc -p $FLOTSAM_QML_PATH call island show" ]] \
  || fail "the service started a second island: $(cat "$QUICKSHELL_LOG")"

# Short commands: one word is a function of the tide target, more words are target, function and arguments.
: > "$QUICKSHELL_LOG"
env PATH="$FAKE:$TOOLS" ISLAND_RUNS=1 "$TOOLS/bash" "$LAUNCHER" toggleControlCenter || fail "flotsam toggleControlCenter failed"
env PATH="$FAKE:$TOOLS" ISLAND_RUNS=1 "$TOOLS/bash" "$LAUNCHER" recorder toggle || fail "flotsam recorder toggle failed"
[[ "$(cat "$QUICKSHELL_LOG")" == "ipc -p $FLOTSAM_QML_PATH call tide toggleControlCenter
ipc -p $FLOTSAM_QML_PATH call recorder toggle" ]] || fail "unexpected quickshell calls: $(cat "$QUICKSHELL_LOG")"
# Quickshell's exit code and errors reach the caller.
mkdir -p "$TMP_DIR/failing-fake"
printf '#!/bin/bash\necho "no function nope" >&2\nexit 3\n' > "$TMP_DIR/failing-fake/quickshell"
chmod +x "$TMP_DIR/failing-fake/quickshell"
status=0
error="$(env PATH="$TMP_DIR/failing-fake:$TOOLS" "$TOOLS/bash" "$LAUNCHER" nope 2>&1)" || status=$?
((status == 3)) && [[ "$error" == "no function nope" ]] || fail "exit code $status and \"$error\" from a failing call"

# Quickshell finds IslandBackend in flotsam's own lib folder of the prefix the launcher is in.
PREFIX="$TMP_DIR/prefix"
mkdir -p "$PREFIX/bin" "$TMP_DIR/import-fake"
cp "$LAUNCHER" "$PREFIX/bin/flotsam"
# shellcheck disable=SC2016 # The fake expands its own variables.
printf '#!/bin/bash\n[[ "$1" != ipc ]] || exit 1\necho "$QML_IMPORT_PATH" > "%s"\necho "$PATH" > "%s"\n' "$TMP_DIR/import-path" "$TMP_DIR/path" \
  > "$TMP_DIR/import-fake/quickshell"
chmod +x "$TMP_DIR/import-fake/quickshell"
env -u QML_IMPORT_PATH PATH="$TMP_DIR/import-fake:$TOOLS" "$TOOLS/bash" "$PREFIX/bin/flotsam"
[[ "$(cat "$TMP_DIR/import-path")" =~ ^$PREFIX/lib[^:]*/flotsam/qml$ ]] \
  || fail "unexpected QML_IMPORT_PATH: $(cat "$TMP_DIR/import-path")"
# The island finds rfkill also where a user's PATH doesn't have it (Debian).
[[ ":$(cat "$TMP_DIR/path"):" == *:/usr/sbin:* ]] || fail "no /usr/sbin in PATH: $(cat "$TMP_DIR/path")"
# Quickshell's layer shell needs the plain wayland platform; openSUSE's sway sets wayland-egl. What
# the island starts gets the user's value back.
# shellcheck disable=SC2016
printf '#!/bin/bash\n[[ "$1" != ipc ]] || exit 1\necho "$QT_QPA_PLATFORM $FLOTSAM_ORIGINAL_QT_QPA_PLATFORM" > "%s"\n' "$TMP_DIR/qpa" \
  > "$TMP_DIR/import-fake/quickshell"
env QT_QPA_PLATFORM=wayland-egl PATH="$TMP_DIR/import-fake:$TOOLS" "$TOOLS/bash" "$LAUNCHER"
[[ "$(cat "$TMP_DIR/qpa")" == "wayland wayland-egl" ]] || fail "unexpected QT_QPA_PLATFORM: $(cat "$TMP_DIR/qpa")"

# Without a display it fails at once, before Quickshell would abort; the service tries again.
status=0
error="$(launch "$FAKE:$TOOLS" WAYLAND_DISPLAY= 2>&1)" || status=$?
((status == 1)) && [[ ! -s "$QUICKSHELL_LOG" ]] || fail "exit code $status and calls \"$(cat "$QUICKSHELL_LOG")\" without a display"
grep -Fq "WAYLAND_DISPLAY is not set" <<< "$error" || fail "no message without a display: $error"
env PATH="$FAKE:$TOOLS" ISLAND_RUNS=1 WAYLAND_DISPLAY= "$TOOLS/bash" "$LAUNCHER" toggleControlCenter || fail "a call failed without a display"

status=0
error="$(launch "$TOOLS" 2>&1)" || status=$?
((status == 127)) || fail "exit code $status without quickshell, expected 127"
grep -Fq "quickshell was not found" <<< "$error" || fail "no message without quickshell: $error"

[[ "$(bash "$LAUNCHER" --version)" =~ ^flotsam\ [0-9]+\.[0-9]+\.[0-9]+$ ]] \
  || fail "unexpected --version output: $(bash "$LAUNCHER" --version)"

echo "Launcher tests passed."
