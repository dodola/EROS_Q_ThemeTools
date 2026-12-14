EROS Q v1.8 蓝牙射频对照测试

适用于已安装双启动的 EROS Q v1.8 HW1。RF scan 在控制器确认
Manufacturer 000A、HCI revision 2031、LMP subversion 2031 后，
将原厂 v1.8 的 25 项补丁和射频参数写入控制器 PSRAM。
配置在控制器断电后失效，保留当前地址、名称、串口模式、波特率和 PCM 设置。

1. 用包内 .rockbox/rockbox.erosq 覆盖备用 TF 卡的同名文件。
2. 让耳机进入配对模式，拔掉 USB，关机后启动 Rockbox。
3. 打开 System → Debug (Keep Out!) → EROS Q Bluetooth RF scan。
4. 看 PSRAM、After reset、Devices、Scan status 和 UART errors。
   PSRAM 25/25 表示控制器确认接收所有参数。
   After reset: HCI OK 表示重启后收到了 HCI 响应。
   如加载中断，请记录 Key XXXX status 或 No reply for key XXXX。
   设备地址可以遮住。
5. 要回到日常使用，关机换回原卡。

原 Bluetooth probe 和 Bluetooth scan 菜单也可用。此版只做扫描对照。
已通过交叉编译、固件校验和电脑端协议测试，真机射频结果待验证。

基础源码 https://github.com/Rockbox/rockbox/tree/v4.0-final
BCCMD 参考 https://github.com/bluez/bluez/blob/5.13/tools/csr_bcsp.c
参数来源原厂 EROS_Q编辑器/system/etc/csr8811.psr。
在基础源码根目录执行
    patch -p1 < rockbox-4.0-erosq-bluetooth-rf-scan.patch
随后在独立构建目录，将 mipsel-elf 工具链加入 PATH 并执行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
