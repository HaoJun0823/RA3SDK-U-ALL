# 九黎 SDK

[English](sdk.md) · [文档目录](README.zh.md)

## 编译第一个资产

请准备 Windows 版 MODSDK-X。目录中应有 tools/BinaryAssetBuilder.exe、Schemas_EP1、SageXml_EP1、Art，以及包含 Static、Global、Audio 三份清单的 builtmods。编译 x86 BAB 插件需要启用 .NET Framework 3.5。这些依赖保留在本机。

```powershell
$env:CY_EP1_DIR = 'D:\Games\Uprising'
$env:RA3_SDK = 'D:\Tools\RA3 MODSDK-X'
python -B jiuli/tools/ep1_hash.py
python -B jiuli/tools/build_mod.py jiuli/examples/dynamics/mod.xml Dynamics
```

[示例](../jiuli/examples/dynamics/mod.xml)将 MaximumContacts 设为 2304。每次编译会生成独立的 jiuli/builds/Dynamics_* 目录，包含 BIG、模组 SKU、Play.cmd、编译日志和资产清单。在同一环境运行 Play.cmd 可测试独立模组。三窗口启动器使用另一份配置。制作自己的模组时，入口文件名为 mod.xml，模组名用 1 至 15 个英文字母或数字，以字母开头。

## 从 XML 到游戏资源

1. [build_mod.py](../jiuli/tools/build_mod.py) 把编译工具和 EP1 架构文件复制到临时目录。[registry.py](../jiuli/tools/registry.py) 根据 [Probe.cs](../jiuli/Probe.cs) 构建 Jiuli.dll，更新副本的 XML 插件注册。原编译器安装保持不变。
2. BAB 产出 v6 链接流。[sage_stream.py](../jiuli/tools/sage_stream.py) 核对流长并转换文件前缀。清单头从 48 字节变成 52 字节，单条资产记录仍占 48 字节。bin、relo、imp 三个文件的头从 4 字节变成 8 字节。转换前缀不会自动改变资产正文。
3. [ep1_hash.py](../jiuli/tools/ep1_hash.py) 从本机 EP1 清单提取全局哈希和类型映射，在记录偏移 8 处写入类型哈希，再利用当前包与游戏目录解析引用。每条引用由类型、实例两个小端 32 位整数构成。实例名对应多个类型时，先检查引用方的官方记录。两套参考序列一致时才能按出现次序匹配。一个明确的兼容分支在候选为 61D7EA40 和 F0F08712 时把 B22F87C9 映射到后者。仍无法判断就停止，若输出了 dependencies.csv，可在其中追查依赖。
4. 如果清单缺少流依赖，工具补入 static、global 和 audio。打包时，把四个流分别写到默认、低、中画质路径，再逐项读回十二个条目。这样能验证包结构，界面和实际游戏效果仍需进游戏测试。

## 哈希与兼容范围

[FastHash](../jiuli/tools/fasthash_check.py) 按字节运算，结果按 32 位截断。本项目这些标识符以字节长度为种子，GameObject 的结果为 942FFF2D。类型名和界面命令名要保留大小写，实例名归一化规则需另行核对。类型 ID 可以跨版本保持不变，类型布局哈希却发生变化。即使哈希一致，仍需检查字段偏移、导入表和弱引用。

[参考类型表](../jiuli/tools/types.csv)来自 SDK 和游戏的三组清单。251 行中有 188 行一致、53 行不同、10 行仅在 EP1 样本中出现。早期 146 类中有 34 类差异的统计使用了较小的样本。重建结果写入 out/types.csv，便于和参考表对照。

新增的十行涵盖 DynamicsSettings、AudioEventOverridable、两类音乐条件、两类主菜单人物数据、ScenarioManagerData、UIScenarioMapPreview、UIMouseTacticalRedAlertButton 和 YurikoHotKeys。各适配器的支持范围不同。[音频适配器](../jiuli/tools/audio_ep1.py)临时转换入口 XML 的直接子节点，再恢复类型、名称和相关引用。人物图片使用本机纹理 ID。[挑战管理器](../jiuli/tools/scenario.py)从 ScenarioTemplates.xml 和本机 StaticStream 推导弱引用，要求原数据重编码后逐字节相同才允许继续。新增任意弱引用、复杂继承和深层嵌套 Include 仍属实验范围。

## 旧版工具

[历史解决方案](../sdk/RA3SDK-U-Tools/RA3SDK_U.sln)保留了用于检查字符串和类型的 StringTrapper、TypeHashReader，以及修正清单头、数据流头、资产记录和类型哈希的四个工具。使用旧工具前请备份文件。上面的九黎流程已串联编译、引用解析和打包。
