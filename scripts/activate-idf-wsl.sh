#!/usr/bin/env bash

if [[ "${BASH_SOURCE[0]}" == "$0" ]]; then
    printf '请在 Bash 中执行：source scripts/activate-idf-wsl.sh\n' >&2
    exit 1
fi

_tuantuan_workspace="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
_tuantuan_local_idf="$_tuantuan_workspace/.tools/esp-idf-v6.1"
if [[ -n "${IDF_PATH:-}" && -f "$IDF_PATH/export.sh" ]]; then
    _tuantuan_idf="$IDF_PATH"
elif [[ -f "$_tuantuan_local_idf/export.sh" ]]; then
    _tuantuan_idf="$_tuantuan_local_idf"
else
    _tuantuan_idf="$HOME/esp/esp-idf-v6.1"
fi
if [[ ! -f "$_tuantuan_idf/export.sh" ]]; then
    printf '未找到 ESP-IDF 6.1；请设置 IDF_PATH 或安装到 %s\n' "$_tuantuan_idf" >&2
    unset _tuantuan_workspace _tuantuan_local_idf _tuantuan_idf
    return 1
fi

if [[ "$_tuantuan_idf" == "$_tuantuan_local_idf" ]]; then
    export IDF_TOOLS_PATH="$_tuantuan_workspace/.tools/espressif"
    export IDF_COMPONENT_CACHE_PATH="$IDF_TOOLS_PATH/component-cache"
    export LD_LIBRARY_PATH="$_tuantuan_workspace/.tools/idf-host/usr/lib/x86_64-linux-gnu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
    export PATH="$_tuantuan_workspace/.tools/idf-host/usr/bin:$PATH"
fi
if ! source "$_tuantuan_idf/export.sh"; then
    unset _tuantuan_workspace _tuantuan_local_idf _tuantuan_idf
    return 1
fi
unset _tuantuan_workspace _tuantuan_local_idf _tuantuan_idf
