# 构建与准备

> 当前公开预览请先阅读 [Alpha19 联机指南](alpha19.zh.md)。下文保留早期实现和测试记录。

[English](build.md) · [文档目录](README.zh.md)

## 选择入口

发布页的预览 ZIP 已含三个启动器、x86 插件、加载器和项目源码。GitHub 自动生成的源码包需要编译。每个版本请解压到新的可写目录，避免复用旧插件。建议使用短英文路径，兼顾原引擎的文件名限制。

从源码构建需要安装 Visual Studio Build Tools 的 C++ 桌面开发工作负载、x86 工具和 Windows SDK。脚本通过 vswhere 找到 Visual Studio，并调用 .NET Framework 4 的 x86 C# 编译器。打包工具仅依赖 Python 3.10 及以上版本的标准库，请保留断言检查。

在仓库根目录打开 PowerShell，源码版先运行以下命令。

```powershell
.\build.cmd
python -B tools/check.py
```

构建过程会在本机运行三端测试，不会启动游戏。[旧版 SDK 工具解决方案](../sdk/RA3SDK-U-Tools/RA3SDK_U.sln)单独保留，可在具备旧版 .NET Framework 目标包的 Visual Studio 中选 Release 构建。工程里已经移除旧的本机证书绑定。

## 准备本机资源

关闭其他预览实例。在编译好的仓库或解压后的预览目录中执行以下命令，将路径改为本机安装位置。

```powershell
.\prepare.cmd --ra3 "D:\Games\Red Alert 3" --ep1 "D:\Games\Uprising"
.\out\Start-ABC.cmd
```

双击 prepare.cmd 也可按提示输入路径。脚本支持 CY_RA3_DIR 和 CY_EP1_DIR 环境变量。两个目录都应在 Data 上一级，分别含英文 1.12 和 1.0 的 SKU 配置。版本信息见[组件清单](components.zh.md)。

准备程序验证 EP1 后，在本机生成六个 BIG 包，逐一核对[参考哈希](../tools/alpha16.sha256)，再准备三个副本。它会按 A、B、C 和 C、B、A 两种顺序检查回环通信，此时不会进入游戏。

三个启动器分别使用 out 下的 PairA、PairB、PairC。每个副本仅修改可执行文件的实例标识并核对哈希。参考安装共挂载 20 个资源包，光标复制到对应工作目录，三个窗口均为 800×600。请保持窗口可见。卸载时先关闭三个窗口，备份所需日志，再移除解压目录。

## 重建发布包

在干净的 Git 检出目录运行 build.cmd 后，执行 `python -B tools/package.py`。程序只打包 Git 跟踪的文件和明确列出的构建产物，逐项验证并在 dist 写入 SHA-256 校验文件。准备完成的 out 目录包含本机游戏文件，请勿上传。
