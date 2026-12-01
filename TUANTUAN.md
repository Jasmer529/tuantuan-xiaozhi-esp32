# 团团 · 小智单板双眼版（本地升级版）

当前固件版本：`2.5.3.1`。2026-11-30 修复联网自动覆盖定制固件的问题；2026-12-01 增加 GPIO48 触摸板型与三关节奏小游戏。独立仓库保留源码、可复现的配置基线和 `firmware/tuantuan-touch48-flash.zip`，不收录编译缓存与已下载的 ESP-IDF 组件。

本工程从随附的小智开发包继续开发，目标是 ESP32-S3 的 `bread-compact-wifi-s3cam`，使用 ST7789 LCD、320×240 横屏和 16 MB Flash。小智的配网、麦克风、语音对话和扬声器仍走现有流程。屏幕上的双眼由同一块主控绘制。

| 团团的状态 | 双眼表现 |
| --- | --- |
| 待机 | 双眼偶尔眨动，视线缓慢移动 |
| 正在连接 | 睁眼，微微上看 |
| 正在听 | 睁大双眼，视线回到正前方 |
| 等待回复 | 收到语音识别文字后稍微侧视，颜色转为淡紫。超过 6.5 秒还没开始播报时，回到聆听表情 |
| 正在播报 | 眼睑轻微起伏，并响应部分服务端情绪，如开心、惊讶和单眼眨眼 |

动画在板上用 LVGL 绘制。相机预览沿用原来的遮盖逻辑，配网和激活沿用原界面。等待回复是显示状态，语音协议没有增加新的状态。播报动画跟随小智的播报状态，眼睑起伏按固定节奏计算。唤醒改用 ESP-SR 的中文 MultiNet6 模型，板上识别四个词。随附的 `tuantuan-eyes-preview.png` 是主机上用 LVGL 渲染的六种状态预览。

## 联网与升级策略

- 配网、设备激活、获取 MQTT／WebSocket 对话连接配置正常保留。
- 服务器返回新固件时，跳过下载安装，继续激活和启动对话。
- 保留随包烧录的唤醒模型、四个唤醒词和显示资源；忽略原来保存在 NVS 中的资源下载地址，不清空配网信息。
- 固件与资源下载函数均拒绝在线写入；不提供 MCP 在线固件升级和资源下载地址设置工具。
- 后续升级请通过 USB 烧录确认过的新团团完整包。构建脚本自动启用 `CONFIG_LOCAL_UPDATES_ONLY=y`。

程序仍会联系原来的 OTA 服务取得激活及对话配置，这是正常行为。串口启动日志会出现 `Local updates only: loading installed assets`；若服务端有新固件，还会出现 `Local updates only: skipping server firmware`。

## 已核对的屏幕配置

原始工程和本版的屏幕硬件配置一致：ST7789，基础分辨率 240×320，在 `main/display/lcd_display.cc` 中旋转 90°，形成 320×240 横屏画布。屏幕引脚为 CLK=19、MOSI=20、DC=47、RST=21、CS=45、背光=38。无需测量屏幕英寸数。

USB 烧录优先使用板子的 UART／COM 接口，因为 GPIO19、20 已被屏幕占用。

## 唤醒词

| 说法 | 固件中的识别拼音 |
| --- | --- |
| 你好，团团 | ni hao tuan tuan |
| 团团 | tuan tuan |
| 团子 | tuan zi |
| 团宝 | tuan bao |

逗号是显示用的标点，你可以自然地说「你好团团」。原来的「你好小智」已经换下。这四条共用 35% 的初始识别阈值。单字「团」未列为唤醒词。配置文件是 `scripts/tuantuan-wake-words.json`。

## 在 Ubuntu 上构建

当前 WSL 工作区已安装 ESP-IDF v6.1。每次打开新终端后，在本项目根目录执行：

```bash
source scripts/activate-idf-wsl.sh
idf.py --version
bash scripts/build-tuantuan.sh
```

TTP223 接入 GPIO48 的触摸板型使用独立构建目录，命令为 `bash scripts/build-tuantuan-touch48.sh`。仓库中的完整烧录包是 [firmware/tuantuan-touch48-flash.zip](firmware/tuantuan-touch48-flash.zip)；解压后按包内说明烧录。接线和验收步骤见 [触摸板型说明](main/boards/bread-compact-wifi-s3cam-touch48/README.md)。

