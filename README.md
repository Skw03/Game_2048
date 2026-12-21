# Game2048 —— 2048 数字合成

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Cocos2d-x](https://img.shields.io/badge/Cocos2d--x-4.0-brightgreen.svg)
![CMake](https://img.shields.io/badge/CMake-3.6%2B-orange.svg)
![Platform](https://img.shields.io/badge/Platform-macOS-lightgrey.svg)
![CodeStyle](https://img.shields.io/badge/Style-Google%20C%2B%2B-yellow.svg)

> **2026 年《程序设计范式》期末项目（选题一：2048 数字合成）**  
> 基于 **Cocos2d-x 4.0** 与 **C++17** 开发，采用 **MVC 分层解耦架构** 与 **策略模式（继承与多态）**，完整实现选题一全部基础功能及多项扩展功能。

---

## 目录

- [1. 项目简介与作者信息](#1-项目简介与作者信息)
- [2. 功能清单（对照课程验收标准）](#2-功能清单对照课程验收标准)
- [3. 系统架构与面向对象设计](#3-系统架构与面向对象设计)
- [4. 项目目录结构](#4-项目目录结构)
- [5. 开发环境与依赖版本](#5-开发环境与依赖版本)
- [6. 构建步骤与启动方式](#6-构建步骤与启动方式)
- [7. 操作说明与关卡规则](#7-操作说明与关卡规则)
- [8. 核心 C++ 特性应用](#8-核心-c-特性应用)
- [9. 游戏截图预览](#9-游戏截图预览)
- [10. 致谢、许可与 AI 辅助声明](#10-致谢许可与-ai-辅助声明)

---

## 1. 项目简介与作者信息

本项目是一款基于 Cocos2d-x 4.0 开发的 2048 数字合成游戏，提供**经典模式（支持 `2×2 ~ 10×10` 自定义棋盘尺寸）**与**固定棋盘挑战模式（顺序通关解锁）**两大核心玩法，并配备自动存档、本地 5 列排行榜与通用模态弹窗交互反馈。

| 作者姓名 | 学号 | 开发方式 | 负责范围 |
| :--- | :--- | :--- | :--- |
| 孙凯文 | 2356218 | 单人独立完成 | 全部模块（系统架构、纯 C++ 核心逻辑与持久化层、Cocos2d-x 全部场景界面与交互、CMake 构建配置及项目文档） |

---

## 2. 功能清单（对照课程验收标准）

### 基础功能（5 / 5 全部完成）
- [x] **棋盘与操作**：经典模式默认 4×4 棋盘，支持四方向滑动，界面实时显示棋盘、当前分数与中文状态提示；开局随机生成 2 个方块，有效移动后在随机空位按 90% / 10% 概率生成 `2` 或 `4`。
- [x] **合并与计分**：方块先沿移动方向紧缩，相同数字相遇合并；单个方块同一步最多参与一次合并（如 `[2, 2, 2, 2]` 向左滑动得 `[4, 4, 0, 0]`，加 `8` 分）；无效移动不加分也不生成新方块。
- [x] **胜利与终局判定**：首次达成 `2048` 弹出祝贺弹窗，支持选择“继续挑战”或“结束结算”；棋盘填满且四方向均无法移动时弹窗结算，支持“重新开始”与“返回菜单”。
- [x] **固定棋盘挑战模式**：内置 3 组预设挑战关卡，每关拥有明确的目标数字与有效步数上限，覆盖“无新方块残局解谜”与“确定性序列补块”两类规则，相同操作序列必得相同结果。
- [x] **存档与本地排行榜**：经典模式每步自动保存进度，关闭程序重启后可恢复棋盘与分数；正常结算后成绩写入本地排行榜（未完成或主动放弃不入榜），重启后可查看历史前 10 名。

### 扩展功能与体验亮点
- [x] **自定义棋盘尺寸**：进入经典模式前支持通过 `- / +` 自由调节 `2×2 ~ 10×10` 棋盘尺寸，网格布局、间距、字号与自动存档全面动态适配。
- [x] **多尺寸兼容排行榜**：展示“排名、棋盘尺寸、分数、最大块、时间”5 列，且向后兼容旧版 3 列榜单数据文件。
- [x] **挑战顺序解锁进度**：持久化记录通关进度，选关界面以**绿（已通关）/ 蓝（可挑战）/ 灰（未解锁）**三色直观区分，全通关后给出敬请期待提示。
- [x] **通用模态弹窗**：结算、挑战胜负与 2048 达标提示均通过顶层遮罩弹窗统一展示，弹出时自动拦截底层触摸与键盘误操作。

---

## 3. 系统架构与面向对象设计

### 3.1 MVC 分层与策略模式架构图
纯 C++ 核心逻辑层**零 Cocos2d-x 头文件依赖**，可脱离引擎独立编译验证。

```mermaid
flowchart TD
    subgraph ViewLayer["视图与交互层（Cocos2d-x）"]
        App["AppDelegate"]
        Menu["MenuScene（主菜单）"]
        Setup["ClassicSetupScene（尺寸设置）"]
        Select["ChallengeSelectScene（挑战选关）"]
        LB["LeaderboardScene（历史排行榜）"]
        GameUI["GameScene（游戏主界面与弹窗）"]
    end

    subgraph CoreLayer["核心逻辑与数据层（纯 C++17，零引擎依赖）"]
        Board["GameBoard（棋盘与核心算法）"]
        Spawner["TileSpawner（抽象基类 / 策略接口）"]
        Rand["RandomTileSpawner"]
        None["NoTileSpawner"]
        Seq["SequenceTileSpawner"]
        Level["ChallengeLevel（预设关卡与工厂方法）"]
        Save["SaveManager（存档 / 榜单 / 解锁进度）"]
    end

    App --> Menu
    Menu --> Setup --> GameUI
    Menu --> Select --> GameUI
    Menu --> LB
    Menu --> GameUI

    GameUI --> Board
    GameUI --> Level
    GameUI --> Save
    Select --> Level
    Select --> Save
    LB --> Save
    Board --> Spawner
    Level --> Spawner
    Rand -.继承.-> Spawner
    None -.继承.-> Spawner
    Seq -.继承.-> Spawner
```

### 3.2 关键设计亮点
- **封装**：`GameBoard` 隐藏 `cells_`、`score_`、`tile_spawner_` 等全部状态，仅暴露 `const` 只读访问器与受控的 `Reset()` / `Move()` / `StartChallenge()` 接口。
- **组合**：`GameScene` 组合 `GameBoard` 实现界面与逻辑分离；`GameBoard` 通过 `std::unique_ptr<TileSpawner>` 组合方块生成策略。
- **继承与多态（策略模式）**：`TileSpawner` 定义纯虚函数 `SpawnTile()`，3 个子类分别实现经典随机、残局无补块、确定性序列补块。若未来需新增方块生成规则，`GameBoard` 核心逻辑一行无需修改，只需扩展新的子类即可。

---

## 4. 项目目录结构

```text
Game2048/
├── CMakeLists.txt                  # CMake 跨平台构建脚本（启用 C++17）
├── .clang-format                   # Google C++ Style Guide 格式化配置
├── .gitignore                      # 忽略 build/、cocos2d 软链接与系统缓存
├── README.md                       # 项目说明文档
├── Resources/                      # 运行所需资源目录（字体等）
├── Classes/                        # 全部项目源代码
│   ├── AppDelegate.h / .cpp        # 程序入口与 480×720 竖屏窗口初始化
│   ├── GameBoard.h / .cpp          # [纯 C++] 核心棋盘模型、四方向合并算法与胜负判定
│   ├── TileSpawner.h / .cpp        # [纯 C++] 策略模式基类与 3 个多态生成子类
│   ├── ChallengeLevel.h / .cpp     # [纯 C++] 挑战关卡结构、3 组预设关卡与工厂方法
│   ├── SaveManager.h / .cpp        # [纯 C++] 存档、5 列排行榜与解锁进度文本持久化
│   ├── MenuScene.h / .cpp          # [视图] 主菜单场景
│   ├── ClassicSetupScene.h / .cpp  # [视图] 经典模式自定义尺寸调节场景
│   ├── ChallengeSelectScene.h/.cpp # [视图] 固定棋盘挑战三色选关场景
│   ├── LeaderboardScene.h / .cpp   # [视图] 历史前 10 名排行榜展示场景
│   └── GameScene.h / .cpp          # [视图] 自适应 N×N 棋盘渲染、键盘监听与通用弹窗
└── proj.ios_mac / proj.win32 / ... # Cocos2d-x 平台工程配置目录
```

---

## 5. 开发环境与依赖版本

| 项目 | 版本 / 说明 |
| :--- | :--- |
| **操作系统** | macOS（Apple Silicon `arm64`，编译目标为 `x86_64` 以兼容 Cocos2d-x 4.0 预编译库） |
| **编程语言** | C++17 |
| **编译器** | Apple Clang 21.0.0 |
| **构建系统** | CMake 4.5.1（最低要求 3.6+） |
| **游戏引擎** | Cocos2d-x 4.0（通过项目根目录 `cocos2d` 软链接引入） |
| **代码风格** | Google C++ Style Guide（`.clang-format`） |

---

## 6. 构建步骤与启动方式

> **路径无关说明**：本项目的全部源码与构建脚本均**不包含任何硬编码的本机绝对路径**。无论将项目克隆到任意目录，只需先进入项目根目录，均使用相对路径完成配置、编译与运行。

### 6.1 克隆仓库并关联本地 Cocos2d-x 4.0
仓库未包含体积较大的 Cocos2d-x 引擎源码。因为每台设备存放 `cocos2d-x-4.0` 的路径不同，首次构建前请任选以下一种方式将其关联到项目根目录下的 `cocos2d`：

- **macOS / Linux（推荐：创建软链接，将路径替换为你本机实际路径）**：
  ```bash
  git clone https://github.com/Skw03/Game_2048.git Game2048
  cd Game2048
  ln -s <本机_cocos2d-x-4.0_实际路径> ./cocos2d
  ```
- **Windows（PowerShell / CMD 创建目录联接，或直接复制）**：
  ```powershell
  git clone https://github.com/Skw03/Game_2048.git Game2048
  cd Game2048
  cmd /c mklink /J cocos2d "<本机_cocos2d-x-4.0_实际路径>"
  ```
  > 若不方便创建链接，也可直接将本地 `cocos2d-x-4.0` 文件夹拷贝至项目根目录并重命名为 `cocos2d`（该目录已在 `.gitignore` 中忽略，不会被 Git 追踪）。

### 6.2 编译构建（均在项目根目录下执行）

#### macOS（本机实测验证环境）
```bash
mkdir -p build && cd build
cmake .. -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON
cmake --build . -j$(sysctl -n hw.ncpu)
```

> **提示**：
> - 在 Apple Silicon (`arm64`) Mac 上必须保留 `-DCMAKE_OSX_ARCHITECTURES=x86_64` 与 `-DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON`，以正确链接 Cocos2d-x 4.0 预编译的 `x86_64` 静态依赖库；
> - 若使用 Intel Mac，可直接沿用上述命令（`x86_64` 为原生架构）。

#### Windows（Visual Studio 参考步骤）
```powershell
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022" -A Win32
cmake --build . --config Release
```
> **跨平台差异说明**：本项目主要在 macOS 下开发与测试。若在 Windows (MSVC) 环境下自行源码编译，请将 `Classes/SaveManager.cpp` 中的 POSIX 函数 `localtime_r(&now, &local_time)` 替换为 Windows 版 `localtime_s(&local_time, &now)`，并将界面字体 `"PingFang SC"` 替换为 `"Microsoft YaHei"`（或依赖系统默认中文字体回退）。

### 6.3 启动方式（按平台与当前目录）

- **macOS（Unix Makefiles，推荐）**：
  - 在 `build/` 目录下：`open ./bin/Game2048/Game2048.app`
  - 在项目根目录下：`open ./build/bin/Game2048/Game2048.app`
  - 也可直接在访达（Finder）中双击 `Game2048.app` 启动（运行所需资源已自动打包至 `.app/Contents/Resources/` 内，支持将整个 `.app` 包复制到其他同平台 Mac 上独立运行）。
- **macOS（Xcode 生成器）**：启动 `./build/bin/Game2048/Debug/Game2048.app` 或 `Release/Game2048.app`。
- **Windows**：运行 `.\build\bin\Game2048\Release\Game2048.exe`（或 `Debug\Game2048.exe`，需保持同级 `Resources/` 目录与相关 DLL 完整）。
- **Linux**：运行 `./build/bin/Game2048/Game2048`。

---

## 7. 操作说明与关卡规则

### 7.1 键盘快捷键
| 按键 | 功能 |
| :--- | :--- |
| `↑` / `↓` / `←` / `→` 或 `W` / `A` / `S` / `D` | 上 / 下 / 左 / 右滑动合并方块 |
| `R` | 重新开始当前经典对局 / 重玩当前挑战关卡 |
| `ESC` | 返回上一级界面（游戏内返回主菜单或挑战选关界面） |

### 7.2 预设固定棋盘挑战关卡
选关界面按颜色直观展示状态：**绿色 = 已通关**，**蓝色 = 可挑战**，**灰色 = 未解锁**。

| 关卡 | 目标数字 | 有效步数上限 | 方块生成规则（确定性） |
| :--- | :---: | :---: | :--- |
| **关卡 1** | `32` | `4 步` | 全程不生成新方块（`NoTileSpawner`） |
| **关卡 2** | `64` | `8 步` | 每步在首个空位依次补 `2`、`4`（`SequenceTileSpawner`） |
| **关卡 3** | `128` | `5 步` | 全程不生成新方块（`NoTileSpawner`） |

### 7.3 本地存档文件位置（自动适配不同设备）
程序运行时**不依赖固定盘符或用户名路径**，而是通过 Cocos2d-x 的 `FileUtils::getInstance()->getWritablePath()` 动态获取当前设备、当前登录用户的可写目录，且 `SaveManager` 同时兼容 `/` 与 `\` 路径分隔符：

| 运行平台 | 自动映射的默认可写目录 |
| :--- | :--- |
| **macOS** | `~/Documents/`（当前用户的“文稿”文件夹） |
| **Windows** | `%LOCALAPPDATA%\Game2048\`（或引擎分配的本地用户数据目录） |
| **Linux** | `~/.config/Game2048/`（或引擎分配的用户配置目录） |

该目录下会自动维护 3 个纯文本文件（删除对应文件即可重置对应记录）：
- `classic_save.txt`：经典模式未结束对局存档（支持任意尺寸恢复）
- `leaderboard.txt`：本地历史前 10 名排行榜（支持旧版 3 列格式自动兼容）
- `challenge_progress.txt`：挑战模式关卡解锁进度

---

## 8. 核心 C++ 特性应用

| C++ 特性 | 应用位置 | 解决的设计问题 |
| :--- | :--- | :--- |
| **继承与多态** | `TileSpawner` 抽象基类及 3 个 `override` 子类 | 策略模式解耦经典随机与挑战确定性生成规则，扩展新规则零侵入 |
| **智能指针（RAII）** | `GameBoard` 持有 `std::unique_ptr<TileSpawner>` | 自动管理多态对象生命周期，杜绝手动内存释放遗漏 |
| **STL 容器与算法** | `std::vector`、`std::reverse`、`std::sort`、`std::replace` | 动态棋盘存储、四方向统一合并逻辑复用、排行榜降序排序 |
| **异常处理** | `GameBoard::Reset` / `StartChallenge` / `LoadState` 抛出 `std::invalid_argument` | 校验非法棋盘尺寸与损坏的存档数据，保证内部状态始终合法 |
| **现代 C++17 特性** | `enum class`、`constexpr`、Lambda、`std::function`、`std::move`、`static_cast` | 强类型方向枚举、通用弹窗与菜单回调解耦、减少容器拷贝与安全类型转换 |

---

## 9. 游戏截图预览

| 主菜单界面 | 经典模式对局 |
| :---: | :---: |
| <img src="docs/images/Menu.png" width="260" /> | <img src="docs/images/Classic.png" width="260" /> |

| 固定棋盘挑战 | 历史排行榜 |
| :---: | :---: |
| <img src="docs/images/challenge.png" width="260" /> | <img src="docs/images/leaderboard.png" width="260" /> |

---

## 10. 致谢、许可与 AI 辅助声明

- **第三方引擎**：本项目基于开源游戏引擎 [Cocos2d-x 4.0](https://github.com/cocos2d/cocos2d-x)（MIT License）构建，未使用第三方图片或音频素材。
- **AI 辅助开发声明**：按照课程说明要求，本项目在架构设计、代码审查、配色方案与文档整理过程中使用了 AI 编程助手辅助，具体涉及模块与完整 AI 对话记录将随期末项目文档一并提交。
