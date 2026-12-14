# Magnetar · EROS Q Rockbox 主题

适用于 EROS Q 的 Rockbox 4.0 Native，屏幕分辨率 320×240。主题包含播放页、系统菜单外框、专辑封面缺省图和支持中文的字体。播放页显示进度、时间、电量、播放状态、曲序和音量。

## 安装

1. 解压 ZIP，把里面的 `.rockbox` 文件夹合并到 TF 卡根目录现有的 `.rockbox` 中。系统隐藏文件夹时，先在文件管理器里开启隐藏项目显示。
2. 进入 Rockbox，在「设置 → 主题设置 → 浏览主题」选择 `Magnetar`。
3. 播放歌曲即可看到新播放页。想切回默认主题时，在同一菜单选择 `cabbiev2`。

如果想用横向卡片主菜单，安装 [Magnetar Pager](launcher/README.md)。

## 重新生成

在 Linux 或 WSL 安装 Python 3 和 Pillow，并在 Rockbox 4.0 源码目录的 `tools` 中运行 `make convbdf`。随后运行：

```sh
python3 build.py /path/to/rockbox-v4.0 /path/to/new-output
```

生成脚本默认从系统 DejaVu Sans Bold 光栅化主题标记，可通过 `--wordmark-font` 指定字体文件。Unifont 和 Terminus 来自 Rockbox 源码，分发包附带字体许可。
