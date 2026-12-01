#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_dir"

if ! command -v idf.py >/dev/null; then
    printf '请先加载 ESP-IDF 6.1 环境：source /path/to/esp-idf/export.sh\n' >&2
    exit 1
fi

touch48="${TUANTUAN_TOUCH48:-0}"
if [[ "$touch48" != 0 && "$touch48" != 1 ]]; then
    printf 'TUANTUAN_TOUCH48 只能设置为 0 或 1。\n' >&2
    exit 1
fi
if [[ "$touch48" == 1 ]]; then
    build_dir="$project_dir/build-tuantuan-touch48"
else
    build_dir="$project_dir/build-tuantuan-local"
fi
source_config="$project_dir/scripts/tuantuan-config-base.conf"
asset_file="$project_dir/scripts/tuantuan-stock-assets.bin"
defaults_file="$build_dir/tuantuan.sdkconfig.defaults"
wake_commands="$project_dir/scripts/tuantuan-wake-words.json"

if [[ ! -f "$source_config" || ! -f "$asset_file" || ! -f "$wake_commands" ]]; then
    printf '缺少团团构建配置基线、表情资源或唤醒词配置。\n' >&2
    exit 1
fi

mkdir -p "$build_dir"
python3 - "$source_config" "$asset_file" "$defaults_file" "$wake_commands" "$touch48" <<'PY'
import json
import pathlib
import sys

source, assets, defaults, wake_commands = map(pathlib.Path, sys.argv[1:5])
touch48 = sys.argv[5] == "1"
config = source.read_text(encoding="utf-8")
lines = config.splitlines()
required = {
    'CONFIG_IDF_TARGET="esp32s3"',
    'CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y',
    'CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM=y',
    'CONFIG_LCD_ST7789_240X320=y',
    'CONFIG_USE_DEFAULT_MESSAGE_STYLE=y',
    'CONFIG_FLASH_CUSTOM_ASSETS=y',
    'CONFIG_SR_MN_CN_MULTINET6_QUANT=y',
}
if missing := required.difference(lines):
    raise SystemExit("原始配置与本开发包板型不匹配：" + ", ".join(sorted(missing)))

asset_key = "CONFIG_CUSTOM_ASSETS_FILE="
asset_path = assets.as_posix()
if any(char in asset_path for char in ('"', "\\", "\n", ";")):
    raise SystemExit("请将工程移至不含引号、反斜杠、分号和换行的目录。")
if sum(line.startswith(asset_key) for line in lines) != 1:
    raise SystemExit("原始配置中应有且仅有一项自定义资源路径。")
# Use the first entry for the existing single-phrase fallback. The asset
# builder registers the whole list for the normal boot path.
primary = json.loads(wake_commands.read_text(encoding="utf-8"))[0]
if not primary.get("command") or not primary.get("text"):
    raise SystemExit("唤醒词配置缺少主唤醒词。")

overrides = {
    "CONFIG_CUSTOM_ASSETS_FILE": json.dumps(asset_path),
    "CONFIG_LOCAL_UPDATES_ONLY": "y",
    "CONFIG_USE_AFE_WAKE_WORD": "n",
    "CONFIG_USE_CUSTOM_WAKE_WORD": "y",
    "CONFIG_CUSTOM_WAKE_WORD": json.dumps(primary["command"], ensure_ascii=False),
    "CONFIG_CUSTOM_WAKE_WORD_DISPLAY": json.dumps(primary["text"], ensure_ascii=False),
    "CONFIG_CUSTOM_WAKE_WORD_THRESHOLD": "35",
}
if touch48:
    overrides.update({
        "CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM": "n",
        "CONFIG_BOARD_TYPE_BREAD_COMPACT_WIFI_CAM_TOUCH48": "y",
    })

# Generate defaults in the new build directory; leave the original config alone.
def config_key(line):
    return line.removeprefix("# ").split("=", 1)[0].split(" ", 1)[0]

seed_lines = [line for line in lines if config_key(line) not in overrides]
seed_lines.extend(
    f"# {key} is not set" if value == "n" else f"{key}={value}"
    for key, value in overrides.items()
)
seed = "\n".join(seed_lines) + "\n"
if not defaults.exists() or defaults.read_text(encoding="utf-8") != seed:
    defaults.write_text(seed, encoding="utf-8")
PY

if (( $# == 0 )); then
    set -- build
fi
idf.py -B "$build_dir" -D "IDF_TARGET=esp32s3" \
    -D "SDKCONFIG=$build_dir/sdkconfig" \
    -D "SDKCONFIG_DEFAULTS=$defaults_file" \
    -D "CUSTOM_WAKE_COMMANDS_FILE=$wake_commands" "$@"
