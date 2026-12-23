#!/usr/bin/env bash
# Usage: run_twister.sh <file listing one test root per line>
# Kept compatible with the bash 3.2 that ships on macOS runners.
set -euo pipefail

platforms=(nucleo_f446re deployment_module radio_module sensor_module power_module)
extra=()

case "${RUNNER_OS:-Linux}" in
  Linux)
    platforms+=(native_sim)
    export PKG_CONFIG_PATH=/usr/lib/i386-linux-gnu/pkgconfig
    ;;
  Windows)
    extra+=(--short-build-path -O/tmp/twister-out)
    ;;
esac

args=()
while read -r root; do
  [ -n "$root" ] && args+=(-T "$root")
done < "$1"
for platform in "${platforms[@]}"; do
  args+=(-p "$platform")
done

west twister "${args[@]}" -v --inline-logs --integration ${extra[@]+"${extra[@]}"}
