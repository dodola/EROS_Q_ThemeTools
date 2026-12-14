EROS Q v1.8 Rockbox A2DP SBC 测试版

适用于已有双系统引导、前一版 H4 连接测试通过的 EROS Q v1.8 HW1。
蓝牙控制器需要报告 Manufacturer 000A、HCI revision 2031 和
LMP subversion 2031。沿用由原厂数据得到的 27 项 PSRAM 参数，
使用 3 Mbps H4。控制器断电后会丢弃这些参数。

使用步骤
1. 用包内 .rockbox/rockbox.erosq 覆盖已有完整 Rockbox 4.0 的备用卡上的同名文件。
2. 让自己的耳机进入配对模式。拔掉 USB，关机后启动 Rockbox。
3. 进入 System → Debug (Keep Out!) → EROS Q A2DP SBC test。
4. 扫描结束后选择自己耳机的地址。此操作开始 SSP Just Works 配对。
5. 成功协商后，耳机应响约 1.6 秒的 660 Hz 测试音，然后自动断开。
6. 记录是否听到声音。若失败，拍下首个状态、Stage code（如有）及下面的结果。
   A2DP Sink: OK 代表通过 SDP 确认了 Audio Sink 服务。
   AVDTP Start: OK 代表耳机接受了流启动。
   SBC frames: 551/551 和 SBC test sent 代表主机送完了预编码的音频帧。
   最终是否出声需要耳机侧确认。

本次测试只支持选择后的 Just Works 配对。Rockbox 不保存密钥，
耳机端可能保留配对记录。支持固定的 44.1 kHz 立体声 SBC 测试音，
音乐库播放、重连和其他编解码器留待后续版本。

验证
MIPS 交叉编译及固件、归档校验通过。电脑端模拟覆盖加密后的 SDP、AVDTP、
SBC 流和错误分支，已独立解码测试音。等待 EROS Q 真机出声验证。

源码
Rockbox v4.0-final https://github.com/Rockbox/rockbox/tree/v4.0-final
Bluetooth SIG A2DP https://www.bluetooth.com/specifications/specs/advanced-audio-distribution-profile-1-4/
在源码根目录套用包内 rockbox-4.0-erosq-a2dp-sbc-test.patch。
在独立的构建目录将 Rockbox mipsel-elf 工具链加入 PATH 后运行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"

原厂参数从 EROS_Q编辑器/system/etc/csr8811.psr 提取。
预编码的测试音数据已在补丁的 erosq-bt-tone.h 中。
