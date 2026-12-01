#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$project_dir/build-tuantuan-touch48"
package_dir="$project_dir/firmware/touch48"
files=(
    bootloader/bootloader.bin
    partition_table/partition-table.bin
    ota_data_initial.bin
    xiaozhi.bin
    configured_assets.bin
    flash_args
)
test_script="$project_dir/scripts/test-touch48-windows.ps1"

for file in "${files[@]}"; do
    if [[ ! -f "$build_dir/$file" ]]; then
        printf '缺少构建产物：%s\n' "$build_dir/$file" >&2
        exit 1
    fi
done

mkdir -p "$package_dir/bootloader" "$package_dir/partition_table"
for file in "${files[@]}"; do
    cp -- "$build_dir/$file" "$package_dir/$file"
done
cp -- "$test_script" "$package_dir/test-touch48-windows.ps1"
(
    cd "$package_dir"
    sha256sum "${files[@]}" test-touch48-windows.ps1 >SHA256SUMS
)
printf '触摸固件烧录包：%s\n' "$package_dir"
