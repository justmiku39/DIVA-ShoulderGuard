# DIVA ShoulderGuard

[English](README.md) · [下载 v0.3.1 Windows 64 位版](https://github.com/justmiku39/DIVA-ShoulderGuard/releases/tag/v0.3.1) · [功能设置示例](ShoulderGuard.example.ini) · [键位示例](config.example.toml)

**肩键独立 HOLD 和 L2 / R2 连打优化**。这是 Steam 版《初音未来 Project DIVA MEGA39’s＋》的 MOAR MACROS 扩展。四个肩键各绑一个音符后，用 **DIVA-Feel.exe** 调整以下功能，不会改动键位。

- **肩键独立 HOLD**（练习用，默认关）。假设 R1 对应 ○。按着面键 ○ 的 HOLD 时，可以用 R1 补打下一枚 ○，原来的 HOLD 继续。反过来也可以。肩键与十字键同样适用，面键与十字键互按仍由原版处理。原键要保持按下，此功能可能影响加分。
- **扳机快速复位和防误松**（默认开）。有线 DS4 二代连打时，扳机回弹一部分就能再次触发。扳机本身按住 HOLD 时，需要更明显的松开动作，减少手指放松造成的中断。比如用默认参数从 255 回弹到 120 再按到底，普通连打会产生第二击，维持 HOLD 的扳机会保持按下。

## 与 MikuPadConfig 的区别

两个项目都能让肩键单押。**识别下一次按下**和**保留上一枚音符的 HOLD**是两个不同的判断。

| 需求 | ShoulderGuard v0.3.1 | MikuPadConfig v1.1 |
| --- | --- | --- |
| 设置肩键单押 | 通过 MOAR MACROS 配置，附带独立改键工具和四押过滤 | 在游戏内恢复 Switch 风格的手柄设置页，可直接为各个按键分配功能 |
| 按住时补打同音 | 新按下交给游戏判定。可另开独立 HOLD，保护肩键与面键或十字键之间的补打 | 会把另一实体键的按下识别成新一击。未确认是否同样保留已有 HOLD |
| 优化 L2 / R2 | 有线 DS4 二代可调初次触发、再次下压和复位回弹，另有 HOLD 防误松和测试工具 | 所查版本未列出同等的模拟扳机调节功能 |

对照依据为 MikuPadConfig 的[使用说明](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/mod/README.md#how-it-works)、[键位配置](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/mod/config.toml)和[补打处理代码](https://github.com/alexankitty/MikuPadConfig/blob/139cfe285e5f3c2fdc51a8f3e7bc71549e93af2e/src/play.cpp#L75-L90)。两套方案都会影响打歌时的手柄输入，未实测共存，建议分开使用。

**已有旧版时**，请退出游戏，把 Release 里的 Windows 压缩包解压到 `macros.dll` 所在目录。保留原有的 `config.toml` 和 `ShoulderGuard.ini`。压缩包只带示例配置。打开 **DIVA-Feel.exe** 即可调整功能，保存后下次启动游戏生效。

## 相比 v0.1.0 有哪些变化

原有的四押过滤现在可以关闭，另外增加了三个开关。新版 **DIVA-Feel.exe** 根据 Windows 显示语言提供中文或英文界面。它只读当前键位，只写入 `ShoulderGuard.ini`，修改已有设置时会先备份。旧版写明的选项会保留。

| 功能 | 首次安装 | 作用 |
| --- | --- | --- |
| 四押过滤 `QuadFilter` | 开 | 过滤单独绑在肩键上的原生四键齐按。保留键盘与手柄共用的绑定。 |
| 扳机快速复位 `Rapid` | 开 | 支持的有线 DS4 在 L2、R2 部分回弹后即可再次下压触发。关闭后使用游戏原生扳机输入。 |
| 扳机 HOLD 防误松 `HoldGuard` | 开 | 扳机承担 HOLD 时，要求更深的回弹才允许重新触发。只在快速复位开启时生效。 |
| 肩键独立 HOLD `Transfer` | **关** | 实验性练习选项。肩键与面键或十字键互相补打同一音符时，尽量保留原 HOLD。 |

多押中如有其他必要按键松开，或同帧无法区分按键来源，HOLD 仍可能结束。需要与原版成绩比较时请关闭独立 HOLD。未验证与 Switch 完全一致。DIVA-Feel 的“刷新计数”显示本次游戏中阻止同音取消的次数，不能当作命中数。退出游戏后计数清零。

## 首次安装

需要 Windows x64、Steam 游戏 1761390 的 **11004484** 构建、[DIVA Mod Loader v0.0.16](https://github.com/blueskythlikesclouds/DivaModLoader/releases/tag/v0.0.16) 和已有的 **MOAR MACROS**。开发时使用的是 2023 年 12 月版 `macros.dll`，其 SHA-256 为 `CBE3C84B59C3A56F621E57AB10642BE4E587B6EC14A39EF9C09EA85CCB1AA881`。其他版本未支持。[原仓库](https://github.com/vixen256/macros) 在检查时返回 404，本包不含该 DLL。

1. 退出游戏，将已有 Mod 文件夹备份到 `mods` 之外。把 Windows 压缩包解压到 `macros.dll` 所在目录。
2. 从头设置可用 [config.example.toml](config.example.toml) 作为这个 Mod 的 `config.toml`。示例为 L1 ×、L2 □、R1 ○、R2 △。保留自定义配置时，合并 `dll = ["macros.dll", "ShoulderGuard.dll"]`。前四个 override 应当各用一个肩键和一个不同的音符。无需改动加载器根目录配置。
3. 保留原有面键和十字键，清除肩键上冲突的滑条、双押和三押，Steam 输入中让四个肩键保持独立。关闭四押过滤时，也要自行清空冲突的四押。
4. 用 **DIVA-Feel.exe** 保存功能选项，也可以在没有 `ShoulderGuard.ini` 时复制 [ShoulderGuard.example.ini](ShoulderGuard.example.ini) 并改名。1 表示开，0 表示关。通过 Steam 启动游戏。

卸载时请退出游戏，从上述 DLL 列表移除 `ShoulderGuard.dll`，将该 DLL 移出 Mod 文件夹。若还想还原旧键位，再恢复自己的备份。

## 扳机手感和工具

快速复位仅适配单个通过 USB 连接的 DualShock 4 二代（`054C:09CC`）。启动前接好，先完全松开两侧扳机。未识别时沿用游戏本身的扳机输入，重新连接后请重启游戏。暂不支持蓝牙、其他 DS4 型号或 Xbox 手柄的模拟行程。

| 参数（0–255 行程单位） | 默认 | 范围 | 调小的效果 |
| --- | ---: | ---: | --- |
| 初次触发 Press | 32 | 16–96 | 轻按更容易触发 |
| 再次下压 Rise | 36 | 20–70 | 重新触发需要的下压行程更短 |
| 复位回弹 Travel | 72 | 48–115 | 普通连打需要的最大回弹行程更短 |

实际复位还取决于上一次按压的峰值和 HOLD 保护。两次游戏采样之间检测到的快速松开和再按，会分两次交付给游戏。过快的动作仍可能漏检。

- **DIVA-PadTest.exe** 在游戏外以约 60 Hz 对比原始和调整后的扳机次数。按空格清零并重读配置。它不能验证谱面命中和实际 HOLD 得分。
- **DIVA-Shoulders.exe** 单独修改示例格式的键位。选中已占用的音符会交换两个肩键。它的总开关会同时控制两个 DLL。只想改功能时请用 **DIVA-Feel.exe**。

## 兼容性和验证

额外的键位由 MOAR MACROS 提供。ShoulderGuard 在 60–63 号槽识别到四个不同肩键后才会过滤冲突的 36、37 号四押槽。游戏菜单仍可能显示旧绑定。独立 HOLD 先校验版本，再在运行时处理同音取消分支。正常计时、松手和其他更新仍交给游戏。插件不修改磁盘上的游戏程序或存档。

在 Windows x64 上使用 Zig 0.13.0 和 .NET Framework 4.x C# 编译器运行 `./build.ps1`。脚本校验固定版本的 [MinHook](https://github.com/TsudaKageyu/minhook/tree/c3fcafdc10146beb5919319d0683e44e3c30d537) 压缩包，把结果输出到 `build/`。离线构建可预先将对应压缩包放到 `build/minhook.zip`。详见[第三方许可](MinHook-LICENSE.txt)。

离线测试覆盖 24 套布局 × 4,096 种输入状态、576 种定向补打、多押、400 组回弹、16 种开关组合、设置保存和独立进程内的回调测试。v0.3.1 的实机打歌时序和得分尚未复测。

感谢 DIVA Mod Loader 和 MOAR MACROS 的作者。[社区关于额外键位的讨论](https://www.reddit.com/r/ProjectDiva/comments/1nue787/)。本项目由玩家制作，与 SEGA 或 Crypton Future Media 无隶属关系。
