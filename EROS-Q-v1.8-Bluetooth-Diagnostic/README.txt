EROS Q v1.8 蓝牙诊断版

适用范围
已经安装 Rockbox 双系统引导的 Aigo EROS Q v1.8。诊断仅在
Rockbox 引导程序报告 HW1 或 HW2 时尝试访问蓝牙串口。

使用方法
1. 把完整的 Rockbox 4.0 .rockbox 目录复制到备用 TF 卡根目录。
2. 解压本包，覆盖备用 TF 卡上的 .rockbox/rockbox.erosq。
3. 关机插卡，断开 USB，按平时的方法冷启动 Rockbox。
4. 从主菜单进入 System → Debug (Keep Out!) → EROS Q Bluetooth probe。
5. 拍下结果。若有多行，滚动至最底部拍下 HCI/LMP 版本。
6. 要回到日常使用，关机换回原卡。

诊断项目
Board 显示 Rockbox 检测到的硬件修订。
RX bytes、frames 和 UART errors 分别显示字节数、校验有效的帧数和串口错误位。
No SYNC reply 表示控制器没有完成 BCSP 同步。
No CONF reply 表示已同步，配置握手尚未完成。
No HCI reply 表示握手已完成，版本查询未得到响应。
HCI reply received 表示已收到版本命令的响应。HCI status 00 表示命令成功。
Manufacturer、HCI 和 LMP 字段均为十六进制。

本包只用于读取版本。没有配对和蓝牙音频功能，无需 ADB 或运行原厂更新程序。
已通过 MIPS 交叉编译及电脑上的握手和报文解析测试，等待 EROS Q 真机验证。

源码及构建
基础源码 https://github.com/Rockbox/rockbox/tree/v4.0-final
在 v4.0-final 源码根目录执行
    patch -p1 < rockbox-4.0-erosq-bluetooth-probe.patch
另建构建目录，在 PATH 中包含 Rockbox 的 mipsel-elf 工具链后执行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
产物 rockbox.erosq 放在备用 TF 卡的 .rockbox 目录。
