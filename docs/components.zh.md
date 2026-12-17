# 组件来源与许可

> 当前公开预览请先阅读 [Alpha19 联机指南](alpha19.zh.md)。下文保留早期实现和测试记录。

[English](components.md) · [文档目录](README.zh.md)

项目自有源码采用 [GPL-3.0-only](../LICENSE)，包括运行时、启动器、九黎工具和构建脚本。预览 ZIP 附带对应源码。六个历史 C# 工程保留已有署名。早期资料见 [HaoJun0823/RA3SDK-U](https://github.com/HaoJun0823/RA3SDK-U)。

仓库唯一跟踪的 DLL 为维护者提供的 Win32 [Ultimate ASI Loader v9.0.0](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/v9.0.0)，遵循 [ThirteenAG 的 MIT 许可](../third_party/ual/LICENSE)。构建过程以 winmm.dll 原样复制。版本来自文件元数据，表中哈希对应本次收到的文件，尚未确认与上游压缩包内的文件完全相同。整套预览版尚未在 Windows XP 验证。运行时使用 BCrypt 和 GetTickCount64，准备工具需要现代 Python。

| 本机输入 | SHA-256 |
| --- | --- |
| winmm.dll | `f8a9852c0a26e356b095661f6b85079f6f95098558f5c3453d9a96fc8cceb28e` |
| ra3_1.12.game 参考版本 | `dc54c54aa40d48bf2605cd5616f01e19fb1b3859b9dbe03dfa6dc28e6921e4b0` |
| ra3ep1_1.0.game 必需版本 | `aba6a8825a744a78487837d78ad5992962257ce68404f639d600f11deea2580b` |

游戏、官方工具、XML 库、战役内容和基于游戏生成的 BIG 均由使用者在本机准备。本项目不授予这些输入文件的许可。公开包不包含 Steam 库、游戏可执行文件、个人配置或研究日志。请使用独立的预览目录，勿将加载器放入系统目录。
