# LoneDecrypt

LoneDecrypt 是一款跨平台、完全离线的《辐射 76》（Fallout 76）核弹发射码预测工具，支持 Windows、Linux 与 Android。游戏内 Alpha / Bravo / Charlie 三座发射井的 8 位发射码每周轮换，本工具内置 2020–2026 年历史周期档案，无需联网、收集密码碎片或查询在线站点，即可按当前时刻或任意指定时刻（支持本机时区、UTC、UTC+08）直接推算三座发射井的发射码及置信度评估。

应用采用 RobCo 风格终端界面，支持自动刷新（每 30 秒及恢复前台时）、一键复制单井或全部代码、简体中文 / English 切换、CRT 扫描线开关，以及跳过开机动画直达代码页的极简启动模式。

## 预测原理

《辐射 76》自 2019 年初起按年度循环使用 52 组三发射井密码。给定一个 UTC 查询时刻，LoneDecrypt 只读取查询年份之前的历史到期记录，依次完成重置钟点对齐、按历法闰年模式对每组密码的年内位置作中位数投射，以及按来源年份过半数投票，输出三元组密码并按距周期起点的中位时长给出低、中、高三档置信度。

数学定义与计算步骤见 [预测原理](docs/principle.md)。

## 准确率

![LoneDecrypt 历史回测准确率](docs/accuracy.png)

下表为完整三发射井（Alpha / Bravo / Charlie）全码匹配的严格时间隔离回测结果（预测目标年份时仅使用此前年份的历史档案）：

| 回测口径 | 样本数 | 命中 | 不一致 | 弃权 | 命中率 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2025–2026 UTC 6小时网格（单一标签） | 2,593 | 2,569 | 9 | 15 | 99.1% |
| 2025–2026 UTC 中午（含冲突全量） | 699 | 680 | 15 | 4 | 97.3% |
| 2025–2026 UTC 6小时网格（含冲突全量） | 2,699 | 2,622 | 62 | 15 | 97.1% |
| 2022–2024 逐年滚动 UTC 中午（全量） | 1,107 | 1,000 | 91 | 16 | 90.3% |

- 2025–2026 年 6 小时全量网格包含 53 个原始档案存在双标签重叠的采样时刻（共 106 条样本，单一输出理论上限为 98.0%）；去除重叠后的单一标签命中率为 99.1%。
- 按置信度分档的 2025–2026 年单一标签周均命中率：高置信度（`≥24h`）为 98.4%–100.0%，中置信度（`12–24h`）为 98.9%–100.0%，低置信度（`<12h`，临近每周换码边界）为 95.2%–96.3%。

## 支持环境与推荐环境

### 运行环境

| 平台 | 支持环境 | 推荐环境 |
| --- | --- | --- |
| Windows | Windows 10 / 11 (x64) | Windows 11 x64，完整解压便携包后双击最外层的 `LoneDecrypt.exe` |
| Linux | x86_64 / ARM64 | 具备匹配 Qt 6.11.2 运行时的环境或官方 Release 归档（CI 基线为 Ubuntu 24.04） |
| Android | Android 9.0（API 28）及以上，ARM64 (`arm64-v8a`) | Android 12 及以上设备（Target SDK 36） |

### 源码构建环境

| 目标 | 必需工具与版本 | 推荐配置 |
| --- | --- | --- |
| 通用工具 | CMake ≥ 3.25、Ninja、支持 C++23 的编译器 | — |
| 桌面应用 | Qt 6.11.2（含 Qt Quick、Qt Quick Controls 2） | Linux：GCC 13+（部署运行时需 `patchelf`）；Windows：VS 2022 MSVC v143 + `msvc2022_64` |
| 离线核心库（无 GUI） | C++23 编译器、CMake ≥ 3.25、Ninja | Python 3.9+（可选，用于数据校验） |
| Android 应用 | 主机端与 Android 端 Qt 6.11.2、JDK 21、SDK 36、Build Tools 36.0.0、NDK `27.2.12479018` | Qt `android_arm64_v8a` 套件 |

## 复现与构建

### Linux 桌面

```sh
export Qt6_ROOT="$HOME/Qt/6.11.2/gcc_64"
export PATH="$Qt6_ROOT/bin:$PATH"
cmake --workflow --preset release
cmake --build --preset release --target run
```

### Windows x64（在 x64 Native Tools Command Prompt for VS 2022 中执行）

```bat
set "Qt6_ROOT=C:\Qt\6.11.2\msvc2022_64"
set "PATH=%Qt6_ROOT%\bin;%PATH%"
cmake --preset release -DCMAKE_INSTALL_BINDIR=.
cmake --build --preset release
ctest --preset release
cmake --install build/release
out\release\LoneDecrypt.exe
```

### Android ARM64 APK

```sh
sdkmanager "platform-tools" "platforms;android-36" "build-tools;36.0.0" "ndk;27.2.12479018"
export JAVA_HOME=/path/to/jdk-21
export ANDROID_SDK_ROOT=/path/to/Android/Sdk
export QT_HOST_PATH=/path/to/Qt/6.11.2/gcc_64
export QT_ANDROID_ROOT=/path/to/Qt/6.11.2/android_arm64_v8a
cmake --preset android-release
cmake --build --preset android-release
```

生成产物位于 `build/android-release/android-build-LoneDecrypt/LoneDecrypt.apk`。

### 仅构建离线核心并复现历史回测（无需 Qt）

```sh
cmake --workflow --preset core
./build/core/tests/expiry_tests history tests/data/nukaknights_utc.csv
```

## Credits 与致谢

- **[Nuka Knights](https://nukaknights.com/nuke-codes.html?nukecodes_months=120)**：提供 2020–2026 年历史核弹发射码与到期时间公开档案（含英/德双语页面用于核对显示时区 `America/New_York` / `Europe/Berlin`）。
- **[NukaCrypt](https://nukacrypt.com/) / u/waffle_cop**：《辐射 76》核弹码解算与发布社区，亦为 Nuka Knights 的上游数据来源。
- **[ぬかキャン / Vault76](https://vault76.info/archives/45628929.html)** 与 **r/fo76 社区**：提供 2025 年 9 月异常周的修正时间表与玩家实测记录，用于边界样本核查。
- **Liberation Mono Regular**：应用内置等宽字体，© 2010 Google Corporation、© 2012 Red Hat, Inc.，遵循 [SIL Open Font License 1.1](assets/fonts/OFL.txt)。
- **版权声明**：《辐射 76》（Fallout 76）及相关名称、设定归 Bethesda Softworks / ZeniMax Media 所有。LoneDecrypt 为非官方社区开源工具，与上述网站及权利方无隶属关系。
- 以及海内外的社区玩家们，感谢你们的贡献与分享，以及营造的友好游戏环境。

## 许可证

本项目原创代码与文档采用 [MIT License](LICENSE)。

分发包内包含的第三方组件继续遵循各自许可证（详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）：Qt 6 运行库采用 [GNU LGPL v3.0](LICENSES/LGPL-3.0-only.txt)，Liberation Mono Regular 字体采用 [SIL OFL 1.1](assets/fonts/OFL.txt)，Android APK 附带的 `libc++_shared.so` 采用 [Apache-2.0 WITH LLVM-exception](LICENSES/Apache-2.0-WITH-LLVM-exception.txt)。
