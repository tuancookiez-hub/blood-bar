#!/bin/sh
# Install the Blood toolchain this repo pins. README and unix/LINUX.md use 0.0.28.
set -eu
ver="${BLOOD_VERSION:-0.0.28}"
curl -fsSL https://blood-lang.org/install.sh | sh -s -- --version "$ver"
export PATH="${HOME}/.blood/bin:${PATH}"
blood --version
