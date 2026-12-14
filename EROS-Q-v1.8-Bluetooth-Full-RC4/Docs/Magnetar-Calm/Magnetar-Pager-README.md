# Magnetar Pager · EROS Q Rockbox 4.0 Native

将 Rockbox 主菜单变成横向卡片。滚轮或上一曲、下一曲键用于翻页，播放键打开当前功能。相邻卡片会露出边缘，底部刻度标记当前位置。长按菜单键仍可打开当前功能的上下文菜单，短按电源仍可锁键和解锁。

## 安装

1. 备份 TF 卡上原有的 `.rockbox/rockbox.erosq`。本发布包适用于已运行 EROS Q Rockbox 4.0 Native 的设备。
2. 把 ZIP 内的 `.rockbox` 合并到 TF 卡根目录，并覆盖 `rockbox.erosq`。正常重启进 Rockbox。
3. 在「设置 → 主题设置 → 浏览主题」选择 `Magnetar`，或选 `Magnetar Calm` 使用静态卡片。短按菜单键即可回到主菜单。

更新发生在 TF 卡上，原厂固件、双启动引导、音乐文件和 CrankLab 目录继续使用原件。要恢复 Rockbox 主程序，关机并把备份的 `rockbox.erosq` 拷回 `.rockbox`。选择 `cabbiev2` 可以改回列表式主菜单。

## 重新编译

在 Linux 或 WSL 环境中准备 Rockbox 4.0 的 `mipsel-elf-gcc` 和源码，然后运行：

```sh
bash launcher/build.sh /path/to/rockbox-v4.0 /path/to/new-build /path/to/Magnetar-Rockbox-EROS-Q.zip
```

脚本在新目录中复制源码并编译 `erosqnative` 主程序。主题 ZIP 可按上一层的说明生成。修改的固件源码附在安装包中，未修改部分来自 [Rockbox 4.0](https://github.com/Rockbox/rockbox/tree/v4.0-final)。
