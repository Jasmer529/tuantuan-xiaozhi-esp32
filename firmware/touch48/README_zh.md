# 团团 GPIO48 触摸验证固件

板型为 `bread-compact-wifi-s3cam-touch48`（ESP32-S3、16 MiB Flash）。TTP223 的 `IO/OUT` 接 `G48`，状态灯驱动已停用。短摸先短眨，再显示弧形微笑眼；长摸让双眼变宽、睁大并回弹。待命时双摸进入三关节奏模仿游戏；语音交互中双摸仍为眨右眼。困倦和熟睡逻辑尚未接入。

## 三关节奏小游戏

待命时快速摸两下启动，启动的两下不计入答题。屏幕依次显示 `LEVEL 1 / 3` 到 `LEVEL 3 / 3` 和当前 `SCORE`，双眼示范眨 1、2、3 下。看到 `YOUR TURN` 后，在 5 秒内按同样次数轻摸；触摸之间尽量间隔小于半秒。画面下方的圆点显示已摸次数，细条显示剩余时间。答对进入下一关，答错会重示范同一关，三关全对显示 `YOU WIN!`。长摸约 0.9 秒退出；说“你好团团”唤醒语音会立即结束本轮游戏，语音对话优先。

## 焊后立即测试

先断电检查三线与焊点，再接 TTP223：`VCC → 3V3`，`GND → GND`，`IO/OUT → 1 kΩ → G48`。通电后用万用表量 `VCC-GND` 约 3.3 V，`IO-GND` 在未摸时约 0 V、触摸时约 3.3 V。要试玩三关游戏，需先烧入本包的新版应用；之前只带触摸表情的固件不会显示游戏。

在 Windows PowerShell 中进入本目录，确认设备管理器中的串口号；若仍是 COM5，运行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\test-touch48-windows.ps1 -Port COM5 -Seconds 60
```

等双眼出现待命表情后，做一次轻摸、一次超过 1 秒的长摸、两次快速轻摸。串口应随触摸出现 `GPIO48 raw=1`，松手出现 `GPIO48 raw=0`；还会出现 `gesture=SHORT/LONG/DOUBLE`。双摸后应看到 `TuantuanGame: stage=ready`，依照屏幕示范试玩。**出现 `raw=1/0` 就可先确认模块输出到主板输入这条链路；手势和游戏日志是进一步的软件验收。**语音聆听、播报期间也接收手势表情，不打断对话。启动、配网等状态仍只报告原始电平。

若无 `raw=1/0`，先看模块 `IO` 电压是否切换；电压切换而串口不变时，断电检查信号线、电阻和 G48 焊点。若连 `IO` 也不变，先查 3.3 V 供电、地线及模块输出模式。完整接线说明见项目的 `main/boards/bread-compact-wifi-s3cam-touch48/README.md`。

## 需要重新烧录时

本包已包含语音交互、双眼表情和三关节奏游戏。对已经成功运行上一版触摸固件的板子，只更新 `0x20000` 的应用分区即可，保留 Wi-Fi 配置和现有表情资源；不要整片擦除。Windows 电脑需要 CH340 串口驱动和 esptool 5；在本目录执行，把 `COM5` 换成设备管理器显示的端口：

```powershell
py -m pip install --user esptool==5.7.0
py -m esptool --chip esp32s3 --port COM5 --baud 460800 write-flash 0x20000 .\xiaozhi.bin
```

WSL 只有在串口已转接给 WSL 时才能烧录。此时可加载本项目的 ESP-IDF 环境，在本目录执行：

```bash
source ../../scripts/activate-idf-wsl.sh
sha256sum -c SHA256SUMS
python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash 0x20000 ./xiaozhi.bin
```
