# Magnetar Launchers · EROS Q Rockbox 4.0 Native

用滚轮或上一曲、下一曲键切换功能，按播放键打开。短按电源可锁键和解锁。不同主题共用同一个 Rockbox 主程序。

- **Magnetar Flow** · 深色封面流，两侧封面带透视倾斜，底部有短倒影。
- **Magnetar Grid** · 浅色专辑墙，一屏最多显示八项，蓝色选框跟着滚轮移动。
- **Magnetar Deck** · 深色播放器侧栏，左侧显示封面，右侧滚动浏览功能。

初版台式卡片仍在 `Magnetar` 和 `Magnetar Calm` 里，后者使用静态卡片。

## 安装

1. 将喜欢的主题 ZIP 内的 `.rockbox` 合并到 TF 卡根目录。三个主题包可同时安装，也可任选一个。在 Rockbox 4.0 Native 上可直接应用配色、菜单外观和播放页。
2. 要启用封面流、专辑墙或侧栏动画，先备份原有的 `.rockbox/rockbox.erosq`，再从单独的 `Magnetar-Launcher-Core-EROS-Q.zip` 覆盖这个文件。三个主题只共用这一次更新。
3. 重启进入 Rockbox。在「设置 → 主题设置 → 浏览主题」选择 `Magnetar Flow`、`Magnetar Grid` 或 `Magnetar Deck`。短按菜单键回到主菜单。

更新发生在 TF 卡上，原厂固件、双启动引导、音乐文件和 CrankLab 目录继续使用原件。要恢复 Rockbox 主程序，关机并把备份的 `rockbox.erosq` 拷回 `.rockbox`。选择 `cabbiev2` 可以改回列表式主菜单。

## 重新编译

在 Linux 或 WSL 环境中准备 Rockbox 4.0 的 `mipsel-elf-gcc`、源码和 Python 3 Pillow，然后运行：

```sh
bash launcher/build.sh /path/to/rockbox-v4.0 /path/to/new-build /path/to/Magnetar-Rockbox-EROS-Q.zip
```

脚本在新目录中复制源码并编译 `erosqnative` 主程序，然后在 `packages` 生成三个主题包和一个共用主程序包。基础主题 ZIP 可按上一层的说明生成。修改的固件源码附在主程序包中，未修改部分来自 [Rockbox 4.0](https://github.com/Rockbox/rockbox/tree/v4.0-final)。
