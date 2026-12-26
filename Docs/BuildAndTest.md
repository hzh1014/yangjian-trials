# V0.1.8 构建与验收

首次克隆请先按 [README 的构建步骤](../README.md#从源码运行) 拉取 Git LFS 资源并编译。下文的 `Builds\V0.1.8\Windows\YangJian.exe` 指本机生成的独立包。如果打包目录带时间戳，请将示例中的路径替换为构建脚本输出的实际路径。

## 枪法与命中帧

测试通过角色输入触发战斗，在命中时记录双手到枪杆预设握点的最大距离、枪轴方位角、仰角和枪尖的前伸距离。逻辑判定沿用原近战扇区，视觉动作不修改敌人伤害、前摇和枪尖碰撞。帧率切换用于验证动作采样与判定时机。

```powershell
$game = '.\Builds\V0.1.8\Windows\YangJian.exe'
foreach ($case in 'Duel','Chain','Counter','Pin','Haste','Disarm','Distance','Shock','Beyond'){
    & .\Tools\Test-Spear.ps1 -Game $game -Case $case -Render -Audio
}
```

Duel 和 Chain 验证普通天兵、枪将三种来招及音效。Counter、Pin、Disarm 分别检查弹反、哮天犬牵制和处决倒地。Haste 让枪将进入二阶段，Distance 检查后撤脱离判定不掉血。Shock 与 Beyond 在蓄力下砸前分别后退 11 和 13 帧，验证 2.9 米判定内外。LimbIK.h 在杨戬与守卫间共用双关节求解，OneShot.h 管理附着到场景的短音效。

## 渡口与整体验收

从标题菜单进入 T 寻灯，独立运行引魂渡。运行以下脚本时，游戏保持离屏渲染，测试槽与玩家存档分离。

```powershell
$game = '.\Builds\V0.1.8\Windows\YangJian.exe'
& .\Tools\Test-Ferry.ps1 -Game $game -Case Battle -Render
& .\Tools\Test-Local.ps1 -Game $game -Suite All -Render -Audio -Rates
```

- Test-Ferry 覆盖寻灯、先点右灯、天眼失效、重复点灯、提前穿门、镜头朝向、场地边界、R 重试、标题菜单进出、回生、通关和直接挑战的奖励隔离。
- Test-Local 支持 Smoke、Story、Core、All。分别用于快速试玩验证、两条水魈入口、基础战斗与三关、全部场景。-Render 启用 DX12 离屏截图，-Audio 启用战斗、渡口和水魈音效检查，-Rates 增加 60 与 90 固定步长用例。命令行运行后，Saved/Validation/Run-* 下有逐项记录和 Report.csv。该脚本不修改正式存档，不等同于人工手感或听感验证。
- 原型资源增加 M_River_Pier 栈桥和 M_River_Lotus 阵纹，均通过 Tools/BuildRiver.py 生成。渡口水声、开眼、点火与回生音效复用河面音效的运行时合成器。

## 刀法与输入回归

`Tools/Replay.ps1` 为独立包提供可重复的输入、固定步长和分离的测试槽。脚本通过 Development 版控制台派发按键，测试结束将输入文件移到 Saved/Validation。运行中不要移动正在测试的 Windows 文件夹。UE 的 `Input.-key` 会清空其他按住的测试键。需要保留其他按键时，Reset 用例通过 `YJ.Key Down F` 和 `YJ.Key Up F` 只向本地玩家控制器派发一次按下和松开。该命令仅在 Development、单机且指定正整数 `-YJTestSlot` 时生效。

```powershell
$game = '.\Builds\V0.1.8\Windows\YangJian.exe'
foreach ($case in 'Thrust','Soft','Tap','Plunge','AirMiss','Break','Eye','Reset','Pause','Low','Cancel','JumpRetry','Interrupt') {
    & .\Tools\Test-Blade.ps1 -Game $game -Case $case -Render:($case -in 'Thrust','Plunge','Eye','Soft','Break','Cancel')
}
& .\Tools\Test-Handling.ps1 -Game $game -Render
foreach ($rate in 60,90) {
    foreach ($case in 'Thrust','Plunge','Tap') {
        & .\Tools\Test-Blade.ps1 -Game $game -Case $case -Rate $rate
    }
}
```

Thrust、Soft、Tap 检查蓄满、提前松手和轻点时只命中一次。Plunge 采样起跳、腾空、落地高度，AirMiss 检查远处落地不造成伤害。Break 和 Eye 检查架势与天眼。Reset、JumpRetry、Pause 检查重置及暂停期间无延迟伤害。Low 检查体力不足 42 时保留普通重击。Cancel 检查蓄力转翻滚的体力、方向和伤害。Interrupt 检查敌人来袭能中断蓄力。Test-Handling 检查暂停时松开冲刺键及同帧输入方向和翻滚。固定步长只验证逻辑，不用于估算实际帧率。

## 沉江祭坛资源与音效

`Content/YangJian/River` 存放八个原型材质。石纹、砖瓦、夜空、水面、预警阵纹、水幕、栈桥和灯台阵纹分别对应 Paving、Masonry、NightSky、Water、Seal、Spindrift、Pier 和 Lotus。创建脚本 `Tools/BuildRiver.py` 通过本机 UE Python 命令行运行，只生成缺失项。项目已有资源时不用重新运行。要迭代着色器，先用新资源名生成，再切换引用并完整烘焙。不要在命令行中清空已被 C++ 默认对象引用的材质表达式。

`RiverRules.h` 的距离单位为厘米，水柱和环浪的边线均计入伤害区。判定使用角色胶囊中心。水幕只负责命中瞬间的表现，水纹动画与敌人共用前摇时间。音效在运行时生成，打包不依赖 Python 或外部音频文件。

## 沉江祭坛独立包测试

在工程根目录运行以下 PowerShell 命令。脚本以独立测试槽从标题进入，检查战斗与进度日志，输入文件和日志保存在 Saved/Validation。

```powershell
foreach ($case in 'Clear','Retry','Escape','Surge','Return','Claw','Outer') {
    & .\Tools\Test-River.ps1 -Case $case -Render -Audio:($case -in 'Clear','Claw')
}
```

Clear 检查水脉破防、处决、二阶段、环浪内圈无伤、击败演出与返回主菜单。Retry 检查格挡无法防水攻、战败重来与 R 重试。Escape 检查脱离水柱范围后无伤。Surge 检查环浪危险带命中。Return 使用测试槽先通第一关，经标题菜单进入别传，暂停退出后继续第二关，核对仅第一关完成时写入进度。

带 -Audio 时还检查音效触发顺序，实际音量和听感需人工确认。Claw 检查弹反裂爪削减 50 点架势。Outer 检查向外跑出环浪危险带后无伤。

## 开发基线

用 UE 5.8.4 的 Win64 Development 配置进行本地测试。项目使用 DirectX 12、Shader Model 6、TAA 和常规阴影。默认窗口为 1920 × 1080，帧率上限为 60，画质起点为中档。已关闭 Lumen、硬件光线追踪、Nanite 和动态模糊。帧率上限只是设置值，性能需单独实测。

入口关卡为 `/Game/YangJian/Maps/L_Guanjiangkou`，由 `BP_ThirdPersonGameMode` 分配角色和控制器。`DefaultEngine.ini` 里保留了从 Epic 原始模板到 YangJian 模块和三个原生父类的重定向。修改蓝图或重命名资源时请在 UE 内容浏览器中操作。

## 本机快速构建

关闭正在使用的 UE 编辑器后，在项目根目录运行以下命令。只需验证 C++ 时省略两个参数即可。

```powershell
& .\Tools\Build-Local.ps1 -RefreshFiles -Package
```

脚本按 DefaultGame.ini 的 ProjectVersion 创建独立目录。已有同版本目录时，会在新目录后附加时间戳。默认引擎位置为 D 盘的 UE 5.8。编译、工程文件和烘焙日志都保存在 Saved/Validation。脚本只在本机生成 Development 包，完成后控制台会显示实际启动文件。测试时将这个文件路径传给各脚本的 `-Game` 参数。

## 从项目根目录编译

以下命令在 PowerShell 中运行。第一次编译会建立预编译头和本地缓存，耗时较长。16 GB 内存机器建议关闭编辑器后再打包。

```powershell
$engine = 'D:\Epic Games\UE_5.8\Engine'
$project = (Resolve-Path -LiteralPath '.\YangJian.uproject').Path
& "$engine\Build\BatchFiles\Build.bat" YangJianEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=1 -NoEngineChanges
if ($LASTEXITCODE -ne 0) { throw 'Editor build failed' }
```

编辑 C++ 可打开项目根目录的 `YangJian.sln` 或 `YangJian.slnx`。如需重新生成，右键 `YangJian.uproject` 选择生成 Visual Studio 项目文件，或执行下面的命令。

```powershell
& "$engine\Binaries\ThirdParty\DotNet\10.0\win-x64\dotnet.exe" "$engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll" -ProjectFiles "-Project=$project" -game -rocket -2026
```

## 打包

先确认上述编辑器模块编译成功。以下命令沿用同一个 PowerShell 会话，每次输出到新目录。只烘焙默认地图及其依赖。最后一个参数在本机 16 线程 CPU 上为着色器编译留出约 3 个工作进程。

```powershell
$output = Join-Path (Split-Path -Parent $project) ('Builds\' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$params = @(
    'BuildCookRun', "-project=$project", '-platform=Win64', '-clientconfig=Development',
    '-build', '-skipbuildeditor', '-cook', '-map=/Game/YangJian/Maps/L_Guanjiangkou',
    '-stage', '-pak', '-iostore', '-archive', "-archivedirectory=$output",
    '-noP4', '-unattended', '-utf8output', '-ubtargs=-MaxParallelActions=1',
    '-AdditionalCookerOptions=-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=13'
)
# Zen 的本地 IPv6 地址在 .NET 中带方括号。只在打包期间补充本机例外。
$previousNoProxy = $env:NO_PROXY
try {
    $env:NO_PROXY = "$previousNoProxy,localhost,127.0.0.1,::1,[::1]"
    & "$engine\Build\BatchFiles\RunUAT.bat" @params
    if ($LASTEXITCODE -ne 0) { throw 'Win64 packaging failed' }
} finally {
    $env:NO_PROXY = $previousNoProxy
}
```

## Demo 全流程验收

启动默认显示主菜单。TrialFlow.cpp 管理页面、试炼和本地检查点，TrialMenu.cpp 使用 UE 随包字体绘制中文。主菜单及暂停页使用真实游戏暂停，菜单按松键事件操作。测试脚本使用独立的随机 Test_Trial 存档，避免读写玩家进度。

~~~powershell
& .\Tools\Test-Demo.ps1
& .\Tools\Test-Demo.ps1 -Game .\Builds\V0.1.8\Windows\YangJian.exe -Render
~~~

依次验证主菜单、暂停、设置保存、木桩通关、再次启动继续天兵战、精英战败重试、继续精英战、结算后重启和自由演武中暂停敌人攻击。DX12 截图用于检查文字、布局和战斗画面。原有 Test-Combat、Test-Movement、Test-Court 使用 -YJPractice 直达自由演武，保持固定帧输入与场地基线。它们无法替代默认入口测试。

## 角色外观验收

Source/YangJian/Regalia.cpp 使用 UE 自带的 ProceduralMeshComponent，在启动时按活动部位合并网格。材质 Content/YangJian/Regalia/M_Regalia 读取顶点 RGB 和发光遮罩 A。Tools/BuildRegalia.py 是材质生成源文件，已有材质时会跳过，日常编译无需重跑。

战斗脚本会检查十三个挂点和材质加载。用 Eye、Hound、Feedback、Roll 加 -Render 检查天眼、扑击、挥刀和翻滚。目视检查正面眉心与胸甲，背面披风及其金边，翻滚时应保留战甲、隐藏长刀和披风，起身后恢复。切换训练、重试后确认外观无残留或重叠。

## 灌江口试炼场

直接打开 Content/YangJian/Maps/L_Guanjiangkou。石台和四侧边界阻挡角色，装饰物不参与碰撞。保留旧模板关卡用于对照。新场景使用 CourtCluster 里的实例化静态网格，材质在 Content/YangJian/Court。可在编辑器里按组修改实例。Boundary 是游戏中隐藏的碰撞墙，编辑器里可选中后按 H 暂时隐藏。

Tools/BuildCourt.py 是生成原型的 UE Python 脚本，日常构建无需运行。需要重新生成一份时，在脚本副本中把 path 改到空目录，避免覆盖手工编辑。用 UnrealEditor-Cmd 加载工程并传入 -run=pythonscript、-script="脚本绝对路径"、-EnablePlugins=PythonScriptPlugin、-nullrhi 和 -unattended。运行时不依赖 Python。

在项目根目录检查独立包，第一条检查出生、落地和四边阻挡，第二条用 DX12 离屏记录出生处帧率。性能测试采用真实时间和默认帧率上限。

~~~powershell
.\Tools\Test-Court.ps1
.\Tools\Test-Court.ps1 -Profile
~~~

## 移动验收

编译成功后可独立执行第一条命令。第二条针对上一步生成的完整 Windows 包。输入测试只在测试进程内生效，使用 UE 的 Development 控制台按帧注入按键，不依赖全局键盘事件。

```powershell
& .\Tools\Test-Movement.ps1
& .\Tools\Test-Movement.ps1 -Game "$output\Windows\YangJian.exe" -Render
```

测试以固定的 1/30 秒模拟步长检查地图、前进、左 Shift 加速与恢复、跳跃落地、平地跟随和原地转动镜头。运行日志在 `Saved\Validation`，脚本失败会抛出错误。加上 `-Render` 后会检查 DX12 设备和最终的 1920 × 1080 离屏分辨率，并在跳跃时请求截图。这套固定步长测试不能用于测量真实帧率。

人工试玩时，从出生点走到坡下再返回，试着在墙角旋转视角，同时观察镜头遮挡、落地衔接和转向手感。记录问题时请附版本、按键顺序和现场截图。

## 战斗验收

在项目根目录用 PowerShell 运行。下方命令默认测试已归档的 V0.1.8，验证新包时将 `$game` 换成上面打包生成的入口。编辑器测试不带 `-Game`，使用工程内已编译的模块。

```powershell
& .\Tools\Test-Combat.ps1 -Case Combo
$game = '.\Builds\V0.1.8\Windows\YangJian.exe'
& .\Tools\Test-Combat.ps1 -Game $game -Case Feedback -Render -Audio
& .\Tools\Test-Combat.ps1 -Game $game -Case Perfect -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case SafeRoll
& .\Tools\Test-Combat.ps1 -Game $game -Case Hound -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Follow
& .\Tools\Test-Combat.ps1 -Game $game -Case Pin
& .\Tools\Test-Combat.ps1 -Game $game -Case Recall
& .\Tools\Test-Combat.ps1 -Game $game -Case Eye -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Early
& .\Tools\Test-Combat.ps1 -Game $game -Case Expire
& .\Tools\Test-Combat.ps1 -Game $game -Case Elite -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Break -Render
foreach ($case in 'Block','Parry','Riposte','EyeParry','Release') {
    & .\Tools\Test-Combat.ps1 -Game $game -Case $case -Render
}
& .\Tools\Test-Combat.ps1 -Game $game -Case Cancel -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Commit -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Reserve
& .\Tools\Test-Combat.ps1 -Game $game -Case Footwork -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Finish -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Duel -Render -Audio
& .\Tools\Test-Combat.ps1 -Game $game -Case Retry -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Evade
& .\Tools\Test-Combat.ps1 -Game $game -Case Combo -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Roll -Render
& .\Tools\Test-Combat.ps1 -Game $game -Case Miss
& .\Tools\Test-Combat.ps1 -Game $game -Case Stamina
& .\Tools\Test-Combat.ps1 -Game $game -Case Collision
& .\Tools\Test-Combat.ps1 -Game $game -Case Reset
& .\Tools\Test-Movement.ps1 -Game $game -Render
```

| 用例 | 检查内容 |
| --- | --- |
| Combo | 三连击伤害顺序与消耗、承受反击、重击击破、木桩重置、体力恢复 |
| Roll | 第三击后在反击判定前翻滚，检查玩家位置变化及免伤 |
| Miss | 退离木桩后重击，检查出招且未造成伤害 |
| Stamina | 连续四次重击请求，仅三次成功，第四次因体力不足被阻止，随后恢复 |
| Collision | 斜向翻滚撞向木桩，依据实际碰撞半径检查停止距离，误差不超过 1 厘米 |
| Reset | 空中右键只打出一次坠岳，不触发地面重击，落地后两个独立轻击均为第一段 |
| Elite | G 进入精英模式，验证突刺、横扫、蓄力伤害序列，死亡重试及 F 返回训练 |
| Break | 两次重击破防，验证第一击未打断，半血切阶段、恢复架势与三连追击 |
| Block | 持续架刀挡住两击，体力从 100 到 70 再到 40，第三击蓄力击穿防御，生命剩 65 |
| Parry | 精准弹反打断精英突刺，剩余架势 50，无横扫追击 |
| Riposte | 弹反普通守卫破防，按 X 处决并击败守卫 |
| EyeParry | 天眼弹反直接击破精英架势，处决后剩余生命 105，架势恢复至 100 |
| Release | 提前松开 Z 后受到完整伤害，未破防时按 X 无效 |
| Cancel | 缓存轻击后按 S 和左 Ctrl，验证后滚位移、体力和连击重置 |
| Commit | 重击前摇不能翻滚，命中后收招可以取消，体力剩 48 |
| Reserve | 体力仅剩 18 点时闪避失败，保留已缓存的第三刀并剩 2 点体力 |
| Footwork | 木桩前三轻一重，每次接近至少 8 厘米，最终间距 134–140 厘米，四击不落空并击破木桩 |
| Finish | 哮天犬牵制接天眼重击破防，持续攻击至胜利，DX12 下检查击倒落地高度、镜头侧视和回正，回正后镜头与场地原点的水平距离至少 3 米 |
| Duel | F 进入单挑，Q 锁定，验证追击、前摇、两次重击打断及击倒、自动解锁 |
| Retry | 玩家承受四次伤害，死亡后 R 重试，验证恢复满血和重新追击 |
| Evade | 近身翻滚躲避攻击，随后切回木桩训练 |
| Eye | 预警后开眼，重击打出 90 点伤害，打断攻击并关闭天眼 |
| Early | 破绽出现前轻击仅打出正常的 14 点伤害 |
| Expire | 检查敌人首次伤害延迟、天眼自动结束、重复开启限制、神力恢复及重试重置 |
| Hound | 扑击打断守卫，天眼重击后守卫剩余 10 点生命，玩家无伤 |
| Follow | 在木桩模式前进后，检查哮天犬的实际位移 |
| Pin | 冷却期拒绝重复指令，牵制结束后守卫恢复攻击，冷却结束可再次命中 |
| Recall | 扑击中重试，确认旧指令取消，新一轮可立即指挥，随后切回木桩 |
| Feedback | 检查重击前后守卫位置、轻重击停顿与恢复、音频播放请求、重击后能否接轻击 |
| Perfect | 在命中前短时间翻滚，免伤且体力从 78 恢复至 93 |
| SafeRoll | 提早翻滚，确认普通免伤没有触发完美奖励 |

单挑逻辑在 `DuelGuard.cpp` 和 `DuelSession.cpp`。切换、锁定和重试在按键释放时触发。开启 `-Audio` 可从日志确认打击音播放请求，仍需人工试听音量。检查视角时可绕守卫横移，再按 Q 解除锁定。

自动测试用 UE 控制台模拟按键。使用 `-Render` 时会在独立包的 `YangJian\Saved\Screenshots\Windows` 生成截图。人工检查武器随手部移动、连段衔接、翻滚姿态、预警时间和 HUD 可读性。伤害使用单次扇区判定，武器网格只负责显示，后续更换动画时需要重新校准有效帧。

## V0.0.1 本机验收记录

- 当时的本地试玩入口为 `Builds\V0.0.1\Windows\YangJian.exe`。复制时保留整个 Windows 目录。
- 编辑器及游戏目标编译通过。587 个资源包完成烘焙，0 个错误，1 条主机名解析警告。首次归档时代理阻断了本机 Zen 请求，补充上述进程内例外后，复用已烘焙内容完成归档。分步日志为 `BuildEditor.log`、`PackageWin64.log` 和 `ArchiveWin64.log`。
- 编辑器游戏模式和 Win64 独立包测得相同的位移。正常移动、加速、松键后各取 7 个模拟步，分别为 105.0、151.7、105.0 厘米。跳跃采样高度为 124.7 厘米，落地位置通过检查。独立包另行验证了左右横移、后退和镜头俯仰。
- 编辑器无界面运行时有 21 条编辑器 UI 注册警告。最终独立包两次输入测试均为 0 错误、0 警告。首次加载时可能短暂卡顿，尚未做持续帧率测试。场地和跳跃截图位于 `Saved\Validation\V0.0.1-Arena.png` 和 `Saved\Validation\V0.0.1-Jump.png`。
