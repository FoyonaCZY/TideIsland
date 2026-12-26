# Tide Island / 潮汐岛

太平洋岛国经营游戏，UE 5.9，C++，Windows。

## 代码

- 源码全在 `Source/TideIsland`。`Island*` 是规则和世界，`Harbor*` 是界面。
- `AIslandCaptain` 拥有唯一的 `Tide::FSim` 和镜头，`AHarborHUD` 画 2D，`FIslandScene` 画程序化网格。不要再建第二份模拟。
- 数据结构看 `IslandData.h` 和 `IslandSim.h`，功能模块的接口看 `IslandModules.h`。
- 旧存档要能继续读。
- 材质由 `Scripts/MakeMaterials.py` 生成。

## 分工

- 从 `dev` 拉自己的分支，做完推送分支，由负责合并的人合进 `dev`。
- 同一台电脑上用 `Scripts\Dev\tide new <分支名>` 开独立目录，用 `Scripts\Dev\tide drop <分支名>` 删。里面的 `Tools` 是指向主目录的链接，不要手动删目录。

## 命令

在自己的目录里运行 `Scripts\Dev\tide <命令>`，Git Bash 里用 `Scripts/Dev/tide`。

| 命令 | 作用 |
| --- | --- |
| `build` | 编译 |
| `test TideIsland.Simulation` | 规则测试。另有 `TideIsland.Nation`、`TideIsland.World`、`TideIsland.Balance` |
| `verify` | 把所有页面和按钮点一遍，加 `--newcomer` 走新手前十天 |
| `monkey 5,9` | 乱点，找崩溃 |
| `shoot spec.json` | 按清单截图 |
| `package Shipping` | 打包 |

需要 Python 3.10 以上和 Pillow，路径用 `TIDE_PYTHON` 指定。引擎路径用 `TIDE_ENGINE` 指定。

## 不能碰的

- 玩家存档在 `%LOCALAPPDATA%\TideIsland`，不能改、不能删。检查打包后的游戏时带 `-UserDir=<别的目录>`。
- 只停自己启动的进程。
- `Tools/`、`Saved/`、`Intermediate/`、`Builds/`、`Binaries/` 不进 Git。
- 这是公开仓库，不要提交密钥、邮箱和本机用户名。
