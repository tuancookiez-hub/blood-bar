#!/bin/sh
# Build Blood Bar for macOS or Linux. Windows still uses b.ps1 at the repo root.
set -eu
cd "$(dirname "$0")"
export PATH="${HOME}/.blood/bin:${PATH}"
cmd="${1:-build}"
case "$cmd" in
  check) blood check ;;
  test) blood test --all-reaching ;;
  build) blood build --release -o "${2:-../dist/bloodbar}" ;;
  run) blood build --dev -o /tmp/bloodbar-unix && /tmp/bloodbar-unix "${@:2}" ;;
  *) echo "usage: unix/build.sh check|test|build|run" >&2; exit 1 ;;
esac
