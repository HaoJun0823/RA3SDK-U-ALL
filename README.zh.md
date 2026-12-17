# RA3SDK-U-ALL

[English](README.md) · [下载 Alpha19.1](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha19.1) · [中文文档](docs/README.zh.md)

**Alpha19.1** 是《红色警戒 3 起义时刻》的 Windows 公开预览版。可单人对战电脑，也能测试双人或三人房间。九黎提供模组工具，蚩尤负责联机运行时。早期工具与研究资料保留在独立仓库 [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U)。

## 开始游戏

1. 安装英文版《红色警戒 3》1.12 和《起义时刻》1.0，以及能在命令行通过 `python` 运行的 Python 3.10 或更高版本。
2. 在[发布页](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha19.1)下载 **RA3SDK-U-ALL-Alpha19.1.zip**，解压到新的可写英文路径，例如 `C:\RA3U`。
3. 运行 `prepare.cmd`，依次输入两款游戏的安装根目录。程序会从本机生成资源并校验游戏副本。准备后的目录包含游戏文件，请留在本机。
4. 打开 **out** 文件夹，按下表选择入口。切换模式前请退出正在运行的游戏。

旧版玩家若遇到单人遭遇战显示客户机或无法开局，请退出所有起义窗口，运行根目录的 **Repair-Skirmish.cmd**，再启动新版。这会备份含蚩尤联机席位的遭遇战设置。

| 入口 | 用法 |
| --- | --- |
| Start-Solo.cmd | 点击 Skirmish，选择电脑对手并开始。使用起义原版程序和界面，独立目录中没有联机插件。 |
| Start-Versus.cmd 或 Versus-AB.cmd | 可选的起义双入口菜单，单开或双开。Versus 下的 Skirmish 进入单人设置，Network 进入大厅。 |
| Start-AB.cmd | 本机双开。A 建房，B 加入，两人即可准备开局。 |
| Start-ABC.cmd | 本机三开。A 建房，B 和 C 加入，地图至少需要三个出生点。 |
| LAN-A.cmd、LAN-B.cmd、LAN-C.cmd | 实验性跨电脑局域网。各电脑配置相同的 LAN.txt，每台选一个席位。详见[联机指南](docs/alpha19.zh.md)。 |

**用 Start-AB、Start-ABC 或 LAN 系列脚本启动时，Skirmish 会进入局域网大厅。** A 创建房间并选择地图，其他玩家加入并准备，最后由 A 开启倒计时。房间需要配置的真人席位全部到齐。请保持各窗口可见。暂不支持互联网匹配、地图下载和联机电脑席位。

双端和三端均通过本机传输测试，跨电脑实战仍需验证。预览版使用普通窗口和原始帧率。[显示研究资料](docs/display.zh.md)单独保留。

## 开发与许可

[从源码构建](docs/build.zh.md) · [九黎 SDK 示例](docs/sdk.zh.md) · [运行时设计](docs/runtime.zh.md) · [Alpha19.1 改动与测试](docs/alpha19.zh.md)

项目代码采用 [GNU GPL 第 3 版](LICENSE)，仅限该版本。Ultimate ASI Loader 保留[上游 MIT 许可](third_party/ual/LICENSE)。详见[组件来源](docs/components.zh.md)。本项目由社区独立开发，游戏与 EA 编译器需自行准备。
