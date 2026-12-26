# 珊瑚浅湾 CORAL_BAY_2 · Pocket Reef V30

基于 [Pocket Reef V30](https://github.com/gmchenn-sys/pocket-reef/tree/6a8c36c0b445444153b9deb9e3817e12dabf77d7)。许可见 LICENSE、THIRD_PARTY_NOTICES.md 和 licenses。对应 240×240 黑底画面，小鲨鱼、小丑鱼、黄长嘴蝶鱼、魔鬼鱼全部开启。速度 1.95 倍，大小 70%，8 个气泡，珊瑚、沙粒开启，水平镜像关闭。配置固定在 Bay.h，浏览器后续调整不会自动同步。模拟器的临时分数没有迁移。手机协议沿用 large、small、octopus、crab 四个标识，按上述顺序映射。

双击打开 `simulator.html` 可在本地预览。编译固件前请先阅读[复现构建](#复现构建)。

## 连敲和投喂

首次越过 0.15g 后，在低于 0.10g 的安静段持续 40ms 时判断一次敲击。两次起点至少相隔 150ms。单次短冲击跨度最多 70ms。一个振动段中 300ms 窗口内至少 5 个强样本，首尾相隔至少 80ms 才触发摇晃。队列可缓存 12 个事件。同时最多 16 颗食物。
食物下落速度 17–22 像素/秒，三条游鱼在 1.05–1.55 秒之间各自开始追食，魔鬼鱼仍在食物落到附近时参与。投喂后 1.30 秒内不结算吃食，摇晃仍会清除食物。串口 BAY bite 的 age 是食物从出现到被吃的动画秒数。电脑上可用 c++ -std=c++17 testTaps.cpp -o testTaps && ./testTaps 复测连敲识别。

## 传感器兼容修复

I²C 地址保持 0x68。本板实测 WHO_AM_I 读到 0x70，与 MPU-6500 一致，无法仅凭这个值鉴定芯片真伪。保留 WHO_AM_I 为 0x68 的 MPU-6050 分支，另为 0x70 设置独立加速度低通滤波寄存器 0x1D。启动回读量程确认 ±4g，保留加速度阈值。正常日志为 found 0x68 WHO=0x70 MPU6500-compatible +/-4g，随后应有 raw、dyn 和 peak。旧版串口日志中的 offline WHO=0x70 是识别限制导致的误报。

## 本次烧录

Arduino CLI 1.6.1，ESP32 Arduino 3.3.10，esptool 5.7.0。编译程序占 1,068,203 字节，静态内存 49,456 字节。应用文件大小为 1,068,352 字节。确认原分区及旧版应用后只更新 0x10000，未全擦。首次安装方式在后面。请勿将应用分段写到 0x0。

```sh
python -m esptool --chip esp32s3 --port "$PORT" -b 230400 write-flash 0x10000 firmware/aquarium.bin
```

串口 115200，每条命令回车结束。FEED 随机投一颗，SHAKE 惊鱼，STATE 查手机状态。串口测试绕过传感器采样和手势冷却。日志中 ray 是魔鬼鱼动作计时，flip 接近 1 表示贴壁，0 表示背部朝外。BAY bite id 从 0 到 3 依次对应四条鱼。实物已识别传感器，实测可触发投喂和惊鱼。手机跨屏仍待实测。

## 先只接屏幕

用 ESP32-S3 N16R8、1.54 英寸 ST7789 SPI 240×240、8 根母对母线和数据线。下表按本次照片与用户反馈整理，未逐根看过接好后的照片。每次改线先拔 USB，确认板子熄灭。看针旁小字，避免接到 5V。不要同时接两个 USB 口。

| 屏幕 | 开发板 | 线色 |
|---|---|---|
| GND | GND（TX 旁） | 黑 |
| VCC | 3V3 | 红 |
| BL | 另一个 3V3 | 橙 |
| SCL | 12 | 黄 |
| SDA | 11 | 绿 |
| RST | 8 | 蓝 |
| DC | 9 | 紫 |
| CS | 10 | 白 |

## 烧录与串口

以背面 COM 丝印定位。Mac 上用 `ls /dev/cu.*` 查找新出现的串口，将命令中的 PORT 替换为实际端口。先备份，关闭占用该端口的程序。四段写入会擦写所覆盖的扇区、替换旧程序和分区表。旧文件分区可能不可访问。本板原 NVS 到 0xEFFF，新布局从 0xE000 起会覆盖其中末尾一段。不要全擦。上游网页提供原版，互动版使用下方构建生成的四个文件。

在仓库根目录中用 Python 3 执行下列命令。首次备份另选未用过的文件名，保密保存。已做过校验备份则跳过 read-flash。

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install esptool==5.7.0
PORT=/dev/cu.usbmodemXXXX
python -m esptool --chip esp32s3 --port "$PORT" -b 230400 read-flash 0 ALL before.bin
shasum -a 256 -c SHA256SUMS
python -m esptool --chip esp32s3 --port "$PORT" -b 230400 write-flash --flash-mode dio --flash-freq 80m --flash-size 16MB 0x0 firmware/bootloader.bin 0x8000 firmware/partitions.bin 0xe000 firmware/boot_app0.bin 0x10000 firmware/aquarium.bin
python -m serial.tools.miniterm "$PORT" 115200
```

通常自动复位，无需按键。若一直 Connecting，按住 BOOT，短按并松开 RST，等 2 秒松开 BOOT，再重试。传输校验报错先改 115200，备份不完整时不要写入。成功时确认各段校验通过，串口监视器用 Ctrl+] 退出。想重看启动信息可在监视器打开后短按 RST。

预期日志示例（数字随运行变化）

```text
REEF_LINK_STABLE_V30 boot ...
[MPU] 0x68 SDA=4 SCL=5 tap=0.15g shake=0.32g count=5/300ms cooldown=150/2200ms
[MPU] 0x68 offline ... retry in 5s
CORAL_BAY alive frames=... uptime=...
```

只接屏幕时 offline 正常，frames 应持续增长。亮白、黑屏或画面静止时保留从 boot 到两次 alive 的日志和两端接线近照，断电后检查 SCL、SDA、CS、DC、RST。反复重启时发送从第一行到下次重启的日志。看到 PHONE_SAFE_FALLBACK 时先记录日志并检查供电。

## 鱼群显示正常后再加传感器

需 GY-521 MPU6050、SYB-170 和公对母、公对公跳线。先断电。面包板没有可读编号，孔组连通还未核实。保留屏幕信号线和地线。以下是电气关系，确认实物后再定孔位。

| MPU6050 | 连接 |
|---|---|
| VCC | 3V3，可将屏幕 VCC 改经已确认连通的同一组孔分电 |
| GND | 开发板另一处 GND，与 AD0 共用一组已确认连通的孔 |
| SCL | 5 |
| SDA | 4 |
| AD0 | GND，地址 0x68 |
| XDA、XCL、INT | 留空 |

每孔只插一根线。不要把原表两根线都放在 a3。不要接屏幕的同名 SCL/SDA。复核接线照片后再上电。启动时保持静止一秒。看到 found 0x68 后，raw 为三轴原始数值，±4g 下约 8192 单位/g。dyn 为扣除慢变重力后的强度，peak 是上次打印以来的最大值。持续 offline 时断电核对地址、供电、共地及 4/5 是否接反。传感器任务独立运行，失败后每 5 秒重试。

## 调试与手机

先固定传感器再采样。记录静放 10 秒、间隔 3 秒的 5 次轻敲、5 次短摇的数据。每轮只改 AquariumHome/Gesture.h 的一个数，重编译和复测。默认每约 10 ms 采样，前 60 个样本建立基线。

| 常量 | 初值 | 调整依据 |
|---|---|---|
| TAP_G | 0.15 g | 误触则调高，漏敲则调低，每次 0.02 g |
| TAP_MAX_MS | 70 | 敲击余振太长时略增 |
| SHAKE_G | 0.32 g | 轻敲误判为摇晃时略增 |
| WINDOW_MS | 300 | 摇晃采样窗 |
| SHAKE_COUNT | 5 | 窗内超过摇晃阈值的样本数，漏判可减 1 |
| TAP_COOLDOWN_MS | 150 | 两次敲击起点的最小间隔（毫秒） |
| SHAKE_COOLDOWN_MS | 2200 | 摇晃后屏蔽新事件的时间 |

TAP 出现后每次从随机横坐标掉落一颗食物，最先碰到食物的鱼得分。SHAKE 清空食物，惊鱼加速约 2.1 秒并平滑恢复。敲击太重可能触发摇晃，余振过长可能合并相邻的敲击。
手机连接 PocketReef，默认密码见 `AquariumHome/PhoneControl.h` 中的 AP_PASSWORD，保持连接无互联网的热点，用浏览器打开 http://192.168.4.1/ 并置于屏幕右侧，保持网页前台。手机互动异常时在串口输入 STATE 并回车，保存 PHONE_STATE 输出。

## 复现构建

Arduino CLI 1.6.1。按上游关闭 USB CDC On Boot，保留 COM 串口输出。Flash 16 MB，PSRAM OPI。手机网页已重新打包。电脑测试另需 Node.js、Python 3 和 C++17。

```sh
URL=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$URL"
arduino-cli core install esp32:esp32@3.3.10 --additional-urls "$URL"
arduino-cli lib install --no-deps "Adafruit ST7735 and ST7789 Library@1.11.0" "Adafruit GFX Library@1.12.6" "Adafruit BusIO@1.17.4"
python3 art.py
python3 AquariumHome/bundle_page.py
c++ -std=c++17 -IAquariumHome checkbay.cpp -o checkbay && ./checkbay > frames.rgb565
arduino-cli compile --jobs 6 --fqbn esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=default --output-dir build AquariumHome
mkdir -p firmware
CORE_DATA="$(arduino-cli config get directories.data)"
cp "$CORE_DATA/packages/esp32/hardware/esp32/3.3.10/tools/partitions/boot_app0.bin" firmware/
cp build/AquariumHome.ino.bootloader.bin firmware/bootloader.bin
cp build/AquariumHome.ino.partitions.bin firmware/partitions.bin
cp build/AquariumHome.ino.bin firmware/aquarium.bin
shasum -a 256 firmware/*.bin > SHA256SUMS
```

boot_app0.bin 使用同版本 Arduino 核心的 tools/partitions/boot_app0.bin。更新后重新执行四段烧录。不要把 aquarium.bin 单独写到 0x0。

