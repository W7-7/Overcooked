# 限时餐厅（Overcooked）

2026 年《程序设计范式》期末项目 · 选题二 · C++ / Cocos2d-x 4.0

玩家需要在规定时间内，根据订单完成取料、切配、烹饪、装盘和交付，合理规划移动路线与加工顺序。你可以独自掌勺，也可以和队友共用一把键盘：一人看火，另一人备菜，忙不过来时还能把切到一半的番茄交给队友。倒计时结束时，最终得分达到关卡目标即通关。

[开始游戏](#play) · [Windows 构建](#build) · [独立测试](#tests) · [项目文档](#docs)

![第一关初级厨房，开局有沙拉和煎肉两张堂食订单](docs/images/gameplay/level1.png)

<a id="play"></a>

## 开始游戏

已有 Windows 游戏包时，完整解压后运行 `Overcooked.exe`，保留同目录下的 DLL 和 `Resources/`。从源码开始请先按下方的 [Windows 构建步骤](#build) 生成程序。

### 第一单：做一份沙拉

1. 按 **F1 → 1 → Enter**，进入第一关单人模式。靠近并面向目标工位，按 **E** 交互。
2. 取一份生菜放到切菜台，空手再按 **E** 开始切菜。切好后取一只干净盘，端着盘子与切菜台交互，把生菜装盘。
3. 把盘子暂放在操作台，取番茄并切好。拿回原盘，把番茄也装进去。两种食材都不用加热。
4. 将沙拉送到堂食出餐口。约 8 秒后，脏盘会出现在回收台。可以一次搬走一叠，放入洗碗池后再按 **E** 连续清洗，每只 3 秒。

### 键盘操作

用 **F1 / F2 / F3** 或 **7 / 8 / 9** 选关。开局前按 **1 / 2** 选择人数，按 **Enter** 开始。**空格**暂停或继续，**R** 重置当前关卡并回到等待开始状态。

| 模式 | 移动 | 工位交互 | 向队友递物 |
| --- | --- | --- | --- |
| 单人 | WASD 或方向键 | E | — |
| 双人 P1 | WASD | E | Q |
| 双人 P2 | 方向键 | K | L |

双人递物时，接收者要空手，两人距离不超过 56 个游戏单位，中间不能有障碍。切菜、洗碗和打包时离开会保留进度，任一玩家空手回来按交互键即可继续。**炉灶会一直加热**，离开前记得看进度条。

### 三关厨房

| 关卡 | 限时 | 目标分 | 初始餐盘 | 玩法 |
| --- | ---: | ---: | ---: | --- |
| [第一关 · 初级厨房](docs/images/gameplay/level1.png) | 180 秒 | 300 | 4 | 最多同时处理两张订单，利用煎肉的等待时间切菜或洗盘。 |
| [第二关 · 分隔厨房](docs/images/gameplay/level2.png) | 180 秒 | 450 | 5 | 绕过隔墙安排取菜路线。食材入锅 5 秒煮熟、15 秒烧焦、20 秒起火。先灭火，再清理焦食。 |
| [第三关 · 外带高峰](docs/images/gameplay/level3.png) | 180 秒 | 550 | 5 | 堂食直接交盘。标有 TO GO 的订单需打包 3 秒，再把餐盒送到外带出餐口。 |

每张订单单独计时。相同菜品和交付方式有多张有效订单时，优先完成最早加入的一张。连续按顺序完成当前第一张有效订单，从第三张起小费翻倍。跳单交付或有订单超时会中断连续奖励。完整菜谱和分值见[玩法与计分规则](docs/项目设计与实现报告.md#gameplay)。

<a id="build"></a>

## Windows 构建

| 依赖 | 配置 |
| --- | --- |
| Visual Studio 2026 | 安装“使用 C++ 的桌面开发”、MSVC v145 x86 工具和 Windows SDK，目标平台选 Win32 |
| CMake 4.2 或更高版本 | 支持 `Visual Studio 18 2026` 生成器，确保 PowerShell 可调用 `cmake` 和 `ctest` |
| [Cocos2d-x 4.0](https://github.com/cocos2d/cocos2d-x) | 引擎单独准备，根目录应包含 `cocos/`、`cmake/` 和已备齐第三方依赖的 `external/` |
| Python 3 | 供引擎构建脚本使用 |

首次获取源码时运行以下命令。已有本地仓库可直接进入项目根目录。

```powershell
git clone https://github.com/W7-7/Overcooked.git
Set-Location Overcooked
```

在仓库根目录打开 PowerShell，将第一行改成本机的引擎路径。配置成功后再编译并启动游戏。

```powershell
$engine = 'D:/cocos2d-x-4.0'
cmake -S . -B build-game-win32 -G "Visual Studio 18 2026" -A Win32 -T v145 "-DCOCOS2DX_ROOT_PATH=$engine" -DBUILD_TESTING=ON
cmake --build build-game-win32 --config Debug --target Overcooked

$game = (Resolve-Path './build-game-win32/bin/Overcooked/Debug').Path
Start-Process -FilePath "$game/Overcooked.exe" -WorkingDirectory $game
```

- **找不到引擎**：检查 `$engine/cocos/CMakeLists.txt` 是否存在，路径应指向引擎根目录。
- **生成器或架构冲突**：换用新的构建目录，并同步修改后续命令中的目录名。保持 `Win32` 与 x86 依赖一致。
- **启动后缺少贴图或 DLL**：检查输出目录中的 `Resources/` 和配套 DLL，使用可执行文件所在目录作为工作目录。

<a id="tests"></a>

## 独立测试

只验证游戏规则时，无需安装 Cocos2d-x。在仓库根目录使用上述 Visual Studio 和 CMake 工具链运行：

```powershell
cmake -S tests -B build-tests -G "Visual Studio 18 2026" -A Win32 -T v145
cmake --build build-tests --config Debug --target OvercookedTests
ctest --test-dir build-tests -C Debug --output-on-failure
.\build-tests\Debug\OvercookedTests.exe
```

CTest 按组报告结果，最后一条命令显示单项统计。Win32 Debug 下 **10 组、94 项全部通过**，覆盖食材、餐盘、切配、炉灶、库存、操作台、打包、订单、关卡配置与交互判定。键盘输入、图形显示和完整回合需另行试玩验证。

[查看测试源码](tests/TestMain.cpp) · [查看运行日志](docs/test-results/OvercookedTests_result.txt) · [其他构建方式](tests/README.md)

<a id="docs"></a>

## 项目文档

| 文档 | 主要内容 |
| --- | --- |
| [项目设计与实现报告](docs/项目设计与实现报告.md) | [团队分工](docs/项目设计与实现报告.md#team)、[源码目录](docs/项目设计与实现报告.md#source)、[面向对象设计与 C++ 特性](docs/项目设计与实现报告.md#design)、[核心模块实现](docs/项目设计与实现报告.md#implementation) |
| [加分项与测试报告](docs/加分项与测试报告.md) | 双人协作、餐盘循环、火灾与外带演示，自动化测试与手工验收清单 |
| [AI 使用说明](docs/AI使用说明.md) | 三位成员的 AI 使用范围、对应源码与提交、开发对话摘编及人工验证过程 |

从源码阅读一次交付流程，可以从 [GameScene.cpp](Classes/Scenes/GameScene.cpp) 的 `servePlate` 开始，依次查看[餐盘内容转换](Classes/PlateDelivery.h)、[菜谱识别](Classes/RecipeBook.h)、[有效订单匹配](Classes/Order.h)和[得分统计](Classes/Order/ScoreManager.cpp)。

## 团队与鸣谢

| 成员 | 主要工作 |
| --- | --- |
| 马鑫悦 | 玩家控制、地图与碰撞、双人交互、自动化测试 |
| 郑雅瑜 | 食材与工位、餐盘循环、菜谱匹配重构、厨房资源与反馈 |
| 李卓凝 | 订单、计分、回合管理、界面组件、分支集成 |

玩法参考《胡闹厨房》和课程提供的 Cooked Over。厨房美术素材来自 [Art by Gridwright](https://gridwrightstudio.itch.io)，角色动画来自 [Pixel Townsfolk – Anemon Creative](https://anemoncreative.itch.io/pixel-townsfolk-free-sprites)。引擎、字体与素材的使用范围见[第三方资源与许可](docs/项目设计与实现报告.md#licenses)。
