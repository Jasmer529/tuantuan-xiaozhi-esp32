#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
export TUANTUAN_TOUCH48=1
exec bash "$script_dir/build-tuantuan.sh" "$@"
