# Classic17 本机实验

> 当前公开预览请先阅读 [Alpha19 联机指南](alpha19.zh.md)。下文保留早期实现和测试记录。

[English](classic.md) · [文档目录](README.zh.md)

本次实验基于本机 Alpha16 代码和六个已有战役包。改动仅保留在本地，公开的 Alpha16 预览包没有更新。经典配置读取本机游戏资源，依赖当前电脑的目录结构。

## 启动入口

| 脚本 | 用途 |
| --- | --- |
| Classic-Desktop.cmd | A 单开，主屏分辨率，无边框 |
| Classic-Window.cmd | A 单开，800×600 无边框 |
| Classic-ABC.cmd | 经典菜单，一主机两客户端 |
| Uprising-Desktop.cmd | 起义菜单，桌面分辨率无边框 |
| Uprising-ABC.cmd | Alpha16 的起义菜单及三端窗口模式 |

经典模式使用原版六组主菜单。Versus 下有 Skirmish、Online 和 Network。Network 继续进入三人局域网房间。Online 仅预览离线大厅，比赛列表为空，建房和加入没有接入互联网服务。档案统计由原控件发起查询，没有填充虚构的账号数据或玩家。

[界面生成器](../tools/classic.py)检查了 27 条战役地图路径、27 套简报资源和 30 部主要过场的视频及配音键。另有三个备用结局标识未匹配到已验证的媒体资源。界面使用合并后的 RA3 1.12 资源，运行时仍要求 EP1 1.0。战役模组使用三个原版阵营，起义战役保留独立的启动路径。两款游戏的本机安装均有六张 PC 教程地图。存在合作指挥官地图并不能证明 EP1 会在课程列表中列出它。

## 使用本地资源重建

先按 [Alpha16 的准备说明](build.zh.md)设置 CY_RA3_DIR 和 CY_EP1_DIR。编译并准备运行时后，把 out/Assets 的六个 BIG 复制到新测试目录的 Assets 下。需要此前生成的 CYClassic 配置、同目录 mod.xml 及 CYMaps、Films00、Films01、CYNames、CYText。公开源码中不包含这些本机输入。路径请使用短英文目录。

```powershell
python -B tools/classic.py --out ..\Classic17 --story "D:\Local\classic\CYClassic_1.0.skudef"
python -B tools/stage_classic.py --out ..\Classic17
```

第二条命令只检查三端启动配置，不会进入游戏。测试目录包含本机安装文件副本与游戏资源，请勿分发。

## 验证边界

菜单、影片播放、教程枚举、统计和滚屏仍需进游戏确认。F10 切换五像素边缘区。鼠标移出、窗口失焦、按住修饰键或按下鼠标左右键时，程序会释放模拟方向键。鼠标不会被全局锁住。高 DPI 时需核对可见边缘与客户区是否重合。

计时检查发现消息循环与模拟流程附近存在共用的计时状态。修改游戏速度可能破坏同步，本次没有启用 60 或 120 帧。后续需要在三个窗口同时记录实际画面提交时间和模拟时间。16 毫秒的输入定时器不代表画面刷新率或游戏逻辑帧率。