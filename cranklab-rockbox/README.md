# CrankLab EROS Q 移植验证 · Crank Paddle

这个示例使用 EROS Q 的 Rockbox 4.0 Native 自带的 Lua 插件。把整个 `cranklab-rockbox` 文件夹复制到 TF 卡根目录，启动 Rockbox，再从「文件」打开 `cranklab-rockbox/CrankLab.lua`。

| EROS Q 按键 | 操作 |
| --- | --- |
| 滚轮 | 转动虚拟摇柄，移动挡板 |
| 上一曲 / 下一曲 | 按住向左或向右移动挡板 |
| 播放 / 菜单 | 暂停或继续 |
| 返回 | 重新开始本局 |
| 短按电源 | 保存最高分并退出 |

Rockbox 适配层把游戏的 400 × 240 画面等比例缩放到 320 × 192。`games/crank-paddle/main.lua` 来自 CrankLab 的 ESP32 示例。为适配 Rockbox 的整数 Lua，游戏中的两处音效参数换成音量百分比和毫秒，音效由 Rockbox 的蜂鸣器接口播放。

最高分保存在同目录的 `crank-paddle-score.txt`。已在 EROS Q 模拟器验证启动、暂停、滚轮移动和存档读写。实体按键与实际声音待真机验证。

Music Box 1.1.4 使用编译好的 `main.pdz`。在 Rockbox 上运行它需要把 CrankLab 的 Lua 5.4.3 和 Playdate API 接入原生 `.rock` 插件，并适配 PDZ 加载、资源读写与 PCM 音频。本示例验证了这项移植所需的画面缩放和输入映射。
