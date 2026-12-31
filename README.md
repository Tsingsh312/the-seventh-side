# 第七面 · The Seventh Side

单人掷骰构筑游戏，Windows x64，需要支持 DirectX 12 的显卡。

**[下载最新版](https://github.com/Tsingsh312/the-seventh-side/releases/latest)**　下载 zip，完整解压后双击 `TheSeventhSide.exe`。

六个宇宙的死因刻在骰子上。第七次，骰子落进了人间。

- 三名角色，三层，九位首领，108 种骰子，30 件装备。
- 开局 4 颗骰子，每轮从骰袋里抽 6 颗。先看对手这一轮打多少，再掷自己的。
- 第一层就要会挑骰子。每个精英和首领都有自己的一套，留什么、重掷什么要跟着变。
- 骰子分批解锁，每通关一层，多一批进骰池。路线每局都不同。

## 操作

| 按键 | 作用 |
|---|---|
| 空格 | 投掷，或重掷没留住的骰子 |
| 左键单击 | 留住或放开一颗骰子 |
| 左键长按 | 拿起检视，拖动旋转 |
| 回车 | 出手 |
| B / G | 看骰袋 / 看装备 |
| F1 | 查看规则 |
| F5 / F9 | 保存 / 读取 |
| Esc | 暂停、保存、设置 |

直接关闭游戏不会保存本局，退出前先按 F5 或从暂停菜单保存。

提示缺少 VCRUNTIME 或 MSVCP 时，运行压缩包里的 `Redist/vc_redist.x64.exe`。

## 从源码构建

需要 Unreal Engine 5.8 和 Visual Studio 的 C++ 工具链。把仓库放在纯英文路径下，打开 `TheSeventhSide.uproject`，按提示编译。

界面字体为思源宋体子集，许可见 `Content/Fonts/OFL.txt`。
