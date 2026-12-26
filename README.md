# 杨戬 · 灌江口试炼

**Project YangJian V0.1.8** · Unreal Engine 5.8.4 · C++ · Windows x64 · 离线单人

枪将沉肩压枪时，按下 **Z** 架刀，或等枪尖前送的瞬间弹反。想抢先出手，可以让哮天犬扑向对手，再开天眼看准破绽，蓄力一刀破防。

这是一款以杨戬为主角的第三人称动作游戏原型。除了灌江口的三关试炼，你还可以跟着哮天犬走过月下的引魂渡，点亮两盏灯，带着一次回生的机会去沉江祭坛挑战水魈。

| 灌江口 · 镇关枪将 | 引魂渡 · 双灯已明 |
| :---: | :---: |
| ![杨戬与哮天犬迎战准备横扫的镇关枪将](Docs/Screenshots/spear.png) | ![点亮两盏引魂灯后，杨戬与哮天犬走向水门](Docs/Screenshots/ferry.png) |
| V0.1.8 实机画面 | V0.1.7 实机画面 |

[从源码运行](#从源码运行) · [打包与测试](#打包与测试) · [完整操作与战斗攻略](Docs/Gameplay.md) · [构建与验收](Docs/BuildAndTest.md)

## 从哪里开始

| 玩法 | 主菜单入口 | 第一次可以试试 |
| --- | --- | --- |
| 灌江口三关 | 选择「开始试炼」，按 Enter | 对木桩打出三次轻击，接右键重击。之后挑战天兵和镇关枪将 |
| 自由演武 | 选择「自由演武」，按 Enter | 按 F 在木桩与天兵间切换，按 G 练习枪将的突刺、横扫和下砸 |
| 寻迹 · 引魂渡 | 按 T | 按 C 让哮天犬带路，在灯台旁按 E 开天眼，再按 X 点灯 |
| 别传 · 灌江水魈 | 按 B | 直接挑战水魈。按 Q 锁定，观察脚下的水纹躲开水柱和环浪 |

使用 WASD 移动，鼠标左键轻击，右键重击，左 Ctrl 翻滚。战斗中按 Q 锁定、C 指挥哮天犬、E 开天眼，破防后靠近按 X 处决。独立包中按 Esc 暂停，编辑器内按 Esc 会停止试玩。

## 从源码运行

仓库包含 C++ 源码、地图、蓝图和美术资源。`.uasset` 与 `.umap` 使用 **Git LFS** 存储。请在本机安装引擎，独立试玩包可按下方步骤生成。

1. 在 Windows x64 上安装 Git、Git LFS、Unreal Engine 和 Visual Studio 的「使用 C++ 的游戏开发」工作负载。项目使用 DirectX 12 和 Shader Model 6。本机验证环境为 UE 5.8.4、Visual Studio Community 2026、MSVC 14.50 和 Windows SDK 10.0.26100.0。
2. 使用有仓库读取权限的 GitHub 账号，在 PowerShell 中克隆项目并拉取资源。

   ```powershell
   git clone https://github.com/hzh1014/yangjian-trials.git
   Set-Location -LiteralPath .\yangjian-trials
   git lfs install --local
   git lfs pull
   git lfs fsck
   ```

3. 关闭正在使用本项目的 UE 编辑器，将 `$engine` 改为本机安装路径下的 `Engine` 目录，编译 `YangJianEditor`。

   ```powershell
   $engine = 'D:\Epic Games\UE_5.8\Engine'
   & .\Tools\Build-Local.ps1 -Engine $engine
   ```

4. 打开 [YangJian.uproject](YangJian.uproject)，等待着色器编译完成，在编辑器工具栏点击「运行」。默认关卡为 `/Game/YangJian/Maps/L_Guanjiangkou`。

如果地图或模型无法加载，先在项目根目录执行 `git lfs pull` 和 `git lfs fsck`，确认资源已完整下载。需要生成 VS 2026 解决方案时，给构建脚本加上 `-RefreshFiles`。

## 打包与测试

关闭编辑器，回到同一个 PowerShell 会话运行下方命令。打包完成后，脚本会输出 `Local game` 和可执行文件路径。已有同版本目录时，新目录带时间戳，请相应修改 `$game`。

```powershell
& .\Tools\Build-Local.ps1 -Engine $engine -Package
$game = '.\Builds\V0.1.8\Windows\YangJian.exe'
& .\Tools\Test-Local.ps1 -Game $game -Suite Smoke
```

双击 `YangJian.exe` 即可试玩，移动时请复制整个 `Windows` 文件夹。快速测试覆盖三关流程、天眼破阵、渡口寻灯与战斗、水魈重试和弹反。查看 `Saved\Validation\Run-Smoke-*\Report.csv` 获取逐项结果。更多测试用例见[构建与验收](Docs/BuildAndTest.md)。

## 工程结构

| 目录 | 内容 |
| --- | --- |
| [Source/YangJian](Source/YangJian/) | 角色、战斗判定、敌人行为、关卡流程、HUD 和程序音效 |
| [Content/YangJian](Content/YangJian/) | 灌江口地图、试炼场、战甲和水域相关材质 |
| [Content](Content/) | 第三人称模板的模型、动画、输入与蓝图，以及地图关联的外部对象 |
| [Config](Config/) | 默认关卡、类重定向、输入、渲染和打包配置 |
| [Tools](Tools/) | 本地构建、材质生成、输入回放与回归测试脚本 |

`Builds/`、`Binaries/`、`Intermediate/`、`DerivedDataCache/` 和 `Saved/` 保留在本机。UE 编辑器可能在 `Config/DefaultEngine.ini` 中自动生成 Android File Server 的 `SecurityToken`，提交前请检查并排除本机令牌。

## 原型范围与资源来源

工程基于 Epic Games 的 Unreal Engine 5.8.4 第三人称 C++ 模板。主角沿用模板骨架与部分动画，三尖两刃刀、战甲、哮天犬和水魈使用程序生成的原型。披风与武器在快速动作中可能穿插，哮天犬和守卫暂不支持复杂障碍物寻路。

仓库未附开源许可证。模板代码和资源保留原有权利声明，复用或分发前请确认相应授权。
