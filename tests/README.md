# 自动化测试 / Automated core tests

原始72项用例在联调基线 `078e35f` 上重新验证；本次 A 重构新增22项，直接调用 LevelConfig 与 InteractionManager 的生产源码。测试直接编译 Classes/Kitchen 下的实现，并调用真实的 Recipe、Order、PlateDelivery 等接口，不复制业务规则、不需要联网、不需要启动 Cocos2d-x。

## 覆盖范围

| 测试组 | 用例数 | 代表性规则 |
|---|---:|---|
| Food | 8 | 原料加工的合法状态转换、重复加工、取料限制 |
| Plate | 11 | 4份容量边界、焦食隔离、合盘失败不丢物、原对象身份 |
| Cutting | 9 | 2秒完成、工位独占、暂停与接手、不同台独立计时、非法dt |
| Stove | 10 | 5秒熟、15秒焦、20秒起火、灭火不复燃、共享加工 |
| Inventory | 10 | 有限餐盘、8秒归还、3秒洗盘、暂停交接、数量守恒 |
| Worktop | 8 | 双人经工作台传物、双向装盘、合盘与物品所有权 |
| Packing | 3 | 打包条件、3秒边界、盘子归还与餐盒转移 |
| Orders | 13 | 菜谱、超时、重复交餐、失败保留物品、外卖加分、小费边界与连击 |
| LevelConfig | 10 | 三关配置、出生点、地图尺寸与特殊工位、坐标映射、固定碰撞边界 |
| Interaction | 12 | 四方向目标、落地灭火器、相邻判定、递物距离与遮挡、玩家和灭火器碰撞 |
| 合计 | 94 | 原有72项 + 新增22项 |

## 运行（Windows PowerShell）

在项目根目录运行。下面是无需 Cocos2d-x 的独立测试构建：

```powershell
$cmake = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$ctest = Join-Path (Split-Path $cmake) "ctest.exe"
& $cmake -S tests -B build-tests-win32 -G "Visual Studio 18 2026" -A Win32 -T v145
& $cmake --build build-tests-win32 --config Debug --target OvercookedTests
& $ctest --test-dir build-tests-win32 -C Debug --output-on-failure -V
& ".\build-tests-win32\Debug\OvercookedTests.exe"
```

每一步均应成功后再执行下一步。最后一个命令显示全部94个用例的实际通过/失败总数，CTest 则报告10个测试组。

若已有根 CMakeLists.txt 中的以下配置，则可在原游戏构建目录中运行（不要重复添加）：

```cmake
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
```

```powershell
& $cmake -S . -B build-game-win32 -DBUILD_TESTING=ON
& $cmake --build build-game-win32 --config Debug --target OvercookedTests
& $ctest --test-dir build-game-win32 -C Debug -R '^Overcooked\.' --output-on-failure -V
& ".\build-game-win32\tests\Debug\OvercookedTests.exe"
```

## 结果与限制

开发时针对上述源码使用 g++ -std=c++17 -O2 -DNDEBUG 编译测试程序并实际运行：重构前72/72通过，重构后94/94通过。测试失败会输出表达式和行号并返回非零退出码；不依赖可能被 Release 禁用的 assert。Windows/MSVC 构建与 CTest 组注册需在实际项目环境再次运行验证。

新增测试覆盖纯地图和交互判断，但实际角色移动、物品所有权转移、按键、UI、关卡暂停和结算仍涉及引擎对象，不属于本套脱离引擎的单元测试。以下是建议的**人工联调验收**，尚未自动执行：

- 双人模式：P1 按 Q 向 P2 传递，P2 按 L 向 P1 传递。食材、整盘、餐盒、脏盘堆、灭火器分别验证。
- 接收方必须空手，距离不超过56个游戏坐标单位，两人间不能被工位/墙壁阻挡。失败后物品保持原归属。
- 单人、未开始、暂停和结算后皆不能递物；解除暂停后恢复操作。
- 按 R 重开后检查分数、餐盘、灭火器及玩家手持状态恢复；关卡计时结束后再判定胜负。
- 这些场景需在游戏中验证，不能与上面的94项单元测试混为一谈。

## 提交建议

提交本次实际修改的源代码、CMake配置和说明，不提交编译产物、缓存、临时素材目录或 VS 的 .vs 目录。
