# Overcooked

2026程序设计范式期末项目——限时餐厅



\## Windows 构建



环境：Cocos2d-x 4.0、Visual Studio 2026、v145 C++ 工具集、支持 VS 2026 生成器的 CMake（4.2 或更新版本）。



在仓库根目录打开 PowerShell，把下面第一行的路径换成自己电脑上的 Cocos2d-x 源码目录。该目录里应有 `cocos` 和 `cmake` 文件夹。



```powershell

$engine = 'D:\\你的路径\\cocos2d-x-4.0'

cmake -S . -B build-game-win32 -G "Visual Studio 18 2026" -A Win32 -T v145 "-DCOCOS2DX\_ROOT\_PATH=$engine"

cmake --build build-game-win32 --config Debug --target Overcooked

$game = ".\\build-game-win32\\bin\\Overcooked\\Debug"

Start-Process "$game\\Overcooked.exe" -WorkingDirectory $game

```



当前工程骨架基于 Cocos2d-x 4.0 自带的 C++ 模板 `templates/cpp-template-default`。首次运行会显示 Hello World。

