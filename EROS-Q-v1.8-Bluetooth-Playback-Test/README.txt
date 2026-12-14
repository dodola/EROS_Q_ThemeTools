EROS Q v1.8 Rockbox 蓝牙音乐播放实测版

目标是已装双系统引导的 Aigo EROS Q v1.8 HW1，控制器版本 000A / 2031。
沿用之前真机出声的 3 Mbps H4、加密配对和 A2DP SBC 配置。
连接成功后，从 Rockbox 的正常音乐播放链路获取 PCM，
由 Rockbox DSP 重采样到 44.1 kHz，再实时编码为立体声 SBC。
即使源文件是 48 kHz 或更高，蓝牙会话也按 44.1 kHz 输出。

安装和测试
1. 用包里的 .rockbox/rockbox.erosq 覆盖备用 TF 卡上的同名文件。
   卡上应已有完整的 Rockbox 4.0。包仅覆盖内核文件。
2. 让耳机进入配对模式，拔掉 EROS Q 的 USB 线，关机后启动 Rockbox。
3. 进入 System → Debug (Keep Out!) → EROS Q Bluetooth playback。
   扫描结束后选择自己的耳机，等到 Connected. Play music normally.
4. 退出调试菜单，从 Files 或 Database 正常打开音乐。
   试连续播放 1 分钟，再试暂停、继续、切歌和音量。
5. 用同一调试菜单里的 EROS Q Bluetooth disconnect 断开。
   手动断开或蓝牙掉线会停止播放并恢复有线输出。要用有线继续，请重新开始播放。

会话信息
当前通过播放器的播放、暂停、切歌和音量控制操作。
不保存配对密钥，也没有自动重连或耳机按键控制。
原来的 H4 与 A2DP SBC 测试音仍可在断开音乐蓝牙连接后使用。
真机测试如果失败，请记录发生在哪一步以及页面上的状态和错误码。

验证
通过 MIPS 交叉编译、固件解包校验、预编码测试音流程回归、实时 PCM/SBC
模拟和独立 SBC 解码。暂停、恢复、掉线恢复有线输出在电脑端模拟通过。
连续音乐播放的音质、流畅程度、实际续航和耳机兼容性仍待真机验证。

源码和构建
基于 Rockbox v4.0-final https://github.com/Rockbox/rockbox/tree/v4.0-final
SBC 编码器来自 libsbc 2.1 https://www.kernel.org/pub/linux/bluetooth/sbc-2.1.tar.xz
包内补丁包含新增源码、编码器适配和原厂控制器参数。
在 Rockbox 源码根目录运行
    patch -p1 < rockbox-4.0-erosq-bluetooth-playback.patch
然后在单独的构建目录将 mipsel-elf 工具链加入 PATH 并运行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
