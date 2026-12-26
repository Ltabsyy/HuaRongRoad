# HuaRong Road

数字华容道，是在一个随机打乱的数字方阵中，仅有一个空白块，通过移动方块使数字重新有序的一个小游戏。

## 操作说明

1.开局通过鼠标或按数字键（0.2起）在3-10中选择难度

2.移动空白块的方法：

(1)鼠标任意键点击与空白块同行或同列的方块（0.2起）

(2)键盘WASD移动空白块（0.2起）

(3)滑动操作：鼠标按下过程中持续触发移动，即鼠标任意键拖动空白块（0.3起）

(4)滑动锁定：CapsLk键亮起时鼠标直接触发移动，按下时不触发；CapsLk键熄灭时为常规滑动（0.6起）

3.Ctrl+滚轮调整大小（0.2起）

4.按R重玩一局（0.4起）

5.按C切换着色风格（0.6起）

6.胜利条件：除右下角的左和上2个方块以外的部分被还原（0.3起）

7.胜利后在空白块位置显示用时，仍可继续游戏，但胜利后总是显示第一次胜利的用时（0.3起）

8.按Tab降一阶，按G自动解完（0.10起）

## XEGE Native 构建（macOS / Linux）

使用已解压的 XEGE 26.12 Native SDK、CMake 3.20+ 与 C++17 编译器。
macOS 使用 AppleClang（Intel / Apple Silicon）；Linux 使用 GCC 或 Clang、Cairo 与 X11 开发库（Debian/Ubuntu：`libcairo2-dev libx11-dev pkg-config`）。
Linux 需原生 X11 或 XWayland 图形会话；无需 Wine、MinGW 交叉工具链。

```sh
cmake -S . -B build -DEGE_SDK_DIR=/path/to/ege-26.12.0 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

在 `build` 目录中运行生成的程序（例如 `./build/HuaRongRoad`）。Windows 原有编译方式、DPI 初始化和游戏交互均保留。

原生模式按照 macOS 主屏幕逻辑尺寸 / Linux X11 默认屏幕尺寸选择棋盘大小；若无法读取实际屏幕尺寸，程序会输出错误并退出，不使用固定分辨率。
