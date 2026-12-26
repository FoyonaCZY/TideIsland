# Tide Island / 潮汐岛

太平洋岛国经营游戏，UE 5.9，C++，Windows。玩家是总统。这一页写给所有参与开发的人和 agent，动手前读完，再读跟你任务有关的设计文档。

## 先读什么

| 文件 | 什么时候读 |
| --- | --- |
| `Design/GameDesign.md` | 必读。方向和全部规则 |
| `Design/ImplementationStatus.md` | 必读。已经做了什么、实测过什么 |
| `Design/CopyGuide.md` | 要写任何玩家看得见的字 |
| `Design/ArtBible.md` | 要动画面、建筑、界面 |
| `Design/EconomySources.md` | 要动经济规则。参数要有研究或数据作依据，出处记在这里 |
| `Design/Roadmap.md` | 找活干 |

## 定下来的事，不要改

1. **画风不变。** 新东西按现有画法做，老房子、树、海、小人都不重画。可以加细节。
2. **现代背景，不要古风。** 国家、领导人、公司全是虚构的。
3. **是经营，不是种田。** 不加体力、背包、送礼、亲手种地。
4. **字要少。** 标题只用两到四个字的名词，没有副标题。
5. **引导只讲数据、功能和概念，不引导玩家建造。** 引导、告警和数据页里不出现“去建某某”，也不放跳到建造工具的按钮。目标要写清楚。入口开局全部开放。
6. **经济要真实，但不是教学游戏。** 游戏里不讲课。开局不硬塞危机。经营不好，国家真的会垮。
7. **所有建筑都能国营或民营**，政府机关、廉租楼、道路和绿化除外。
8. **声音只用真实的 CC0 录音**，出处记进 `Content/Audio/Provenance.json`。不合成声音，不加背景音乐。

## 代码怎么搭的

- C++ 源码全在 `Source/TideIsland`。`Island*` 是规则和世界，`Harbor*` 是界面。
- 默认地图用 `AArchipelagoMode`。`AIslandCaptain`（APawn）拥有唯一的 `Tide::FSim` 和镜头，`AHarborHUD` 画全部 2D，`FIslandScene` 画程序化网格和环境里的活物。
- **不要再建第二份模拟，也不要加跟它抢数据的 Actor。** 测试里可以有自己的 `FSim`。
- `IslandData.h` 和 `IslandSim.h` 是数据结构的准绳。改它们，或者改 `IslandEconomics.h`，会触发近十分钟的全量编译，攒着一起改。
- 新功能做成 `FModule`（`IslandModules.h`），在 `IslandModules.cpp` 登记。每日结算、告警、界面、存档校验都有对应的钩子。
- 旧存档必须能读。加了字段就在 `Begin` 里补默认值。
- 旧原型 `TI*Character`、`TIGameMode`、`TIGameHUD`、`IslandRuntime`、`*Actor` 已经作废，不要捡回来。
- 美术是原创的程序几何，材质用 `/Game/Materials` 里的 `M_Clay`、`M_Silhouette`、`M_Lagoon`、`M_Lantern` 等，只通过 `Scripts/MakeMaterials.py` 生成，不在编辑器里手改。

## 怎么参与

1. **开自己的工作区。** 在主目录运行 `Scripts\Dev\tide new <分支名>`，会从最新的 `dev` 建好分支和目录 `<项目>-wt\<分支名>`。不要直接在主目录里改。在别的电脑上，克隆仓库后从 `dev` 拉分支就行。
2. **一次只做一块**，说清楚要动哪些文件。最容易冲突的是 `IslandCaptain*.cpp`、`IslandStage.cpp`、`HarborPlay.cpp`、`IslandPlaytest.cpp`，尽量少碰，要改就改小。
3. **做完要过检查**，见下一节。做了什么、实测了什么，写进 `ImplementationStatus.md`。没跑的检查照实说没跑。
4. **交分支，不要自己合并。** 推送分支，写明做了什么、测了什么，附截图。由负责合并的人合进 `dev`、跑全套检查、打包。
5. 收工后用 `Scripts\Dev\tide drop <分支名>` 删工作区，分支会留下。不要手动删目录：里面的 `Tools` 是指向主目录的链接。

同一台电脑上同时两三个 agent 为宜。编译和测试会自动排队，每个工作区编译后约占 12 GB。

## 命令

在自己的工作区里运行 `Scripts\Dev\tide <命令>`，Git Bash 里用 `Scripts/Dev/tide`。

| 命令 | 作用 |
| --- | --- |
| `build` | 编译 |
| `test TideIsland.Simulation` | 规则测试。另有 `TideIsland.Nation`、`TideIsland.World` |
| `test TideIsland.Balance` | 自动总统玩两年，看平衡。用环境变量 `TIDE_SEED` 换岛 |
| `verify` | 把所有页面和按钮点一遍 |
| `verify --newcomer` | 新手前十天走一遍 |
| `monkey 5,9` | 乱点，找崩溃 |
| `shoot spec.json` | 按清单截图，图在 `Saved/Reel` |
| `perf` | 帧时间 |
| `package Shipping` | 打包 |

- 改规则：前三套测试全过；动了经济还要跑 `Balance`。
- 改界面：再加 `verify`，动了引导加 `verify --newcomer`，并看截图。
- 改画面：看真实的引擎截图，不能只看代码。

需要 Python 3.10 以上，装有 Pillow。找不到时把 `TIDE_PYTHON` 设成 python.exe 的路径，引擎路径用 `TIDE_ENGINE`。`Tools/AutoSDK` 是可选的本机编译工具，没有就用装好的 Visual Studio 2022。

## 不能碰的

- **玩家的存档**在 `%LOCALAPPDATA%\TideIsland`，只能复制，不能改、不能删。手动启动打包后的游戏做检查时，必须带 `-UserDir=<别的目录>`。
- 只停自己启动的进程。玩家可能正开着游戏。
- `Tools/`、`Saved/`、`Intermediate/`、`Builds/`、`Binaries/` 不进 Git。
- 这是公开仓库。提交前确认没有密钥、邮箱、真实姓名和本机用户名，提交用 GitHub 的匿名邮箱。
