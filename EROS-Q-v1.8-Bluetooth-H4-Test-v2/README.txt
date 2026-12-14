EROS Q v1.8 Rockbox 蓝牙 H4 连接测试 v2

v2 修正 H4 扫描后显示为 BCSP 结果的错误，一并恢复 H4 流控引脚。
新版结果页标题为 H4 test v2。

适用于已安装双系统引导的 EROS Q v1.8 HW1，控制器版本 000A / 2031。
本版将原厂的射频参数和 H4 模式、3 Mbps 波特率临时加载到控制器 PSRAM。
普通探测、普通扫描及 RF scan 仍使用原有诊断流程。

1. 用本包的 .rockbox/rockbox.erosq 覆盖备用 TF 卡的同名文件。
2. 让耳机进入配对模式。拔掉 USB，关机后启动 Rockbox。
3. 打开 System → Debug (Keep Out!) → EROS Q Bluetooth H4 test。
4. 等扫描结束，在列表中选择你自己的耳机地址。按返回可取消。
5. 拍下结果页。若显示 ACL connected，测试会随后尝试断开连接。
   如果失败，请保留屏幕首行、PSRAM、H4 reset、HCI status 和 UART errors。
   如果列表中有其他设备，请用原厂系统确认耳机地址后再选。

只测试 H4 串口、扫描和经典蓝牙 ACL 连接。配对、加密和 A2DP 音频
留待后续步骤。电脑端已通过交叉编译、固件校验和协议模拟，等待真机验证。

基础源码 https://github.com/Rockbox/rockbox/tree/v4.0-final
原厂参数 EROS_Q编辑器/system/etc/csr8811.psr
H4 参考 https://github.com/bluez/bluez/blob/5.13/tools/hciattach.c
对基础源码应用 rockbox-4.0-erosq-bluetooth-h4-test-v2.patch，随后使用
Rockbox mipsel-elf 工具链在独立构建目录执行
    /path/to/rockbox/tools/configure --target=erosqnative --type=n
    make VERSION=4.0 "$PWD/rockbox.erosq"
