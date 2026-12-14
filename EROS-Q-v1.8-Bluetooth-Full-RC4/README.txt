EROS Q v1.8 Rockbox 4.0 蓝牙候选版 RC4

适用机型
已安装双系统引导的 Aigo EROS Q v1.8 HW1。此前 3 Mbps H4、
射频扫描、SBC 测试音与普通音乐播放已在此机型上实际出声。
此包更新 TF 卡上的 Rockbox。

安装
• Full-RC4 适合新备用卡。把包中的 .rockbox 目录解压至卡根目录。
  包含基础 Rockbox 4.0 文件、7 套自制主题及集成 Magnetar 动画启动器。
• Update-RC4 适合已有完整 Rockbox 4.0 的卡。只覆盖 .rockbox/rockbox.erosq。
  该主程序与 Full-RC4 完全相同。配对记录在 .rockbox/bluetooth.dat。
• RC4 修复蓝牙播放时修改有线采样率、断开后仍沿用旧值的问题。
• 关机后插卡启动 Rockbox。恢复日常系统时，换回原卡。
  旧版单独的 Magnetar Launcher Core 会覆盖蓝牙主程序，请使用这版集成的启动器。

蓝牙
进入 Settings → Bluetooth。支持扫描配对、已配对列表、开机重连、
掉线重试、可选自动续播、忘记设备、SBC 输出及兼容耳机的 AVRCP 播放、
暂停和前后曲。耳机可主动建立 AVRCP 连接，Rockbox 也会在后台尝试。
配对扫描会优先显示耳机广播的名称，地址可用于区分同名设备。
Playback statistics 显示已发送音频时长、PCM 空读、延迟发送、发送卡住、
连接中断、成功恢复、UART 错误位和按键计数。每次手动或开机新建连接清零，
同一会话掉线恢复时继续累计。
主题作者可在 WPS 或 SBS 用 %?bT<BT|> 显示蓝牙已连接状态。

真机验收
1. 保存一副耳机后，关机重启验证免配对；开机自动重连默认需手动开启。
2. 连续播至少 60 分钟，覆盖熄屏、锁键和曲目自动切换。
3. 试暂停、继续、快进、上下曲，检查有线与蓝牙输出的实际音量。
4. 播放时将耳机放回盒中再取出，检查掉线暂停、恢复原位置和有线回退。
5. 在耳机上操作播放、暂停和上下曲，确认每次只执行一次。
   可在蓝牙连接期间修改有线采样率，断开后确认新值生效。
6. 若发生异常，记录时间、操作和 Bluetooth → Playback statistics 结果。
   可记录测试前后电量和统一音量，供后续续航和码率比较。

主机验证
已交叉编译 MIPS 固件。模拟调度发送 1,240,544 个实时编码的 SBC 帧，
覆盖暂停、重连和 RTP 序号回绕。额外模拟验证了 AVRCP 双向建链、同时发起、
超时后的回应以及扩展扫描名称。自制主题 WPS 和 SBS 已通过 Rockbox
校验器，主题资源保持与原合集逐文件一致。真机连续性、重连、耳机按键
和续航是 RC4 之后的发布验收。44.1 kHz SBC 为当前基线。音乐播放优先选择立体声和 bitpool 29，
按耳机能力回退到联合立体声或较低 bitpool。Playback statistics 会显示实际配置。
主机已验证联合立体声协商、编码，并用独立解码器验证输出。

源码
基础 Rockbox v4.0-final https://github.com/Rockbox/rockbox/tree/v4.0-final
libsbc 2.1 https://www.kernel.org/pub/linux/bluetooth/sbc-2.1.tar.xz
包内补丁包含 HW1 蓝牙、Magnetar 启动器和播放统计。
在基础 Rockbox 源码根目录应用 Docs/Bluetooth/rockbox-4.0-erosq-bluetooth-rc4.patch。
在独立目录将 mipsel-elf 工具链加入 PATH 后执行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
