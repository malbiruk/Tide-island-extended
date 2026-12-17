#!/usr/bin/env bash
# The charge-limit helper writes only the charge-limit files and values it knows. It runs on a
# copy whose /sys/ points into a temporary folder.
set -euo pipefail

ROOT="$(mktemp -d)"
trap 'rm -rf "$ROOT"' EXIT
HELPER="$ROOT/charge-limit"
sed "s|/sys/|$ROOT/sys/|g" "$(dirname "$0")/../scripts/charge-limit" > "$HELPER"

for file in \
    sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/conservation_mode \
    sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/extra/conservation_mode \
    sys/bus/platform/drivers/conservation_mode \
    sys/devices/platform/ideapad_acpi/conservation_mode \
    sys/class/power_supply/BAT0/charge_control_end_threshold \
    sys/devices/platform/asus-nb-wmi/charge_control_end_threshold \
    sys/class/power_supply/BAT0/extra/charge_control_end_threshold \
    sys/class/power_supply/BAT0/status \
    sys/class/power_supply/charge_control_end_threshold \
    sys/class/charge_control_end_threshold; do
  mkdir -p "$ROOT/$(dirname "$file")"
  echo old > "$ROOT/$file"
done

accepts() {
  sh "$HELPER" "$ROOT/$1" "$2" 2>/dev/null || { echo "Refused $1 $2" >&2; exit 1; }
  [[ "$(cat "$ROOT/$1")" == "$2" ]] || { echo "Did not write $2 to $1" >&2; exit 1; }
}

# Every file, with its name and content.
files() {
  find "$ROOT" -type f -exec tail -n +1 {} +
}

refuses() {
  local before
  before="$(files)"
  if sh "$HELPER" "$@" 2>/dev/null; then
    echo "Accepted $*" >&2
    exit 1
  fi
  [[ "$(files)" == "$before" ]] || { echo "Refused $* but changed a file" >&2; exit 1; }
}

accepts sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/conservation_mode 1
accepts sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/conservation_mode 0
accepts sys/devices/platform/ideapad_acpi/conservation_mode 1
accepts sys/class/power_supply/BAT0/charge_control_end_threshold 80
accepts sys/class/power_supply/BAT0/charge_control_end_threshold 40
accepts sys/class/power_supply/BAT0/charge_control_end_threshold 100
accepts sys/devices/platform/asus-nb-wmi/charge_control_end_threshold 90

threshold="$ROOT/sys/class/power_supply/BAT0/charge_control_end_threshold"
for value in 39 101 080 0 1 8 "" "80 " 80x -80 1000; do
  refuses "$threshold" "$value"
done
for value in 2 01 80 "" "1 "; do
  refuses "$ROOT/sys/devices/platform/ideapad_acpi/conservation_mode" "$value"
done
refuses "$ROOT/sys/class/power_supply/BAT0/status" 80
refuses "$ROOT/sys/bus/platform/drivers/ideapad_acpi/VPC2004:00/extra/conservation_mode" 1
refuses "$ROOT/sys/bus/platform/drivers/ideapad_acpi//VPC2004:00/conservation_mode" 1
refuses "$ROOT/sys/bus/platform/drivers/ideapad_acpi/VPC2004:00//conservation_mode" 1
refuses "$ROOT/sys/devices/platform/ideapad_acpi//conservation_mode" 1
refuses "$ROOT/sys/bus/platform/drivers/ideapad_acpi/../ideapad_acpi/VPC2004:00/conservation_mode" 1
refuses "$ROOT/sys/bus/platform/drivers/ideapad_acpi/../conservation_mode" 1
refuses "$ROOT/sys/devices/platform/../platform/ideapad_acpi/conservation_mode" 1
refuses "$ROOT/sys/class/power_supply/BAT0/extra/charge_control_end_threshold" 80
refuses "$ROOT/sys/class/power_supply//charge_control_end_threshold" 80
refuses "$ROOT/sys/class/power_supply/../power_supply/BAT0/charge_control_end_threshold" 80
refuses "$ROOT/sys/class/power_supply/BAT0/../BAT0/charge_control_end_threshold" 80
refuses "$ROOT/sys/class/power_supply/../charge_control_end_threshold" 80
refuses "$ROOT/sys/class/power_supply/charge_control_end_threshold" 80
refuses "$ROOT/etc/charge_control_end_threshold" 80
refuses "$threshold"
refuses "$threshold" 80 80

echo "Charge-limit helper tests passed."
