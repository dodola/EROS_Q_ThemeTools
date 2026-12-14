EROS Q v1.8 经典蓝牙扫描版

本包基于上一版 Rockbox 4.0 蓝牙诊断版，保留 Bluetooth probe 菜单。
HW1 已在真机读取控制器版本。新版扫描仍待真机验证。
扫描通过 HCI Inquiry 查找可发现的经典蓝牙设备，显示设备地址。
配对、音频输出和读取设备名称留待后续版本。

使用步骤
1. 用包内 .rockbox/rockbox.erosq 覆盖备用 TF 卡的同名文件。
   备用卡上应已有完整的 Rockbox 4.0 文件。日常 TF 卡继续用于正常启动。
2. 让耳机进入蓝牙配对模式，拔掉 EROS Q 的 USB 线，关机再启动 Rockbox。
3. 打开 System → Debug (Keep Out!) → EROS Q Bluetooth scan。
4. 等约 10 秒。记录 Scan 状态、Devices、Scan status 及 UART errors。
   Scan complete + Devices: 0 表示扫描已结束，未收到设备的发现响应。
   Scan timed out 或 Scan failed 时，状态码和 UART errors 可帮助定位原因。
5. 若要回到日常使用，关机换回原来的卡。

本版在电脑上验证了 BCSP 握手、扫描请求和应答、结果去重、零结果及错误。
包内补丁对 Rockbox v4.0-final 源码应用。
源码 https://github.com/Rockbox/rockbox/tree/v4.0-final
HCI 规范 https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-54/out/en/host-controller-interface/host-controller-interface-functional-specification.html

在源码根目录执行
    patch -p1 < rockbox-4.0-erosq-bluetooth-scan.patch
另建构建目录，将 mipsel-elf 工具链放入 PATH 并执行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
