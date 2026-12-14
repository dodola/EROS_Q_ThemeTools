# Classic Blue · EROS Q Rockbox 主题

参考 iPod classic 的银灰状态栏、蓝色选中行和浅色播放页。适用于 320×240 的 EROS Q Rockbox 4.0 Native。显示专辑封面、曲目资料、已播与剩余时间，调整音量时进度区会短暂显示音量。

## 安装

1. 把 ZIP 里的 `.rockbox` 文件夹合并到 TF 卡根目录的 `.rockbox`。
2. 在 Rockbox 的「设置 → 主题设置 → 浏览主题」里选择 **Classic Blue**。

主题包可以和 Magnetar 系列同时安装。它使用 Rockbox 自带的菜单和按键操作。

## 构建

在 Linux 或 WSL 中准备 Rockbox 4.0 源码、Python 3 和 Pillow。在 Rockbox 源码的 `tools` 目录运行 `make convbdf`，然后执行：

```sh
python3 build.py /path/to/rockbox-v4.0 /path/to/build-output
```

主题外观的参考资料见 [Apple iPod classic 用户手册](https://cdsassets.apple.com/live/6GJYWVAV/user/ma1195_ipod_classic_160gb_userguide.pdf)。字体许可随包附带。
