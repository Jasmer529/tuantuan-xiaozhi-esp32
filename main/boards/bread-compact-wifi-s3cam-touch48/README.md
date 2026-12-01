# 团团 TTP223 触摸验证板型

本板型保持原 S3-CAM 的屏幕、相机和音频接线，单独将 GPIO48 用作 TTP223 数字输入。GPIO48 状态灯驱动在此板型中停用；原 `bread-compact-wifi-s3cam` 固件仍使用状态灯。板型标识为 `bread-compact-wifi-s3cam-touch48`。

## 接线

| TTP223 丝印 | S3-CAM/底板目标 | 线色建议 |
| --- | --- | --- |
| `VCC` | `3V3` | 红 |
| `GND` | `GND` | 黑 |
| `IO` / `OUT` | `G48`，中间串联约 1 kΩ | 蓝 |

TTP223 使用触摸时高电平、松手后低电平的瞬时模式，供电 3.3 V。底板焊孔先用万用表测通对应母座触点，再按 [完整焊接图与操作顺序](../../../docs/tuantuan-touch-plan_zh.md) 接线。**先断开 TTP223 烧录本固件，再断电插入三芯插头。**

## 构建与烧录

在项目根目录执行：

```bash
source scripts/activate-idf-wsl.sh
bash scripts/build-tuantuan-touch48.sh
```

构建产物在 `build-tuantuan-touch48/`。运行 `bash scripts/package-tuantuan-touch48.sh` 可把烧录所需文件复制到 [`firmware/touch48/`](../../../firmware/touch48/)；该目录有校验文件和独立烧录说明。烧录前先备份板上 16 MiB 原固件，并核对备份文件大小。将串口改成实际设备：

```bash
python -m esptool --chip esp32s3 --port /dev/ttyUSB0 read-flash 0 0x1000000 tuantuan-before-touch.bin
stat -c %s tuantuan-before-touch.bin
cd build-tuantuan-touch48
python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash @flash_args
```

备份文件应为 `16777216` 字节。首次烧录时，`flash_args` 会同时写入 bootloader、分区表、应用和表情资源。已经运行上一版触摸固件的板子可只把新版 `xiaozhi.bin` 写入 `0x20000`，原有资源和 Wi-Fi 配置会保留。

## 上板验收

1. 不接 TTP223，烧录触摸固件并确认屏幕、相机和语音基本功能仍正常。串口应出现 `GPIO48 input ready; status LED disabled`。
2. 断电插好三芯线束，上电测 TTP223 `VCC-GND` 约 3.3 V；未触摸时 `IO-GND` 约 0 V，触摸时约 3.3 V。
3. 串口应依次出现 `GPIO48 raw=1/0` 和 `gesture=SHORT/LONG/DOUBLE`。短摸约 320 ms 后确认，长摸约 900 ms 触发，双摸在第二次稳定按下时触发。短摸先短眨，再显示弧形微笑眼；长摸让双眼变宽、睁大并回弹，这两段约 3.2 秒。待命时双摸启动三关节奏小游戏。
4. 说“你好团团”进入语音交互后，再试三种手势：聆听和播报期间也应有 `gesture=` 日志及短暂表情，双摸仍为眨右眼，语音对话不会中断。启动、配网等状态不会派发手势。若没有原始电平变化，先断电检查线束和焊点；若有原始变化但无手势日志，检查触摸持续时间和 TTP223 输出模式。

小游戏规则与大屏提示见 [`firmware/touch48/README_zh.md`](../../../firmware/touch48/README_zh.md)。宿主状态机测试可在项目根目录运行：

```bash
g++ -std=c++17 -Wall -Wextra -Werror \
  main/boards/bread-compact-wifi-s3cam-touch48/tests/test_tuantuan_rhythm_game.cc \
  main/boards/bread-compact-wifi-s3cam-touch48/tuantuan_rhythm_game.cc \
  -o /tmp/tuantuan_rhythm_game_test && /tmp/tuantuan_rhythm_game_test
```

困倦和熟睡状态机尚未移入这版固件。
