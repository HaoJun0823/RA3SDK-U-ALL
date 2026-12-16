# RA3SDK-U-ALL

[English](README.md) · [Alpha16 公开预览](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha16) · [中文文档](docs/README.zh.md)

本项目面向《红色警戒 3 起义时刻》的模组作者与联机测试者。**九黎**提供 SDK 编译工具，**蚩尤**负责游戏运行时扩展。Alpha16 支持在**同一台 Windows 电脑**上运行一个主机和两个客户端，供公开测试。

早期的工具和部分研究资料仍保存在 [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U)。原仓库继续独立保留。

## 试玩一局

1. 安装英文版《红色警戒 3》1.12 和《起义时刻》1.0。安装 Python 3.10 或更高版本，确保命令行能运行 `python`。
2. 在[预览发布页](https://github.com/HaoJun0823/RA3SDK-U-ALL/releases/tag/alpha16)下载 **RA3SDK-U-ALL-Alpha16.zip**，解压到可写的短英文路径，如 `C:\RA3U`。
3. 运行 `prepare.cmd`，根据提示依次输入两款游戏的安装根目录。准备程序会读取本机游戏文件，原安装保持不变。
4. 运行 `out\Start-ABC.cmd`。三个窗口分别点击 **Skirmish**。A 创建比赛，选择至少有三个出生点的地图。B、C 加入并准备，最后由 A 开始。

请保持三个窗口可见。本版需要三端全部在线，暂不支持跨电脑对战、地图下载或互联网匹配。遇到问题可查阅[测试与排错](docs/testing.zh.md)。

## 制作模组或参与开发

可以从[九黎示例](docs/sdk.zh.md)开始，或[从源码构建蚩尤](docs/build.zh.md)。[运行时说明](docs/runtime.zh.md)介绍房间状态如何传入游戏逻辑。预览包附带对应源码。游戏和 EA 编译器需自行准备。

## 许可

项目代码采用 [GNU GPL 第 3 版](LICENSE)，仅限该版本。随附的 Ultimate ASI Loader 保留上游 [MIT 许可](third_party/ual/LICENSE)。各组件来源见[组件清单](docs/components.zh.md)。本项目为独立社区项目，与 Electronic Arts 无隶属关系。
