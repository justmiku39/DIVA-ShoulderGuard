# DIVA ShoulderGuard · 四肩键单押冲突修复

[English](README.md) · [下载 v0.1.0](https://github.com/justmiku39/DIVA-ShoulderGuard/releases/tag/v0.1.0) · [键位示例](config.example.toml)

适用于 Windows 版《初音未来 Project DIVA MEGA39’s+》。如果你已用 MOAR MACROS 把 R1 设为 ○，但按 R1 还会触发 △□×○ 四键同按，这个插件可以在打歌时过滤原来的四键同按，保留面键和十字键，方便交接 HOLD。

**需要自备 MOAR MACROS 的 `macros.dll`。** 发布时[原仓库](https://github.com/vixen256/macros)返回 404，下载包不含第三方 DLL。如果你已在游戏里手动清空两个四键同按栏位，通常无需再装本插件。

## 安装

已验证的环境为 Windows x64、Steam 游戏 Build 11004484、[DIVA Mod Loader v0.0.16](https://github.com/blueskythlikesclouds/DivaModLoader/releases/tag/v0.0.16) 以及 2023 年 12 月的 MOAR MACROS。已测试的 `macros.dll` 的 SHA-256 见[英文说明](README.md#compatibility)。插件会检查模块版本信息及内部偏移，其他版本未经验证。

1. 完全退出游戏。找到已有 `macros.dll` 的 Mod 文件夹，把里面的 `config.toml` 备份到 mods 目录之外。
2. 从发布页下载 Windows 压缩包，解压到上述 Mod 文件夹。不要改游戏根目录中加载器的配置。
3. 要使用下表的示例布局，将 `config.example.toml` 复制为同目录下的 `config.toml`。若要手动合并，请改为 `dll = ["macros.dll", "ShoulderGuard.dll"]`，并把四个单押映射放在最前面，每个肩键和音符各用一次。
4. 保留游戏内的面键和十字键。解除肩键上另设的滑动、双押和三押。在 Steam 输入中保留四个独立的肩键，然后从 Steam 启动游戏。

| 肩键 | L1 | L2 | R1 | R2 |
| --- | --- | --- | --- | --- |
| 音符 | × 叉 | □ 方块 | ○ 圆圈 | △ 三角 |

**改键**　可选的 `DIVA-Shoulders.exe` 读取同目录的 `config.toml`。选择已有音符时会交换两个肩键。退出游戏后点「保存设置」，工具会先备份再写入。取消勾选会同时停用两个插件。工具只支持示例格式，额外的自定义映射请手动编辑。

**卸载**　退出游戏，从配置的 DLL 列表中移除 `ShoulderGuard.dll`，再将该文件移出目录即可单独卸载。恢复之前备份的配置可一并还原键位。

## 功能和验证范围

MOAR MACROS 提供单押输入。ShoulderGuard 确认 60–63 号位置对应四个独立肩键后，检查 36 和 37 号四键同按位置。只有单独绑定到肩键的位置会被过滤。键盘与手柄共用的位置会保留。游戏菜单仍可能显示四键同按。本插件不改存档、不改 HOLD 计分，也不自动打歌。

- 在练习模式检查过示例布局的判定列表。每个音符都保留了面键、十字键和独立肩键，两个冲突位置均已过滤。
- 离线测试遍历 24 种排列，每种 4,096 个按键状态，并模拟长按交接。尚未用实体手柄验证实际时序和 HOLD 计分。
- 可在练习模式用 ○ 接住 HOLD，先按住 R1，再松开 ○，观察计分是否继续，然后反向试一次。

**构建**　在 Windows x64 上安装 Zig 0.13.0 和 .NET Framework 4.x C# 编译器。在 PowerShell 中运行 `./build.ps1`，产物位于 `build/`。离线测试无须游戏文件。

感谢 DIVA Mod Loader 与 MOAR MACROS 的作者。可参考[社区关于单键映射的讨论](https://www.reddit.com/r/ProjectDiva/comments/1nue787/)。本项目为非官方社区插件。