已有 ESP-IDF v6.1 时，直接加载该版本的 `export.sh`，然后运行构建命令。首次配置时，在终端执行：

```bash
sudo apt update
sudo apt install -y git wget flex bison gperf python3 python3-pip python3-venv \
  cmake ninja-build ccache libffi-dev libssl-dev dfu-util libusb-1.0-0
mkdir -p "$HOME/esp"
git clone --branch v6.1 --single-branch --depth 1 --recurse-submodules \
  --shallow-submodules https://github.com/espressif/esp-idf.git "$HOME/esp/esp-idf-v6.1"
(cd "$HOME/esp/esp-idf-v6.1" && ./install.sh esp32s3)
source "$HOME/esp/esp-idf-v6.1/export.sh"
idf.py --version
```

进入解压后的项目根目录，在同一个终端运行：

```bash
bash scripts/build-tuantuan.sh
```

脚本从版本化的 `scripts/tuantuan-config-base.conf` 生成 Linux 构建配置，并将资源路径指向随附的 `scripts/tuantuan-stock-assets.bin`。本机生成的 `sdkconfig` 不需要手工改。构建依赖由 ESP-IDF 从锁文件解析。如果设备侧环境访问组件仓库有困难，可以将原开发包中的同版本 `managed_components/` 复制到工程根目录。旧 `build/` 含 Windows 路径，Ubuntu 会重新生成构建目录。

## 烧录与验收

### 直接烧录仓库内的触摸固件

烧录前，先将板子的原固件完整备份到电脑并确认备份为 16777216 字节（16 MiB）。

仓库保留 `firmware/tuantuan-touch48-flash.zip`，内含触摸板型的应用、表情资源、分区表和校验文件。首次烧录或换唤醒词时，解压后执行完整烧录命令；将串口换成实际设备。

```bash
python3 -m zipfile -e firmware/tuantuan-touch48-flash.zip firmware
cd firmware/touch48
sha256sum -c SHA256SUMS
python -m esptool --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 write-flash @flash_args
```

若只需烧录、电脑没有 ESP-IDF，也可以在 Python 虚拟环境中安装 esptool 5，再运行上述命令。

```bash
python3 -m venv "$HOME/.venvs/tuantuan-flash"
source "$HOME/.venvs/tuantuan-flash/bin/activate"
python -m pip install 'esptool>=5,<6'
```

烧录命令按 `flash_args` 列出的地址写入各段，未执行整片擦除，避开了存放配网设置的 NVS 分区。

### 自行编译后烧录

下列命令构建并烧录 GPIO48 触摸板型及匹配的资源。先核对板型，再把串口替换成实际设备。

```bash
bash scripts/build-tuantuan-touch48.sh -p /dev/ttyUSB0 flash monitor
```

1. 启动后确认画面是横屏，并在待机十几秒内看到自然眨眼和视线移动。
2. 每次回到待机后，分别说「你好，团团」「团团」「团子」「团宝」，检查能否打开对话。再单独说「团」，并说几句日常语句，观察有无误唤醒。
3. 连续对话几轮，检查聆听、等待和播报表情是否随交流切换，声音是否正常。
4. 结束对话后确认表情回到待机。如果使用相机预览，检查预览结束后双眼恢复。
5. 连接 Wi-Fi 后重启至少两次，确认双眼和四个唤醒词仍保留；串口版本应为 `2.5.3.1`。
6. 待命时双摸进入三关节奏游戏，依次模仿 1、2、3 下，检查关卡、得分和倒计时；长摸退出，语音唤醒时游戏让出画面。
6. 首次使用仍需按屏幕和语音提示配网、激活。已保存且可连接的 Wi-Fi 可能直接重连，无需重新配网。

编译与主机验证结果见 `VALIDATION.md`。编译和模拟测试不能替代实体板上的收音、播报、屏幕与唤醒率验收。

双眼和动画代码位于 `main/boards/bread-compact-wifi-s3cam/tuantuan_display.cc` 和
`main/boards/bread-compact-wifi-s3cam/tuantuan_eye_motion.h`。
