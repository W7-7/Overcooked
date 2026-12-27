# 《限时餐厅》AI 使用说明

**课程**　2026 年《程序设计范式》　　**项目**　Overcooked　　**核对版本**　`02ab714`

<a id="overview"></a>

## 团队使用总览

我们使用 ChatGPT 和 OpenAI Codex 辅助讨论游戏规则、生成与修改 C++ 代码、定位试玩问题、重构类和编写或运行测试。下表可直接跳转至每位成员的模块清单、开发过程和验证记录。各部分中的“我”指该部分署名的开发者，章节编号在各成员部分内独立使用。

| 成员与职责 | 使用工具 | 模块与源码 | 开发过程 | 检查与反思 |
| --- | --- | --- | --- | --- |
| [A　马鑫悦](#member-a)　角色、地图与场景交互 | ChatGPT | [使用总览](#a-1) | [设计决策](#a-2) | [验证](#a-3) · [修正](#a-4) · [反思](#a-5) |
| [B　郑雅瑜](#member-b)　厨房与加工系统 | OpenAI Codex | [使用总览](#b-1) | [设计决策](#b-2) | [验证](#b-3) · [修正](#b-4) · [反思](#b-5) |
| [C　李卓凝](#member-c)　订单、计分与回合管理 | OpenAI Codex | [使用总览](#c-1) | [设计决策](#c-2) | [验证](#c-3) · [修正](#c-4) · [反思](#c-5) |

同一个操作可能涉及多位成员的代码。例如，C 管理回合是否开始，A 在角色和场景入口检查回合状态，B 的工位按场景传入的时间推进加工。各成员按实际修改说明 AI 的参与范围。团队在集成版上运行的 10 组、94 项独立测试是同一套测试，以下各部分分别引用相关用例。

## 开发记录与对话索引

下列 10 处记录均收录在本文对应案例中。点击条目后展开记录即可查看。A 的两条记录保留需求与开发说明，B、C 的八条为开发对话摘编。

**A　马鑫悦**

- [开发记录 2.2　回合状态的分工](#a-record-1)
- [开发记录 2.4　直接递物的需求](#a-record-2)

**B　郑雅瑜**

- [开发对话 2.1　哪些工位适合共用一个基类？](#b-record-1)
- [开发对话 2.2-A　直接回水池，还是保留独立回收台？](#b-record-2)
- [开发对话 2.2-B　从检查改动文件到拆分 PlateRack](#b-record-3)
- [开发对话 2.3　交换两只盘子的位置后，第一版规则失效了](#b-record-4)
- [开发对话 4.1　从横向穿过瓶身的问题定位碰撞框偏移](#b-record-5)
- [开发对话 4.2　核对资源加载异常处理为什么涉及多个文件](#b-record-6)

**C　李卓凝**

- [开发对话 2.3　从交付速度到连续按序奖励](#c-record-1)
- [开发对话 4.2　核对订单卡的正常显示和缺图处理](#c-record-2)

---

<a id="member-a"></a>

## A　角色、地图与场景交互

**开发者**　马鑫悦　　**使用工具**　ChatGPT（OpenAI）　　**核对版本**　`02ab714`

<a id="a-1"></a>

### 1. AI 使用总览

我负责地图与角色控制、碰撞检测、厨房工位交互、双人协作，以及后期的单元测试和交互模块重构。开发中，我使用 ChatGPT 讨论设计方案、生成和修改部分 C++ 代码，并根据试玩截图、编译输出和 Git 记录检查修改结果。

#### 1.1 AI 参与实现或重构的模块

下表列出我参与修改的范围。GameScene 和 Player 是多位组员共同维护的文件，其中厨房业务规则及订单、计分、回合状态的实现不全部属于我的工作。

| 模块 | AI 参与的具体改动 | 对应源码 | 相关提交 |
| --- | --- | --- | --- |
| 地图与角色交互（2.1） | 协助调整地图绘制、坐标转换、角色移动、碰撞和工位交互，接入菜品显示及切关按键 | [KitchenMap.cpp](../Classes/Map/KitchenMap.cpp)、[Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | `e252502`、`3535a6c`、`d1979c8` |
| 暂停、重开与开局限制（2.2） | 协助实现空格暂停/继续、R 重开、按键提示；复用 C 的开始状态接口限制人物和厨房操作 | [Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[GameScene.h](../Classes/Scenes/GameScene.h) | `6a3b1b1`；开局限制见 `feature/player-map-abc1214` |
| 结算显示与胜负判断（2.2） | 生成成功、失败图并接入地图区域；将提前获胜改为倒计时结束后判断胜负 | [GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[ResultPanel.cpp](../Classes/UI/ResultPanel.cpp)、[成功图](../Resources/KitchenArt/UI/result_success.png)、[失败图](../Resources/KitchenArt/UI/result_failure.png) | `d13008a`（结算规则修正） |
| 双人控制与加工协调（2.3） | 协助增加独立键位、玩家编号、双人碰撞和重开复位；接入 B 的工位操作权接口 | [Player.h](../Classes/Player/Player.h)、[Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | `feature/player-map-coop` |
| 双人直接递物（2.4） | 协助设计 Q/L 按键、距离与遮挡检查、物品转移及失败提示 | [Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[InteractionManager.cpp](../Classes/Player/InteractionManager.cpp) | `0245b1a`、`02ab714` |
| 自动化测试（3） | 搭建独立测试框架、业务测试用例与 CTest 配置，并在重构时新增 22 项测试 | [TestFramework.h](../tests/TestFramework.h)、[TestMain.cpp](../tests/TestMain.cpp)、[CMakeLists.txt](../tests/CMakeLists.txt) | `feature/unit-tests`、`02ab714` |
| 地图与交互重构（2.5） | 提取 LevelConfig、InteractionManager，统一关卡配置和纯规则，保持现有玩法及业务接口 | [LevelConfig.cpp](../Classes/Map/LevelConfig.cpp)、[InteractionManager.cpp](../Classes/Player/InteractionManager.cpp)、[KitchenMap.cpp](../Classes/Map/KitchenMap.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | `02ab714` |

#### 1.2 工程维护与测试

- **工程维护**　我使用 ChatGPT 解读 Git 分支差异、合并问题和 CMake 编译错误，在本地执行同步、构建、提交及推送。新增重构模块与测试时，协助更新了 [CMakeLists.txt](../CMakeLists.txt)。
- **测试与调试**　我通过游戏运行反馈问题，并借助 AI 编写自动化测试。原有 72 项测试在重构后增加到 94 项，覆盖厨房、订单、地图和交互规则。
- **美术与文档**　我提供参考厨师形象、像素风格及 832×576 的地图尺寸要求，使用 ChatGPT 生成并选择结算图；同时借助 AI 整理项目报告中的类图、时序图和设计说明。
- **记录范围**　本说明根据个人开发对话、终端记录及 `078e35f` 联调基线与 A 重构补丁编写，重构提交为 `02ab714`。早期部分 Git 作者信息、具体提交和 AI 回复无法完整核对；未确认的提交只标注分支，不推测生成比例。折叠记录摘编自现有对话或终端输出，不补写缺失的 AI 发言。

#### 1.3 我的开发思路

**先让画面和游戏规则分开。** 地图上的墙和工位不只是图片，还决定角色可以走到哪里。取料、切菜和装盘也不能仅通过贴图判断。因此我将位置、碰撞和实际物品作为交互依据，显示只负责表现当前状态。

**用具体操作确认多人交互。** 单人模式下，只需考虑一个玩家的动作；双人模式下，还要保证两人的输入独立、工位不会被错误暂停、传递物品不会复制餐盘。我通过描述实际操作顺序，让 ChatGPT 协助确定判断条件和接口。

**在已有功能稳定后再重构。** 后期我让 AI 协助把地图配置及交互判断从 GameScene 中提取出去，保持队友原有的加工、订单和计分模块不变，并用独立测试检查边界情况。

<a id="a-2"></a>

### 2. 从试玩问题到设计决策

#### 2.1 地图上的工位，怎样与角色交互？

早期，我请 ChatGPT 协助完成瓦片地图、人物四向移动、碰撞以及取料、加工和出餐的场景接入。随着 B 和 C 的功能逐渐增加，Player 与 GameScene 出现了多人同时修改的情况。我要求先统一已整合的代码，再按 B 提供的接口及素材比例调整场景，避免覆盖队友的实现。

[KitchenMap](../Classes/Map/KitchenMap.cpp) 负责地图绘制和坐标转换，厨房采用 13×9 格、单格 64 像素的布局。GameScene 根据地图字符建立相应工位，Player 保存朝向和手持物品。玩家按交互键时，场景根据其所在格和朝向定位工位，再调用厨房模块的实际接口。

地图贴图尺寸和碰撞范围分开处理，因此更换素材不必修改人物的通行规则。操作台上的完整菜品也依据实际餐盘内容显示，而不只是读取第一份食材的图片。

**对应提交**　`e252502`、`3535a6c`、`d1979c8`。

#### 2.2 为什么暂停、回车开始和结算需要统一状态？

我先要求实现空格暂停/继续、R 重开和暂停提示。C 完成回车开始计时后，我进一步明确 A 只负责限制人物操作和厨房加工，直接复用 C 提供的状态接口，而不是另外实现开始提示或倒计时。

<a id="a-record-1"></a>

<details>
<summary>开发记录 2.2　回合状态的分工</summary>

**我**　A 负责人物操作和厨房交互限制。在 Player.cpp 中增加游戏开始状态判断，未开始时禁止人物移动和 E 键交互。在 GameScene.cpp 的 update() 和 interactPlayer() 中增加判断，未开始时禁止厨房加工和工位交互。直接复用 C 已经写好的 hasRoundStarted() 接口即可。

</details>

当前 [Player.cpp](../Classes/Player/Player.cpp) 和 [GameScene.cpp](../Classes/Scenes/GameScene.cpp) 共同检查未开始、暂停和回合结束状态。角色停止操作时清除移动按键状态并恢复待机动画；按 R 后恢复出生位置、清空手持物和重置工位，保留人数设置。

游戏还需要在结算时显示成功或失败图。我通过 AI 生成并选定了两张图片，要求只覆盖厨房，不遮挡侧边 UI。后来我提出不应达到目标分就立即获胜，因为后续还可能发生订单超时或烧焦扣分。AI 协助调整为倒计时结束后比较最终分数与目标分；C 后续将结算显示拆入 [ResultPanel](../Classes/UI/ResultPanel.cpp)。

**预期核查**　未按 Enter 时不能移动和加工；暂停不推进时间；重开后回到等待状态；提前达标不结束游戏，时间归零后才判断胜负。

**对应提交**　`6a3b1b1`、`d13008a`。开局与模式选择来自 C 的实现。

#### 2.3 两个玩家怎样独立操作，又共享同一个厨房？

B 完成工位操作权接口、C 完成单双人模式选择后，我让 ChatGPT 协助在原有 Player 类上接入两位玩家。P1 使用 WASD/E，P2 使用方向键/K，两个 Player 实例分别保存按键、编号、朝向和手持物状态。场景仍然共用一份地图、厨房设施和订单计分系统。

[Player.cpp](../Classes/Player/Player.cpp) 中通过分轴小步移动检查候选位置，[GameScene::canPlayerOccupy()](../Classes/Scenes/GameScene.cpp) 进一步检查其他玩家和落地灭火器。两人碰撞以矩形重叠计算：单人碰撞盒为 28×28，边缘恰好接触允许，重叠拒绝。

双人加工还需要区分操作者。我按 B 的接口约定，在交互时传入实际 playerId，并在场景更新中查找当前工位操作者。若操作者离开工位或不再空手，则暂停并保留加工进度；另一玩家可以主动接手。P2 操作其他工位不能错误暂停 P1 的切菜。灶台、切配台和餐盘循环仍由场景每帧统一更新，避免双人模式下加工时间翻倍。工位操作权及加工规则由 B 实现，我负责场景接入。

**预期核查**　两人分别移动和操作，彼此不能穿过；P1 切菜时 P2 可以操作灶台，P1 离开后 P2 可以接手。

**对应分支**　`feature/player-map-coop`，现行相邻与碰撞判断经过 `02ab714` 重构。

#### 2.4 不经过操作台，怎样直接递物？

原先两人需要通过操作台放下、拾取物品。我提出增加直接递物功能，让 ChatGPT 设计不与移动和交互冲突的按键，并在 B 的灭火优化版本上完成接入。

<a id="a-record-2"></a>

<details>
<summary>开发记录 2.4　直接递物的需求</summary>

**我**　我们现在的任务：1. 同步 B 的分支；2. 在 B 的分支的基础上开发一个功能，两个玩家之间可以互相传递手上的东西，需要你设计两个合适的按键。

最终个人分支从 B 的 `932bad4` 推送到递物提交 `0245b1a`。

</details>

最终使用 Q/L 分别触发 P1、P2 的递物。[GameScene::transferPlayerItem()](../Classes/Scenes/GameScene.cpp) 首先检查双人模式及回合状态，再找到另一名玩家。现行 [InteractionManager::checkTransfer()](../Classes/Player/InteractionManager.cpp) 按顺序验证发起者非空手、接收者空手、两人距离不超过 56、路径没有地图障碍。失败时返回对应原因，不改变持物。

[Player::transferHeldItemTo()](../Classes/Player/Player.cpp) 负责实际交接。对食材、餐盘和餐盒使用移动语义，例如：

```cpp
receiver.heldPlate_ = std::move(heldPlate_);
```

这样转移的是原餐盘及盘内食材，而不是复制一个新盘。脏盘堆和灭火器也有各自的转移分支，成功后更新双方手持显示。

我还借助 AI 增加了距离与遮挡反例：第一关操作台转角处，两个玩家中心分别为 (240,300) 和 (276,334)，距离约 49.52，小于 56，但连接线穿过工位，仍应返回 PathBlocked。该案例说明仅检查距离是不够的。

**对应提交**　`0245b1a`、`02ab714`。

#### 2.5 从 GameScene 提取地图和交互规则

C 完成计分、订单卡和回合状态拆分后，我以 `078e35f` 为基线，依据分工文档让 ChatGPT 协助重构自己的模块。目标是减少场景类内的重复判断、方便单元测试，而不是重新设计游戏玩法。

| 提取的模块 | 新模块负责什么 | 原有类继续负责什么 |
| --- | --- | --- |
| [LevelConfig](../Classes/Map/LevelConfig.cpp) | 集中三关地图、出生点、时限、目标分、餐盘数量、订单参数和玩法开关，以及坐标换算和静态碰撞 | KitchenMap 负责地图显示与引擎适配，GameScene 根据配置建立工位和订单 |
| [InteractionManager](../Classes/Player/InteractionManager.cpp) | 计算朝向目标格、正交相邻、递物条件、遮挡和 AABB 重叠 | Player 处理输入、移动和物品转移；GameScene 执行实际交互与显示反馈 |

两者不依赖 Cocos2d-x，也不持有角色和厨房业务对象。重构没有修改 Player.cpp 的键位与物品交接行为，也没有修改 B 的厨房实现、C 的独立订单计分组件或资源文件。

我和 AI 核对了三关地图、两名玩家的出生点、180 秒时限、300/450/550 目标分及原有递物距离、遮挡算法等，保留原行为并新增 22 项纯逻辑测试。

**对应提交**　`02ab714`（Refactor level configuration and player interaction with 22 new tests）。

<a id="a-3"></a>

### 3. 我怎样检查 AI 生成的修改

测试工程由我在 AI 辅助下搭建。最初先用 CTest 验证框架，得到 3 项框架检查通过；随后编写实际业务用例，直接调用厨房、订单、地图及交互模块的生产代码，而不是在测试中重复实现规则。

[TestFramework.h](../tests/TestFramework.h) 负责用例注册、断言、异常捕获和统计；[TestMain.cpp](../tests/TestMain.cpp) 保存具体用例；[CMakeLists.txt](../tests/CMakeLists.txt) 建立独立测试目标及 CTest 分组。重构保留原有 72 项业务测试，并增加 LevelConfig 10 项、Interaction 12 项。

| 检查方式 | 要回答的问题 | 判断依据 |
| --- | --- | --- |
| Git 与代码差异 | 是否使用正确基线，是否覆盖队友修改？ | 核对分支、提交号、git diff 及暂存内容 |
| 本人试玩 | 提示、暂停和结算等是否正确？ | 我曾反馈头顶文字不消失、倒计时结束不显示失败图等问题，并要求修正 |
| 本人构建 | 测试工程能否被 CTest 发现并运行？ | Windows Debug 的初始框架日志显示 3 项检查通过；后续本人反馈重构测试完成 |
| 地图专项测试 | 三关地图、出生点与碰撞边界是否保持？ | `LevelOneValues`、`OriginalSpawnPositions`、`CellRoundTrip`、`StaticCollisionBoundary` |
| 交互专项测试 | 距离、遮挡、空手和碰撞条件是否正确？ | `TransferDistanceBoundary`、`CounterCornerBlocksTransfer`、`FullReceiver`、`PlayerCollisionBoundary` |
| AI 辅助运行与回归 | 重构后是否破坏原有规则？ | 对重构源码以 g++ C++17、-O2、-DNDEBUG 编译并执行，94 项通过、0 项失败 |
| 最终人工验收 | 双人键位、实际递物及重开等是否正确？ | 切换三关、双向 Q/L 传递各类物品、隔工位递物、暂停与重开，检查双方状态 |

上述 94 项对应 `02ab714` 的重构源码，包含 10 个测试组。独立测试不需要启动 Cocos2d-x，但不能证明真实按键、画面、完整回合及物品转移全部正确。本人虽反馈完成游戏测试，现有记录没有逐项实机日志，因此这些验收项目与自动化通过结果分开描述。运行方法见 [测试说明](../tests/README.md)。

<a id="a-4"></a>

### 4. AI 辅助开发中的局限与修正

#### 4.1 倒计时归零，为什么没有失败图？

最初接入结算图片后，我在游戏中发现时间结束不会显示失败图，随后要求 AI 检查。后续我明确统一资源路径为 `KitchenArt/UI/result_failure.png`，并调整胜负判断时机。当前 ResultPanel 已使用成功与失败两张资源。第一次故障的完整定位回复未保留，不能断定唯一原因是路径错误。

这次经历让我认识到，不能只测试成功分支；还要分别检查分数不足、资源存在、结果显示区域以及回合状态。即便图片本身正确，如果没有触发显示逻辑，功能仍然无法使用。

**相关实现**　[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[ResultPanel.cpp](../Classes/UI/ResultPanel.cpp)。后续胜负规则修正见 `d13008a`。

#### 4.2 AI 给出的完整文件和 Git 推送，是否真的包含修改？

递物开发时还出现过网络导致 fetch 失败、远程跟踪分支仍停在旧提交的问题；后来一次 commit 因未暂存文件而失败，push 却成功创建了远程分支。此时只是旧提交被上传，并不意味着递物功能已提交。重新暂存、提交并推送后，终端才显示 `932bad4..0245b1a`。

因此，AI 给出的 Git 命令执行后，我需要核对实际输出、HEAD、修改文件和目标版本，再确认上传结果。

#### 4.3 测试通过是否意味着没有边界问题？

目前递物遮挡仍采用沿连线每约 8 个游戏单位取样的方法。已有测试能证明指定工位转角案例被拦截，但不能保证任意极短的角部交叉都能被采样发现。双人位置也按顺序更新，而非完整的连续物理模拟。重构阶段我选择保留这些原规则，避免改变已有体验；以后可以从更精确的遮挡算法与引擎集成测试入手完善。

**相关实现**　[InteractionManager.cpp](../Classes/Player/InteractionManager.cpp)、[TestMain.cpp](../tests/TestMain.cpp)，`02ab714`。

<a id="a-5"></a>

### 5. 使用反思

本次项目让我认识到，AI 生成的代码仍然需要结合实际接口和玩法判断。直接递物不仅要选择合适的按键，还要说明谁可以发送、接收方是否空手、距离和障碍如何判断，以及如何真正转移物品。暂停与开始功能也需要协调人物、工位和计时，而不能在各模块中分别维护一套状态。

今后我会在使用 AI 前先明确修改基线、功能边界及需要保留的队友接口，同时给出成功操作与失败反例。重构时先保证行为一致，再用单元测试和实际游戏操作核查。AI 可以协助编写代码和解释原理，但最终我仍需要理解每个类的职责以及相互调用的过程，并对实际提交的代码负责。

[返回团队总览](#overview)

---

<a id="member-b"></a>

## B　厨房与加工系统

**开发者**　郑雅瑜　　**使用工具**　OpenAI Codex　　**核对版本**　`02ab714`

<a id="b-1"></a>

### 1. AI 使用总览

我使用 OpenAI Codex 讨论厨房玩法、生成和修改部分 C++ 代码，并协助重构、排查问题和运行测试。我通过试玩提出需求和反例，决定采用哪些方案。以下按开发对话和 Git 作者 `zyy` 的提交列出可核查的改动。

#### 1.1 AI 参与实现或重构的模块

表中列出的是**文件内涉及的改动范围**。同一文件可能经历多轮修改。例如，我在 `GameScene.cpp` 中接入了餐盘循环和灭火器交互，在 `Order.h` 中调整了菜品识别接口。场景、订单和计分系统的其他实现不由此归入我的工作。括号内为正文小节号。

| 模块 | Codex 参与的具体改动 | 对应源码 | 相关提交 |
| --- | --- | --- | --- |
| 切配与暂停（2.1） | 修改切配后的取放和装盘，增加离开暂停、保留进度及操作者判断。 | [CuttingStation.cpp](../Classes/Kitchen/CuttingStation.cpp)、[CuttingStation.h](../Classes/Kitchen/CuttingStation.h)、[StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp)、[StationProgressBar.h](../Classes/Kitchen/StationProgressBar.h) | `3b39ed5`、`8931f33`、`177f500` |
| 手动工位重构（2.1） | 提取操作者、计时和进度接口，调整切菜、洗碗、打包与场景中的暂停判断。 | [ManualStation.h](../Classes/Kitchen/ManualStation.h)、[CuttingStation.cpp](../Classes/Kitchen/CuttingStation.cpp)、[CuttingStation.h](../Classes/Kitchen/CuttingStation.h)、[WashingStation.h](../Classes/Kitchen/WashingStation.h)、[PackingStation.h](../Classes/Kitchen/PackingStation.h)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | `527cc3c`、`d715607` |
| 有限餐盘与洗碗（2.2） | 把试玩版盘架中的库存、归还计时、回收和连续清洗拆开，接入共享更新流程。 | [PlateRack.cpp](../Classes/Kitchen/PlateRack.cpp)、[PlateRack.h](../Classes/Kitchen/PlateRack.h)、[PlateReturnManager.h](../Classes/Kitchen/PlateReturnManager.h)、[DirtyPlateRack.h](../Classes/Kitchen/DirtyPlateRack.h)、[WashingStation.h](../Classes/Kitchen/WashingStation.h)、[PlateCycle.h](../Classes/Kitchen/PlateCycle.h) | `c0e9628`、`177f500` |
| 脏盘与丢弃规则（2.2） | 增加脏盘状态和整叠暂存，限制脏盘装菜、合盘与丢弃，清空菜品时保留餐盘。 | [Plate.cpp](../Classes/Kitchen/Plate.cpp)、[Plate.h](../Classes/Kitchen/Plate.h)、[Worktop.cpp](../Classes/Kitchen/Worktop.cpp)、[Worktop.h](../Classes/Kitchen/Worktop.h)、[TrashBin.cpp](../Classes/Kitchen/TrashBin.cpp) | `c0e9628` |
| 餐盘显示与场景接入（2.2） | 生成多食材叠放和脏盘堆叠显示，调整玩家持物、工位布局与初始盘数。 | [PlateView.cpp](../Classes/Kitchen/PlateView.cpp)、[PlateView.h](../Classes/Kitchen/PlateView.h)、[Player.cpp](../Classes/Player/Player.cpp)、[Player.h](../Classes/Player/Player.h)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[GameScene.h](../Classes/Scenes/GameScene.h)、[KitchenMap.cpp](../Classes/Map/KitchenMap.cpp) | `2d698cc`、`c0e9628`、`15be6cc` |
| 直接装盘与双向合盘（2.3） | 补充盘架直接装盘、操作台双向转移、容量与焦食检查。 | [PlateRack.cpp](../Classes/Kitchen/PlateRack.cpp)、[PlateRack.h](../Classes/Kitchen/PlateRack.h)、[Plate.cpp](../Classes/Kitchen/Plate.cpp)、[Plate.h](../Classes/Kitchen/Plate.h)、[Worktop.cpp](../Classes/Kitchen/Worktop.cpp) | `7a2764b`、`3b39ed5`、`2d698cc` |
| 炉灶交互与状态（2.3、2.4） | 修改从盘中选料入锅、焦食取出、加热进度及预警，集中查询炉灶状态。 | [Stove.cpp](../Classes/Kitchen/Stove.cpp)、[Stove.h](../Classes/Kitchen/Stove.h)、[Plate.cpp](../Classes/Kitchen/Plate.cpp)、[StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp)、[StationProgressBar.h](../Classes/Kitchen/StationProgressBar.h) | `7a2764b`、`3b39ed5`、`932bad4`、`d715607` |
| 菜谱匹配（2.4） | 将菜谱要求和匹配算法集中到 RecipeBook，调整原有菜品识别接口及声明位置。 | [RecipeBook.h](../Classes/RecipeBook.h)、[Recipe.h](../Classes/Recipe.h)、[Order.h](../Classes/Order.h) | `d715607` |
| 厨房贴图路径（2.4） | 提取共享资源路径，替换餐盒、餐盘、消防图集、进度条和场景中的路径常量。 | [ResourcePaths.h](../Classes/Kitchen/ResourcePaths.h)、[BoxView.h](../Classes/Kitchen/BoxView.h)、[PlateView.cpp](../Classes/Kitchen/PlateView.cpp)、[FireArt.h](../Classes/Kitchen/FireArt.h)、[StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp) | `d715607` |
| 灭火器与界面反馈（4.1） | 实现灭火器放置、拾取与碰撞修正，完善灭火动画、预警及得失分提示。 | [FireArt.h](../Classes/Kitchen/FireArt.h)、[Player.cpp](../Classes/Player/Player.cpp)、[Player.h](../Classes/Player/Player.h)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[GameScene.h](../Classes/Scenes/GameScene.h)、[Stove.cpp](../Classes/Kitchen/Stove.cpp)、[Stove.h](../Classes/Kitchen/Stove.h)、[StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp)、[StationProgressBar.h](../Classes/Kitchen/StationProgressBar.h) | `932bad4` |
| 资源失败处理（4.2） | 增加图片校验、场景与角色初始化检查，以及订单卡、消防图集和进度条缺图时的替代显示。 | [GameTexture.h](../Classes/GameTexture.h)、[AppDelegate.cpp](../Classes/AppDelegate.cpp)、[Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[FireArt.h](../Classes/Kitchen/FireArt.h)、[StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp)、[StationProgressBar.h](../Classes/Kitchen/StationProgressBar.h) | `ce5c04e` |

#### 1.2 工程维护与测试

- **构建与清理。** Codex 协助更新 [CMakeLists.txt](../CMakeLists.txt)，登记新增厨房源码、补齐 8 个遗漏的头文件（`9812ca0`），并在确认旧版实现不再使用后移除 `Classes/Ingredient/` 下的旧 Food、Plate 文件与对应配置（`30c9e1e`）。删除的文件仅在历史提交中可查。
- **代码规范。** `874176e` 涉及 [格式配置](../.clang-format)及当时的 45 个源码与头文件。Codex 协助整理命名、缩进、编码和注释。除上表所列文件外，还涉及 [Food.cpp](../Classes/Kitchen/Food.cpp)、[Food.h](../Classes/Kitchen/Food.h)、[IngredientSource.cpp](../Classes/Kitchen/IngredientSource.cpp)、[IngredientSource.h](../Classes/Kitchen/IngredientSource.h)、[TrashBin.h](../Classes/Kitchen/TrashBin.h)、[AppDelegate.h](../Classes/AppDelegate.h)、[HelloWorldScene.cpp](../Classes/HelloWorldScene.cpp)、[HelloWorldScene.h](../Classes/HelloWorldScene.h)、[KitchenMap.h](../Classes/Map/KitchenMap.h)、[PlateDelivery.h](../Classes/PlateDelivery.h)。格式整理单独记录，不据此认定原有功能由 AI 生成。
- **编译与验证。** Codex 协助运行试玩副本中的专项检查和集成版[团队测试](../tests/TestMain.cpp)。测试集由团队其他成员编写。第 3 节说明测试范围，第 4 节记录需要结合游戏画面排查的问题。

**早期记录范围。** Git 记录显示，`dd264fa`、`f63f4be` 和 `4aed7f6` 分别涉及食材、餐盘与切配基础规则，操作台，以及取料点、盘架、炉灶与垃圾桶。现有对话不足以逐项确认首次实现时 AI 生成了哪些代码。上表只列有开发记录支持的后续改动。

#### 1.3 我的开发思路

我负责厨房里的食材加工、工位交互和餐盘周转。开发时，我经常把同一个动作换个顺序再试一次。比如，拿着空盘去取台上的食材可以成功，那么把空盘留在台上、手持食材盘去交互，结果会怎样？这类问题帮助我发现，程序有时把某一种操作顺序当成了唯一的玩法。

我主要在三个环节使用 Codex。先描述我在游戏里做了什么、看到了什么，让它沿着代码查找原因。涉及新玩法时，我会先讨论几种处理方式，再选一种做成独立试玩版本。等操作规则稳定后，我再让它比较不同类的实现，找出重复逻辑，并协助修改 C++ 代码和运行测试。

下文记录六个开发案例。可展开的问答按原始记录摘编，时间为 2026 年北京时间。正文中的代码复盘依据集成版本 `02ab714`，涉及早期试玩版本的地方单独说明。

<a id="b-2"></a>

### 2. 从试玩问题到设计决策

#### 2.1 手动工位：从离开暂停到双人接手

##### 先确定玩家离开时应发生什么

最初，玩家在切菜台按一次交互键，就能离开去做其他工作，食材仍会自动切好。我希望玩家能利用炉灶加热的时间切菜，但如果中途回去取肉，切菜就应停下来。于是我提出离开时停止加工，Codex 建议保留已完成的进度。我进一步确认，玩家回到台边后还要主动按 E 才能继续，避免只是路过就重新开始工作。

##### 双人模式让“暂停”多了一层含义

讨论同屏协作时，我让 Codex 检查现有厨房设施需要做哪些调整。它建议优先修改切菜台和洗碗池，记录当前操作者，并检查其他工位能否共享。我随后追问了炉灶的处理方式。检查结果是，两个人可以先后放入食材和取走熟食，炉灶本身不需要绑定玩家。

这让我把协作规则分成两个问题。**谁有权中断当前操作，取决于操作者；下一位玩家能从哪里继续，取决于工位保存的进度。** 因此 P2 不能强行暂停 P1 正在做的工作，但 P1 离开后，P2 应能接着完成。

##### 让 Codex 比较已有实现，再决定继承范围

后来打包台也需要支持暂停和接手。我请 Codex 检查厨房代码中有哪些地方适合引入继承。它列出了三个工位重复维护的操作者编号、已用时间和暂停逻辑。我采纳了提取公共基类的建议，同时要求保留各工位现有的交互方式。

<a id="b-record-1"></a>

<details>
<summary>开发对话 2.1　哪些工位适合共用一个基类？</summary>

12 月 21 日 22:16–22:26，12 月 22 日 16:48–16:52

**我**　厨房模块目前在哪些地方使用了继承？还有哪些类可以通过继承减少重复代码？

**Codex**　现有继承主要用在显示层。切菜台、洗碗池和打包台都要记录操作者和加工时间，处理离开暂停、保留进度和换人接手。它们完成工作的方式各不相同，可以将共同过程提取到 `ManualStation` 中。

**我**　先在独立试玩副本中引入这个抽象基类，重构三个工位，保持现有玩法和交互不变。

**Codex**　基类已统一管理操作者、计时和暂停。三个子类各自处理加工规则，炉灶仍独立运行。

**我**　这次调整继承关系会影响其他模块吗？

**Codex**　现有检查没有发现对人物移动和碰撞的直接影响，还需要与最新版本联调。

**我**　把最新的双人递物功能与这次工位重构放到同一个试玩副本中测试。

**Codex**　联调检查了加工时收到物品会自动暂停，以及暂停后保留进度、由另一位玩家接手等情况。

</details>

**怎样判断重构保留了原有玩法。** 在 [ManualStation.h](../Classes/Kitchen/ManualStation.h) 中，`pause()` 释放操作权，`finishWork()` 还会清零计时。团队用例 `PauseAndHandoff` 让 P1 切菜 0.75 秒，暂停 99 秒后进度仍为 37.5%，P2 再操作 1.25 秒即可完成。这条测试同时检查了我最早提出的暂停要求和后来增加的双人接手。

**相关实现**　[切菜台](../Classes/Kitchen/CuttingStation.h)、[洗碗池](../Classes/Kitchen/WashingStation.h)、[打包台](../Classes/Kitchen/PackingStation.h)。提交 `8931f33`、`177f500`、`527cc3c`。

#### 2.2 有限餐盘：从一次搬一只到整叠回收

##### 第一版让我重新考虑玩家要走多少趟

我先提出每局只提供有限的餐盘，并加入洗碗池。Codex 给出的第一版流程是，堂食交付后等 8 秒，从回收台拿脏盘，搬到洗碗池清洗，洗完再按 E 取走干净盘。这个版本把餐盘循环跑通了，也让我开始考虑哪些步骤值得让玩家亲手完成。

我提出让脏盘直接出现在水池里。Codex 起初赞成简化流程，还建议洗好的盘子自动回架。后来我提出另一个想法：让玩家搬运时也能看到整叠脏盘。这样可以一眼判断积压情况，搬一趟就能带走多只。Codex 据此建议保留独立回收台，把批量搬运和连续清洗放在一起实现。我选择了这个方案，保留何时回收的选择，同时省去逐只搬运和取回干净盘的重复操作。

<a id="b-record-2"></a>

<details>
<summary>开发对话 2.2-A　直接回水池，还是保留独立回收台？</summary>

12 月 16 日 19:19–19:47

**我**　能否让脏盘直接出现在洗碗池里？《胡闹厨房》里是怎样处理的？

**Codex**　原作有独立回收台。对现在的游戏，我建议先简化，让脏盘直接进入洗碗池，洗好的盘子自动送回餐盘架。

**我**　多个脏盘能否叠起来显示？搬运时也保留堆叠效果，比只显示数量直观。洗碗池里可以只显示数字。

**Codex**　可以保留独立回收台，加入批量搬运、餐盘堆叠和连续洗碗。这样能保留协作环节，也能减少重复操作。

**我**　请在试玩副本中实现餐盘堆叠、批量搬运和连续洗碗。

**Codex**　一次交互可取走整叠脏盘，也能合并多叠。每只清洗 3 秒，洗完自动回架，离开时暂停并保留进度。

</details>

##### 追问改动范围时，发现盘架承担了整条流程

试玩功能完成后，我让 Codex 对照开发分支，说明洗碗机制具体改动了哪些文件。它发现当时的 `PlateRack` 除了保存库存，还要处理顾客用餐计时、脏盘回收和洗碗。即使只改洗碗中断的行为，也需要进入盘架的实现。

<a id="b-record-3"></a>

<details>
<summary>开发对话 2.2-B　从检查改动文件到拆分 PlateRack</summary>

12 月 17 日 10:52–10:54

**我**　先看洗碗功能。这次具体改动了哪些文件？

**Codex**　试玩版的核心是 `PlateRack.h/.cpp`。餐盘库存、顾客归还、脏盘回收和洗碗逻辑都集中在这里，还没有独立的洗碗池类。建议让 `PlateRack` 只负责干净盘库存，增加 `PlateReturnManager` 处理归还计时、`DirtyPlateRack` 处理回收和批量取出、`WashingStation` 处理暂停、继续和连续清洗。堆叠显示交给 `PlateView`。

</details>

我采纳了拆分建议，让 Codex 先重构试玩版本，再接入已有场景。最终，[PlateCycle](../Classes/Kitchen/PlateCycle.h) 将这些对象组合起来。两名玩家共用同一套餐盘，场景每帧只推进一次还盘和洗碗计时。

这里可以看出继承和组合各自解决的问题。洗碗池与切菜台遵循相同的操作权规则，因此继承 `ManualStation`。但[用餐归还](../Classes/Kitchen/PlateReturnManager.h)、[脏盘回收](../Classes/Kitchen/DirtyPlateRack.h)和[干净盘库存](../Classes/Kitchen/PlateRack.h)处理的是餐盘在不同位置间的流转，交给独立对象配合更容易检查每只盘子的去向。

##### 用试玩判断节奏，用测试核对数量

第一版第二关只有三只盘子。我试玩后觉得周转太紧，便让 Codex 一起分析。它指出，当三张订单连续完成时，所有餐盘都可能处于等待归还或待洗状态。我最后选择第一关保留四只，第二关增加到五只，保留原来的还盘和洗碗时长。

盘子够不够用需要试玩判断，盘子有没有丢失或重复则可以自动检查。Codex 在试玩阶段反馈了堆叠、合并、暂停续洗与数量守恒的检查结果。后续团队用例 `WashOperatorHandoff` 和 `WashLargeDeltaConservesCount` 进一步覆盖换人接手和一次更新跨过多个清洗周期的情形。

**对应提交**　`c0e9628` 餐盘周转与职责拆分，`15be6cc` 第二关库存调整。

#### 2.3 食材转移：从一条错误提示查到单向合盘的局限

##### 先弄清楚程序把玩家的动作理解成了什么

我端着装有切番茄的盘子去找空锅，游戏却提示 `Pot is empty!`。我向 Codex 描述了手中的物品和锅内状态，请它解释为什么这时会出现“锅是空的”。它沿交互分支查到，原来的判断把“手持餐盘”直接理解为“从锅里盛菜”。锅的状态判断是正确的，遗漏的是从盘中选取食材入锅的操作。

Codex 建议用一盘熟肉和切番茄来区分这两种操作。锅为空时，只取出符合加热条件的番茄，熟肉和盘子留在玩家手里。这个例子比单独测试一份番茄更有用，因为它还检查了不应移动的东西有没有被保留。

从最终代码看，[Stove::tryPlaceFromPlate](../Classes/Kitchen/Stove.cpp) 通过 `const std::unique_ptr<Plate>&` 访问玩家的餐盘，再由 [Plate::tryTakeForHeating](../Classes/Kitchen/Plate.cpp) 找到第一个允许加热的食材。转移的是该份食材的所有权，餐盘本身仍由玩家持有。若锅已占用或盘中没有合适的食材，就保留原盘内容。

##### 第一次合盘能完成菜谱，却不能反向转移

我接着把熟番茄放在台上的盘子里，手里端着熟肉，希望交互后能直接端走成品。Codex 根据这个例子实现了从台上盘向手持盘转移。第二天，我把空盘放到台上，手持有食材的餐盘再次尝试，发现这个方向仍然失败。

<a id="b-record-4"></a>

<details>
<summary>开发对话 2.3　交换两只盘子的位置后，第一版规则失效了</summary>

12 月 14 日 19:12–19:15

**我**　熟番茄已经装盘放在操作台上，我手里端着一盘熟肉。交互后应该可以直接端走成品，现在却会失败。

**Codex**　操作台目前支持把散装食材加入餐盘，但不能在两只盘子之间转移。可以将台上的熟番茄合入手持盘，台上留下空盘。

12 月 15 日 16:21–16:23

**我**　手持盘里的食材无法转移到操作台上的空盘里。

**Codex**　之前的规则始终从操作台上的餐盘向手持盘转移。台上是空盘时就没有食材可取。建议根据两边餐盘的状态决定方向。

**Codex（修改后）**　台上是空盘时，食材转入台上的盘子；手持空盘时，食材转入手持盘。两盘都有食材时，合入手持盘。两只盘子都留在原来的位置。

</details>

**修改后，我把检查重点放在操作前后两侧的状态上。** [Worktop::tryInteract](../Classes/Kitchen/Worktop.cpp) 选择转移方向，`Plate::tryMergeFrom` 决定能否完整合并。目标盘已有三份、来源盘还有两份时，合计超过四份上限，必须在移动第一份前拒绝。否则即使界面提示失败，两盘的内容也已经发生变化。

团队测试 `MergeIntoHeldPlate` 和 `MergeIntoEmptyStationPlate` 分别覆盖两个方向，`OverflowMergeAtomic` 检查容量不足时两盘保持原样。

**对应提交**　`3b39ed5` 餐盘入锅与首次合盘，`2d698cc` 双向转移。

#### 2.4 厨房重构：哪些判断可以集中，哪些差异必须保留

功能稳定后，我请 Codex 从类的职责和重复逻辑入手，检查厨房模块还有哪些可以改进的地方。它提出了四项调整。我要求先在试玩副本里完成，并保持玩法、交互方式和现有调用接口不变。

| Codex 建议并参与的修改 | 我用来判断改动是否合适的具体行为 |
| --- | --- |
| [RecipeBook](../Classes/RecipeBook.h) 统一匹配算法 | 生菜和番茄换个顺序装盘，仍应识别为沙拉。把切番茄煮熟后，就不能再用于沙拉 |
| [Stove](../Classes/Kitchen/Stove.cpp) 集中查询炉灶状态 | 灭火后焦食还在，清理前不能按空锅处理，同一份焦食也不能复燃 |
| [ManualStation](../Classes/Kitchen/ManualStation.h) 统一计时和进度计算 | 切菜完成后结束工作，洗完一只盘后却可能还有下一只，要保留多出的时间 |
| [ResourcePaths](../Classes/Kitchen/ResourcePaths.h) 集中维护共享图片路径 | 调整贴图位置时，食材的加工要求和菜谱判定应保持不变 |

其中，炉灶最能说明这次重构的目的。食材从烧焦到起火再到灭火，受热状态一直是 `Burnt`，但玩家在三个阶段能做的事情不同。Codex 协助增加 [StoveState](../Classes/Kitchen/Stove.h)，让 `state()` 根据食材和火情标记统一返回 `Burnt`、`OnFire` 或 `Extinguished`。这样，调用方可以直接区分“需要灭火”和“可以清理焦食”。

**对应提交**　`d715607`。此前的 `874176e` 单独整理了命名、排版和 [.clang-format](../.clang-format)，便于将格式变更与功能重构分开核对。

<a id="b-3"></a>

### 3. 我怎样检查 AI 生成的修改

我通常先让 Codex 在独立试玩副本中实现修改，再决定哪些内容合入个人分支。实际使用中，三种检查分别回答不同的问题。

| 检查方式 | 具体问题 | 判断依据 |
| --- | --- | --- |
| 交换操作顺序 | 如果把空盘换到另一侧，交互还成立吗？ | 检查来源和目标位置，失败时两边都应保持原样 |
| 联合两个功能试玩 | 切菜时收到队友递来的物品，工位会一直被占用吗？ | 接物后应暂停，进度保留，队友能够接手 |
| 对照提交和测试 | 拆分工位类以后，原来的计时边界是否改变？ | 检查变更涉及的接口，用固定时间增量重复相同操作 |

集成版本 `02ab714` 的[独立测试](../tests/TestMain.cpp)在 Win32 Debug 环境下通过 10 组共 94 项。上述具名用例来自团队测试集，用于核对我参与的功能。图形显示与碰撞位置还需要在游戏中检查。

<a id="b-4"></a>

### 4. AI 辅助开发中的局限与修正

#### 4.1 灭火器碰撞：计算正确仍可能与画面不符

**第一次实现。** 在完善灭火器放置与拾取时，我要求落地的灭火器保持直立，并具有 24 × 24 的碰撞范围。Codex 按要求添加了碰撞框和瓶底阴影。

**试玩发现。** 从左右两侧接近时，人物仍能横穿瓶身上半部分。我把穿过的方向反馈给 Codex，进一步排查发现碰撞框位置偏低。修正时保留了原来的尺寸，将碰撞框中心对齐瓶身。

**验证方法。** 角色半宽为 14，瓶身半宽为 12。在纵向重叠时，水平中心距为 25.9 应判定为重叠，等于 26 时刚好接触。团队用例 `BottleCollisionFromBothSides` 可以检查这一边界，但即使计算完全正确，只要传入的中心点偏低，玩家看到的瓶身和实际阻挡范围仍会错开。因此还要从不同高度、不同方向接近瓶身。

<a id="b-record-5"></a>

<details>
<summary>开发对话 4.1　从横向穿过瓶身的问题定位碰撞框偏移</summary>

12 月 21 日 21:38–21:43

**我**　请把放在地上的灭火器改成直立姿态，增加 24 × 24 的碰撞范围和瓶底阴影，先在独立副本中运行。

**Codex**　已加入直立贴图、阴影和碰撞框。按当前实现，两名玩家都应受到阻挡，拾取后解除碰撞。

**我**　我从左右两侧接近灭火器时，角色仍然能横向穿过瓶身。

**Codex**　排查后发现碰撞框的位置偏低，人物可以穿过瓶身上半部分。现在将 24 × 24 的碰撞框与瓶身中心对齐，贴图和阴影保持不变。重新检查了两名玩家从左右两侧、不同高度接近瓶身的情况。

</details>

**对应提交**　`932bad4`，涉及 [GameScene.cpp](../Classes/Scenes/GameScene.cpp) 和 [Player.cpp](../Classes/Player/Player.cpp) 中的放置、拾取和碰撞逻辑。集成版中通用重叠判断由组员后续提取。

#### 4.2 资源加载：为什么一次异常处理要改多个文件

Codex 给出的修改涉及多个模块后，我要求它逐个解释文件改动的必要性。梳理后，我把问题分成两层：加载函数负责判断资源能否使用，使用资源的对象负责决定缺失后游戏还能否继续。

| 故障情形 | 处理依据与实现 |
| --- | --- |
| 图片缺失、损坏或尺寸异常 | [GameTexture.h](../Classes/GameTexture.h) 统一检查并记录失败路径，避免重复读取同一张坏图 |
| 玩家或场景无法创建 | [Player.cpp](../Classes/Player/Player.cpp) 与 [AppDelegate.cpp](../Classes/AppDelegate.cpp) 检查初始化结果，避免使用无效对象 |
| 订单卡或消防图集不可用 | 用文字配方或简化标记保留操作所需信息，涉及 [FireArt.h](../Classes/Kitchen/FireArt.h) 及场景显示逻辑 |
| 加工中途缺少进度帧 | [StationProgressBar.cpp](../Classes/Kitchen/StationProgressBar.cpp) 按当前进度绘制色条，工位继续使用原有计时 |

以订单卡为例，图片丢失后，菜名、配方和倒计时数据仍在。核查时需要确认玩家能否看懂要求、正常交付，以及恢复图片并重启后能否重新加载。因为失败路径会在本次运行中缓存，仅把文件放回原处并不足以验证恢复流程。

<a id="b-record-6"></a>

<details>
<summary>开发对话 4.2　核对资源加载异常处理为什么涉及多个文件</summary>

12 月 24 日 11:08–11:15、12:05–12:06

**我**　请在试玩副本中完善资源加载失败时的处理，并按清单验证。

**Codex**　分别模拟了文件缺失、文件内容无效和 PNG 内部数据损坏。角色贴图异常时提示路径并停止启动。订单卡改用文字显示配方，火焰和灭火器使用文字标记，进度图片缺失时直接绘制进度条。

**我**　这次的范围限定在异常处理。请逐个说明涉及的文件分别处理了什么问题，为什么需要在这些位置修改。

**Codex**　图片由不同模块使用。`GameTexture.h` 统一检查文件、解码结果和尺寸。`Player.cpp` 处理角色贴图失败，`AppDelegate.cpp` 检查场景是否创建成功。当时订单卡由 `GameScene.cpp` 绘制，因此文字替代也写在那里。`FireArt.h` 提供消防标记，进度条组件则负责在缺图时自行绘制。

</details>

**对应提交**　`ce5c04e`。文字订单卡后来移至 [OrderPanel.cpp](../Classes/UI/OrderPanel.cpp)。

<a id="b-5"></a>

### 5. 使用反思

这次开发中，我最有收获的两次追问都改变了方案。一次是提出把脏盘叠起来搬运。原本讨论的是要不要取消回收台，后来发现只要一次能搬走多只盘子，就可以保留回收环节。另一次是交换手持盘和台上盘的位置。第一版已经能做出番茄肉拼盘，但新的操作顺序暴露了固定转移方向的局限。

以后让 AI 协助实现交互时，我会同时给出一个正常操作和一个容易遗漏的反例，并明确操作后哪些物品应当留在原处。等这些行为稳定后，再请它比较不同类的职责。这样讨论是否需要继承或拆分类时，我能用具体的游戏行为判断方案是否合适。

[返回团队总览](#overview)

---

<a id="member-c"></a>

## C　订单、计分与回合管理

**开发者**　李卓凝　　**使用工具**　OpenAI Codex　　**核对版本**　`02ab714`

<a id="c-1"></a>

### 1. AI 使用总览

我负责订单与关卡倒计时、交付计分、订单卡和右侧统计卡、开局提示与单双人模式选择。我也参与了第二关火情与灭火器的初版实现，负责把多位组员的修改合入联调分支。开发中，我使用 OpenAI Codex 讨论规则、生成和修改部分 C++ 代码、整理可替换的源文件，并根据游戏截图、编译信息和 Git 记录检查修改结果。

#### 1.1 AI 参与实现或重构的模块

下表按 Git 署名 `W7-7` 的提交追溯我的修改。源码链接指向最终联调版。早期写在场景中的部分代码后来移到了独立组件，表中同时列出当时的提交和现在的查阅位置。

| 模块 | AI 参与的具体改动 | 对应源码 | 相关提交 |
| --- | --- | --- | --- |
| 订单卡与独立倒计时（2.1） | 协助把三道菜的卡片和各自的剩余时间接入厨房场景，合并时清理只显示沙拉的旧逻辑 | [GameScene.cpp](../Classes/Scenes/GameScene.cpp)、[OrderPanel.cpp](../Classes/UI/OrderPanel.cpp) | `6cf7ef4`、`067a404` |
| 统计卡与得分显示（2.1） | 根据我的界面草图和试玩截图调整右侧像素卡、分数和统计项的排列 | [GameScene.cpp](../Classes/Scenes/GameScene.cpp#L1748)、[统计卡贴图](../Resources/KitchenArt/UI/score_panel_tall.png) | `97d58a2`、`f5ef57c` |
| 开始与模式选择（2.2） | 协助实现按 Enter 开始计时、等待提示、单双人选择和按键说明 | [GameScene.h](../Classes/Scenes/GameScene.h)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp#L1486) | `d088a88`、`ef346a8`、`133b403` |
| 扣分与连续奖励（2.3） | 讨论小费分档和按序奖励，协助接入超时、烧焦扣分及累计统计 | [Order.h](../Classes/Order.h#L130)、[ScoreManager.cpp](../Classes/Order/ScoreManager.cpp) | `ef346a8`、`f5ef57c`、`1df5736` |
| 火情与灭火器（2.4） | 协助增加第二关起火判断、首次起火提示、灭火器初始位置和取用交互 | [Stove.cpp](../Classes/Kitchen/Stove.cpp)、[Player.cpp](../Classes/Player/Player.cpp)、[GameScene.cpp](../Classes/Scenes/GameScene.cpp#L922) | `8e18dc2` |
| 计分与回合重构（2.5） | 协助从场景中提取分数统计和回合状态，调整原有读写位置及工程登记 | [ScoreManager.h](../Classes/Order/ScoreManager.h)、[RoundManager.h](../Classes/Scenes/RoundManager.h)、[GameScene.h](../Classes/Scenes/GameScene.h) | `1df5736`、`bfda30c` |
| 显示组件重构（2.5） | 协助提取订单绘制和结算图显示代码，保留原场景的调用顺序和显示条件 | [OrderPanel.h](../Classes/UI/OrderPanel.h)、[OrderPanel.cpp](../Classes/UI/OrderPanel.cpp)、[ResultPanel.h](../Classes/UI/ResultPanel.h)、[ResultPanel.cpp](../Classes/UI/ResultPanel.cpp) | `3eb9d4a`、`078e35f` |

#### 1.2 工程维护与测试

- **工程维护**　我使用 Codex 解读分支差异、合并提示和编译错误。第三关外带与地图调整来自 B 的试玩副本，我负责整合到联调版（`fae92c4`）。拆分组件时，我同步更新了 [CMakeLists.txt](../CMakeLists.txt)，并重新生成解决方案。
- **测试与调试**　A 搭建了[测试框架](../tests/TestFramework.h)并补充了关卡和交互测试。我在 Windows 上构建游戏和测试程序，运行 CTest，再把输出交给 Codex 核对。第 3 节区分了本人运行记录、工具复核和仍需手动操作的场景。
- **记录范围**　早期个人分支 `feature/orders-scoring` 可追溯到三道菜规则和订单原型（`8fe0c48`、`2975851`、`714bbb5`）。现有对话不足以逐段确认这些早期代码中 AI 生成的比例。后文按能核对的具体问题说明使用过程。折叠内容按现有对话原意摘编，没有可靠时间戳的片段按开发阶段排列。

#### 1.3 我的开发思路

**先把一张订单从出现到结束的过程想清楚。** 我最初从交付一份沙拉入手。玩家把餐盘送到出餐口时，程序要知道盘里的食材能不能组成沙拉、队列里有没有这张单，以及交付时还剩多少秒。为了和厨房模块衔接，我把交付前后要检查的内容分开。交付前读取食材种类和加工状态，交付成功后才清盘并加分。如果菜做对了，但对应订单刚好超时，玩家手中的菜应该保留。这个例子也让我明确了一个顺序，先拿到订单系统的判定结果，再决定怎么处理餐盘。

**把整局时间和每张订单的时间分开。** 一局持续 180 秒，订单可以在不同时间加入。以第一关为例，开局有沙拉和煎肉两张单。假设先交了煎肉，系统在第 20 秒补进一张新单。此时新单还有 60 秒，开局的沙拉单只剩 40 秒。为了让玩家看清哪张更急，我让每张卡片根据自己的剩余时间和总时长绘制进度条。后来第三关有了 75 秒的外带单，这套计算也能让两种订单在刚出现时都显示满格。

**用具体操作和队友约定回合状态。** 我负责计时，A 负责人物和交互。如果只约定“回车后开始倒计时”，就容易漏掉等待期间能否提前备料。后来我把开局、暂停、继续和重开放在一起考虑。等待时可以选人数，按 Enter 后订单和厨房才开始推进。暂停时要保留每张单的余时，继续时从原处往下走。重开则要取消上一局的计时回调，重新生成初始订单并清零分数。这样我和 A 可以对照同一组操作，分别检查时间、人物和工位有没有同步变化。

**拿两种交单顺序比较奖励方案。** 我向 Codex 询问小费规则时，既想奖励快速完成订单，也想让玩家有理由先做排在前面的菜。假设队首是沙拉，第二张是已经做好的煎肉，如果玩家急着先交煎肉，这次仍应得到菜品分和普通小费。于是我采用了跳单中断连续奖励的做法。核对这条规则时，我会固定菜品和剩余时间，只改变交付顺序，再看得分差额是否恰好等于多出的一份小费。这样可以直接发现基础分或外带附加分有没有被一起翻倍。

**最后沿着数据流拆分场景代码。** 右侧统计卡加入小费、超时和烧焦扣分后，同一次交付会影响订单、总分和多个显示位置。我梳理这些调用时，先看谁有足够的信息作出判断。订单队列知道匹配顺序，负责计算连单和小费。计分器知道当前总分，负责计算实际能扣多少。场景接收结果后刷新统计和卡片。按这个思路，我又把回合状态和结算图片分别交给独立组件。重构后检查一笔分数时，就可以沿着“订单返回值、计分器累计值、界面显示值”逐步定位偏差。

<a id="c-2"></a>

### 2. 从试玩问题到设计决策

#### 2.1 顶部有两张订单，左侧为什么只有一张卡？

##### 从联调截图区分订单数据和显示问题

合入 B 的厨房版本后，第一关顶部能看到沙拉和煎肉的剩余时间，左边却只有沙拉卡。我把画面发给 Codex。既然上方已经显示两份倒计时，排查重点就放在画面如何读取订单队列。整合时，我按建议清理了单独为沙拉保存的显示对象，把三道菜的图片选择和进度条放回统一的绘制流程。

后来我又发现右侧统计卡把已交付数量、小费和两项扣分挤在很小的区域。我要求把卡片加高，分行显示各项统计。这里需要同时检查卡片背景和文字位置，单看编译结果看不出文字会不会压住边框。

##### 核查每张卡的时间比例

现在 [OrderPanel::draw](../Classes/UI/OrderPanel.cpp) 根据订单选择贴图，按该单剩余秒数与总时长之比绘制进度条。

```cpp
const float remaining = static_cast<float>(order.remainingSeconds()) / order.duration();
```

第三关的外带单有 75 秒。如果所有进度条都沿用早期堂食单的 60 秒作分母，外带新单就会画到 125%。因此我核对最终版本时，会看两种新单是否都从满格开始。第三关的外带时长与交付类型来自 B 的扩展，我在提取显示组件时需要保留这项差异。

**对应提交**　`6cf7ef4`、`067a404`、`97d58a2`、`f5ef57c`、`3eb9d4a`。

#### 2.2 谁决定开始计时，谁限制人物操作？

组内分工中，我负责计时，A 负责人物操作。讨论暂停与重开时，我向 Codex 追问过两部分如何衔接。我们最后共用场景中的回合状态。我的工作包括等待开始、回车后启动计时、模式选择及提示。A 在玩家移动、工位交互和厨房更新中接入状态判断，后来也将胜负判定调整到了倒计时结束时。

[GameScene::startRound()](../Classes/Scenes/GameScene.cpp#L1510-L1552) 先检查地图和回合状态，确认玩家数量符合所选模式，然后启动回合、隐藏提示并注册每秒回调。注册前先取消同名的 `order-countdown`，避免上局回调残留。暂停或结束时，回调在推进订单前返回。

我复盘时特别注意了 [RoundManager](../Classes/Scenes/RoundManager.h) 的 `hasStarted()`。它只回答是否已经离开等待阶段。按空格暂停后，这个函数仍然返回真，所以涉及时间推进的代码还要检查暂停和结束状态。

**预期核查**　选双人后停留几秒，订单和总时间应保持初值。按 Enter 开始，连续按 Enter 也应只按正常速度计时。暂停后观察两种倒计时，重开后应回到等待界面。

**对应提交**　我的开始与模式选择见 `d088a88`、`ef346a8`、`133b403`。A 的操作限制和结算调整见 `efeb111`、`cebec19`、`d13008a`。

#### 2.3 连续交单时，翻倍的是哪部分分数？

我先向 Codex 询问怎样在已有计时基础上加入小费，又提出按顺序交单能否获得翻倍奖励。Codex 建议按剩余时间分档，并把连续次数和订单队列的顺序联系起来。我采用了从第三张开始只翻倍小费的方案，保留玩家先抢救快超时订单的选择。

<a id="c-record-1"></a>

<details>
<summary>开发对话 2.3　从交付速度到连续按序奖励</summary>

**我**　小费规则可以怎么加在我们的游戏里？

**Codex**　交单成功时读取这张订单剩余的秒数。剩余至少 40 秒给 15 分，20 到 39 秒给 10 分，1 到 19 秒给 5 分。

**我**　好像还有按顺序交单小费翻倍的玩法。

**Codex**　前两张按普通小费算，连续交对队首两张后，从第三张起小费翻倍。先交下面的有效订单仍给基础分和普通小费，连单归零。有订单超时也清零。

</details>

[OrderQueue::submitPlate()](../Classes/Order.h#L130-L169) 跳过已完成和已超时的订单。遇到有效但菜品或交付类型不同的订单，记录此次交付跳过了队首。成功匹配后，队列更新连续次数，只完成一张订单。

以第三关的外带煎肉为例，若恰好连续第三次按序交付且剩余 40 秒，基础分 50、外带附加分 20、小费 15 × 2，合计 100 分。剩余 39 秒时只得 90 分。这个例子能同时检查 40 秒的分档边界和倍率作用范围。

[ScoreManager::recordDelivery()](../Classes/Order/ScoreManager.cpp#L12-L18) 接收已经算好的分值和小费，统一累计。若当前只有 5 分，订单超时应扣 20 分，实际只能扣 5 分。右侧统计也只累计实际损失，超时数量仍增加一张。

**对应提交**　`f5ef57c`、`1df5736`。

#### 2.4 烧焦持续很多帧，怎样保证只扣一次分？

第二关加入火情时，我先让 Codex 解释起火判断应该放在灶台更新的哪个位置。随后我用游戏截图标出灭火器应放在左下方的位置，调整了最初放在灶台旁边的设想。

[场景的灶台更新](../Classes/Scenes/GameScene.cpp#L1374-L1390) 在更新前记录是否已有焦食及是否起火，更新后再比较。只有食材从未烧焦变为烧焦时触发一次扣分。之后即使焦食留在锅里，后续帧也不会继续扣同一笔分。首次起火另外触发提示。两次判断分开，便于处理一次更新跨过多个状态的情况。

我的初版涉及起火、火苗显示和灭火器取用。后续 B 完善了预警、烟雾、喷雾、落地碰撞和得失分动画，A 将关卡开关集中进 [LevelConfig.cpp](../Classes/Map/LevelConfig.cpp)。最终画面结合了几次修改。

**对应提交**　初版 `8e18dc2`，B 的后续优化 `932bad4`，A 的关卡配置重构 `02ab714`。

#### 2.5 从 GameScene 拆出四个组件，哪些调用要保留？

组内讨论拆分两千多行的场景文件后，我使用 Codex 协助整理独立组件和对应的场景调用。检查时我会顺着一次交单或一次重开逐步看数据由谁修改，再看界面从哪里读取。

| 提取的组件 | 组件负责什么 | 场景继续负责什么 |
| --- | --- | --- |
| [ScoreManager](../Classes/Order/ScoreManager.cpp) | 记录交付、超时和烧焦事件，维护分数与统计 | 在事件发生时调用一次，显示实际变化量 |
| [OrderPanel](../Classes/UI/OrderPanel.cpp) | 绘制卡片、交付方式、缺图文字和倒计时条 | 提供队列、显示区域以及是否有外带订单 |
| [RoundManager](../Classes/Scenes/RoundManager.h) | 在等待、运行、暂停和结束四种状态间切换 | 保存剩余秒数，调度回调，协调重开 |
| [ResultPanel](../Classes/UI/ResultPanel.cpp) | 按传入的结果显示或隐藏结算图片 | 在时间归零时比较最终得分和目标分，传入厨房区域的位置与大小 |

最后一步尤其容易混淆。A 已实现胜负判断和结算图接入，我提取显示代码后，仍由场景决定胜负。`ResultPanel` 接收结果并调整图片位置和缩放。这样更换结算图片时可以直接定位显示逻辑。

**对应提交**　依次为 `1df5736`、`3eb9d4a`、`bfda30c`、`078e35f`。

<a id="c-3"></a>

### 3. 我怎样检查 AI 生成的修改

| 检查方式 | 要回答的问题 | 判断依据 |
| --- | --- | --- |
| 本人试玩与截图 | 数据存在时是否显示完整？ | 我在第一关截图中看到顶部两单、左侧一张卡。整合后第二关截图显示三张卡及各自进度条 |
| 本人构建和联调 | 合入地图与交互重构后，游戏和测试目标能否生成？ | Windows、Visual Studio 2026、Win32 Debug 下生成了两个可执行程序。CTest 显示 10 组通过、0 组失败 |
| 团队自动化用例 | 小费分档、跳单、超时和重复交付是否符合规则？ | [TestMain.cpp](../tests/TestMain.cpp) 中的 `TipBoundaries`、`OrderedStreakDoublesThirdTip`、`OutOfOrderResetsStreak`、`TimeoutResetsStreak`、`NoDuplicateScore` |
| Codex 辅助复核 | 组数和用例数如何对应？ | Codex 读取本地测试日志，并再次运行测试程序，输出共 94 项，通过 94 项，失败 0 项 |
| 手工验收预期 | 暂停、重开或切关会不会留下旧计时或旧画面？ | 暂停时观察加工与两种倒计时，重开后检查得分、连单和结算层，切入第三关检查外带标识 |

以上自动化结果对应 `02ab714`。[测试构建清单](../tests/CMakeLists.txt) 包含订单等核心规则，完整场景、计分器接入和面板显示仍需单独核查。比如小费函数即使给出了正确的 30 分，仍要在游戏里确认总分只增加一次，统计卡也能完整显示这笔小费。

<a id="c-4"></a>

### 4. AI 辅助开发中的局限与修正

#### 4.1 倒计时停住了，为什么开局前还可以做菜？

接入回车开始后，我收到并反馈了一个联调问题，玩家没按回车就能开始做菜。最初用来检查计时的办法只能发现秒数是否变化，无法说明玩家能否提前备料。组内随后把检查分成两部分，我负责开局状态和界面提示，A 使用这一状态限制移动、交互与加工。

这次经历让我把验证步骤改得更具体。等待时尝试移动和取料，开始后再试同一组按键，最后加工到一半暂停并重开。这样能区分输入限制、工位计时和重置流程分别出了什么问题。

**相关实现**　[GameScene::interactPlayer](../Classes/Scenes/GameScene.cpp#L827)、[GameScene::update](../Classes/Scenes/GameScene.cpp#L1286)、[Player.cpp](../Classes/Player/Player.cpp)。相关提交见第 2.2 节。

#### 4.2 文档里写的英文，正常游戏中能看到吗？

整理游戏规则时，Codex 提醒我核对订单卡上的英文说明。我追问后，对照绘制代码发现，正常图片卡靠图标表达加工方式，缺图时才会创建文字配方。如果把备用说明直接写成玩家每次都能看到的标签，读者就可能在第一关找不到这些文字。

<a id="c-record-2"></a>

<details>
<summary>开发对话 4.2　核对订单卡的正常显示和缺图处理</summary>

**我**　为什么这么写，涉及这个问题吗？

**Codex**　文档把 Chop、Cook、Chop + cook 放在“界面文字”一栏，读者可能以为正常游玩时会看到这些英文。可以用切配、加热、先切后煮来说明操作，把缺图时的显示放在资源异常处理部分。

</details>

今后检查这类说明时，我会分别看资源正常和加载失败两条路径，再决定哪些信息写进操作说明，哪些留在错误处理章节。

**相关实现**　[OrderPanel.cpp](../Classes/UI/OrderPanel.cpp#L34-L79)。B 在 `ce5c04e` 加入资源异常处理，我在 `3eb9d4a` 提取绘制代码时保留了备用文字卡。

<a id="c-5"></a>

### 5. 使用反思

这次使用 Codex 时，我最容易漏掉的是一个操作对其他模块的影响。例如“按 Enter 开始”同时关系到能否移动、能否取料和计时何时启动。“小费翻倍”还要说明跳过哪张单会中断奖励，外带附加分是否参与翻倍。把这两句话分别写成操作步骤和具体算例后，我更容易判断生成的代码是否符合小组约定。

以后我会在提出修改时同时给出成功路径和反例。例如“交第三张队首外带煎肉，剩余 40 秒得 100 分”和“同样的菜跳单交付，剩余 40 秒得 85 分”。重构时也会保留这些例子，分别核对队列返回值、计分器累计值和画面显示值，方便找到偏差出现在哪一步。

[返回团队总览](#overview)
