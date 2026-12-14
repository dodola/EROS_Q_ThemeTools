# CrankLab for Rockbox Native · Music Box 1.1.4

目标为 EROS Q 的 Rockbox 4.0 Native（`erosqnative`，目标 ID 116，插件 API 273）。插件运行附件中的原版 PDX，使用 CrankLab 的 Lua 5.4.3、轻量 Playdate API 和按需加载的 PDZ 读取器。

## 安装和按键

把发布包内的 `CrankLab` 目录放在 TF 卡根目录，从 Rockbox 的「文件」打开 `/CrankLab/cranklab.rock`。插件从 `/CrankLab/games/music_box_1.1.4.pdx` 加载游戏。存档位于 `/CrankLab/saves/com.tizianzeltner.musicbox`，更新插件时保留这个目录。

| EROS Q 控件 | Playdate 操作 |
| --- | --- |
| 上一曲 / 下一曲 | 左 / 右 |
| 音量加 / 减 | 上 / 下 |
| 播放 / 返回 | A / B |
| 滚轮正转 / 反转 | 摇柄每格 +12° / −12° |
| 短按电源 | 正常退出并关闭存档 |

Rockbox 的音乐播放会在插件启动时停止。插件使用音频缓冲区作为 Lua 和游戏资源的堆，通过 Rockbox 的播放混音通道提交 44.1 kHz 双声道 PCM。通道沿用 Rockbox 的总音量和输出选择。PCM 回调停滞约一秒后，插件会在游戏线程上重启通道。退出时恢复进入游戏前的 Rockbox 混音采样率。

已覆盖 Music Box 用到的 Playdate PDA 样本、音符合成和音序轨道。其他游戏需要分别验证，例如采用额外音频格式、原生 ARM 扩展或当前轻量后端缺少的 SDK API 的游戏。

## 重新编译

在 Linux 或 WSL 中使用 Rockbox 4.0 的 `mipsel-elf-gcc`（GCC 4.9.4）。`build.sh` 在独立目录暂存源码，保留 CrankLab 和 Rockbox 的工作树。`CRANKLAB_UE5_PLAYDATE` 指向附件仓库的 `outputs/ue5-playdate`，`BUILD_DIR` 指向一个新目录。Rockbox `make` 使用的路径应避免空格。

先用 [Newlib 3.3.0 源码包](https://sourceware.org/pub/newlib/newlib-3.3.0.tar.gz) 构建裸机 libc 和 libm。脚本会核对源包的 SHA-256，并将 MIPS 的 `_impure_ptr` 放在 Rockbox 插件能正常访问的段中。

```sh
bash build-newlib.sh /path/to/newlib-3.3.0.tar.gz /path/to/newlib-build
bash build.sh /path/to/rockbox-v4.0 /path/to/outputs/ue5-playdate \
    /path/to/build /path/to/newlib-build/prefix/mipsel-elf
```

产物在 `/path/to/build/build/apps/plugins/cranklab.rock`。把最后一个参数换成 `sim` 可以构建采用 Rockbox PCM 的 SDL 模拟器插件，换成 `sim-sdl` 可以用系统 SDL2_mixer 做对照。模拟器需要以 `CRANKLAB_SIM_ROOT` 指向虚拟 TF 卡里 `CrankLab` 目录的绝对路径。可选的 `CRANKLAB_PROBE_DIR` 保存原始 400×240 单色帧。

排查真机无声时，可以设置 `CRANKLAB_AUDIO_DIAG=1` 并使用新构建目录。将产物另存为 `/CrankLab/cranklab-audio-diag.rock`。诊断版启动时通过游戏的 PCM 通道播放一声测试音，按菜单键可以重播。短按电源退出后可读取 `/CrankLab/audio-diagnostic.txt`。日志记录输入、样本加载和播放、混音峰值及 PCM 回调，游戏峰值排除测试音。
