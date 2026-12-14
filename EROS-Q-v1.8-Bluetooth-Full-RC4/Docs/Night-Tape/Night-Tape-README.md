# Night Tape · EROS Q Rockbox 主题

深色磁带机主题。双卷轴播放时转动，暂停停在当前角度。长按下一曲或上一曲进入快进或快退时，卷轴会加速并按对应方向转动。卷轴动效使用 Rockbox 原生皮肤标签，帧率由播放页刷新决定。

## 安装

1. 把 ZIP 里的 `.rockbox` 合并到 TF 卡根目录的 `.rockbox`。
2. 在「设置 → 主题设置 → 浏览主题」选择 **Night Tape**。

适用于 EROS Q 的 Rockbox 4.0 Native，分辨率 320×240。可与其他主题同时安装，现有主程序和双启动引导可继续使用。

## 构建

在 Linux 或 WSL 中准备 Rockbox 4.0 源码、Python 3 和 Pillow。进入 Rockbox 源码的 `tools` 目录执行 `make convbdf`，再运行：

```sh
python3 build.py /path/to/rockbox-v4.0 /path/to/output
```

视觉参考 [Tanin Amoei 的磁带机设计](https://dribbble.com/shots/25203707-Music-Player-Daily-Ui-9)。磁带机背景和卷轴图由此项目的生成脚本绘制。字体许可见安装包。
