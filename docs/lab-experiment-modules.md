# 实验室实验模块覆盖矩阵

> 需求来源：`格物山河 需求.md` 第 7.A.3 / 7.A.4 / 7.A.4.1 节。
> 本文档登记每个 `PHY-*` / `CHEM-*` 模块的实现状态、求解器入口、数据来源与验收容差。
> 全部求解器为纯 C++ 静态函数（`double`、SI 单位），不依赖 Actor/World/UEngine，满足 12.9 UE6 可移植性要求。
> 本轮**只写代码与数据资产，未做渲染/编译测试**（按当前任务要求）。

## 1. 物理模块（`PHY-*`）

| 编号 | 模块 | 可玩实验 + 对照 | 求解器 | 关键公式 | 验收容差 |
|---|---|---|---|---|---|
| `PHY-SOUND` | 声学 | 驻波共振 / 多普勒对照 | `GwsAcousticsSolver` | `f_n=n·v/2L`、多普勒、`L=10log10(I/I0)` | 共振频率 ≤ 2% |
| `PHY-OPTICS` | 光学 | 斯涅尔折射 / 双缝干涉对照 | `GwsOpticsSolver` | Snell、TIR、薄透镜、Cauchy、`Δy=λL/d`、Malus、`t=nd/c` | 几何 ≤ 2%；条纹 `λL/d` |
| `PHY-THERMO` | 热学 | 卡诺效率 / 相变潜热对照 | `GwsThermoSolver` | Fourier、Newton 冷却、Stefan-Boltzmann、`Q=mL`、Carnot | 相变平台正确；η ≤ η_Carnot |
| `PHY-CIRCUIT` | 电学 | 欧姆内阻 / 串并联对照 | `GwsCircuitSolver`、`GwsCircuitTopology` | MNA + LU、`U=E−Ir` | 对比 SPICE ≤ 1%；RLC 阻尼 ≤ 2% |
| `PHY-FIELD` | 电场磁场 | 法拉第感应 / 洛伦兹力对照 | `GwsElectromagneticsSolver`、`GwsInductionSolver` | 库仑、洛伦兹、`ε=N·dΦ/dt`、霍尔 | 感应电动势 ≤ 3% |
| `PHY-MECH` | 力学 | 单摆 / 抛体对照 | `GwsMechanicsSolver`、`GwsMechanicsAdvanced` | `T=2π√(L/g)`、斜面、碰撞、浮力、伯努利 | 低摩擦能量 ≤ 2% |
| `PHY-REL` | 相对论 | 时间膨胀 / 质能对照 | `GwsRelativitySolver` | `γ=1/√(1−β²)`、长度收缩、`E=mc²`、红移、弱场透镜 | γ ≤ 1%（v≤0.9c） |
| `PHY-GRAV` | 重力与天体 | 抛体 / 开普勒第三定律对照 | `GwsMechanicsAdvanced`、`GwsCelestialMechanics` | 抛体、`T²∝a³`、开普勒轨道 | 轨迹 ≤ 2%；开普勒三 ≤ 2% |

## 2. 化学模块（`CHEM-*`）

| 编号 | 模块 | 可玩实验 + 对照 | 求解器 | 关键公式 | 验收容差 |
|---|---|---|---|---|---|
| `CHEM-ATOM` | 原子与周期律 | 电子排布 / 周期表对照 | `GwsAtomSpectraSolver::ElectronConfiguration` | Madelung 构造原理 + Cr/Cu 反常 | 排布与构造原理一致 |
| `CHEM-SPECTRA` | 原子谱线 | 巴尔末系 / 莱曼系对照 | `GwsAtomSpectraSolver`、`GwsSpectrumSolver` | Rydberg（约化质量修正）、Bohr 能级、波长→RGB、谱线指纹 | 可见光 ≤ 0.1 nm；其余 ≤ 0.5% |
| `CHEM-ORBITAL` | 电子云与轨道 | 节点计数 / 电子云打点对照 | `GwsOrbitalSolver`、`GwsOrbitalSampler` | 径向节点 `n−l−1`、角度节点 `l`、实球谐、**确定性 \|ψ\|² 打点**、杂化角 | 节点数与量子数一致；同种子点云可复现 |
| `CHEM-BOND` | 化学键与结构 | VSEPR 几何 / 孤对 / 电子分布对照 | `GwsMolecularGeometry`、`GwsElectronicEffect` | 孤对数与方向、`sp/sp²/sp³` 角、Pauling 电负性差、诱导衰减、δ± 配色 | 与 VSEPR 预测一致；键型/极性方向正确 |
| `CHEM-REACT` | 反应与配平 | 配平 / 滴定对照 | `GwsChemistrySolver` | 元素守恒配平、焓变、限量试剂 | 配平/滴定 ≤ 2% |
| `CHEM-RATE` | 动力学 | 温度-速率 / Arrhenius 对照 | `GwsChemistryAdvanced` | `k=A·e^(−Ea/RT)`、半衰期、两级温度比 | 趋势与 Arrhenius 一致 |
| `CHEM-ENERGY` | 热化学与平衡 | 焓变符号 / 平衡移动对照 | `GwsChemistryAdvanced` | `ΔG=ΔH−TΔS`、`K=e^(−ΔG°/RT)`、勒夏特列 | 符号/移动方向正确 |
| `CHEM-SOLN` | 溶液与电化学 | 原电池 / 能斯特对照 | `GwsChemistryAdvanced` | pH、Nernst、法拉第电解 | 电动势 ≤ 5% |

## 3. 数据与素材资产（Python 生成）

生成脚本：`tools/scripts/gen-lab-data.py`（纯 Python、确定性，无 Unreal 依赖）。
运行：`python tools/scripts/gen-lab-data.py`。所有字段遵循 19.4 单位后缀规范。

| 资产 | 路径 | 内容 | 数据来源 |
|---|---|---|---|
| `DT-chem-elements` | `Content/lab/chem-data/` | Z=1..36 元素、电子排布、一级电离能 | NIST ASD / IUPAC 周期表 |
| `DT-chem-spectra` | `Content/lab/chem-data/` | H 原子 5 个线系谱线（真空波长 nm + 跃迁能 eV） | NIST ASD + Rydberg 公式（约化质量修正） |
| `DT-chem-orbitals` | `Content/lab/chem-data/` | n≤3 轨道的径向/角度离散采样表、节点数、shape_id | 解析氢波函数 + 实球谐 |
| `DT-exp-physics-index` | `Content/lab/experiments/physics/` | 9 个物理实验：目的/器材/仿真模式/判定容差 | 需求 7.A.3 |
| `DT-exp-chemistry-index` | `Content/lab/experiments/chemistry/` | 8 个化学实验：同上 | 需求 7.A.4 |

抽检值（脚本自检通过）：
- H-alpha（n=3→2）**真空**波长 656.4696 nm（对应空气波长约 656.28 nm；数据契约要求真空值）。
- Cr = `...4s1 3d5`、Cu = `...4s1 3d10`、Fe = `...4s2 3d6`，反常排布正确。

## 4. 仿真模式分级（需求 7.A.2）

实验定义中每个 `EXP-*` 显式声明 `sim_mode`：
- `realtime`：电路、力学、几何光学、声学、热学、配平、谱线等解析可解项。
- `solved-advance`：双缝干涉（离线高精度）、电子云等值面。
- `recorded`：相对论时间膨胀演示级（面板明示“演示级”）。

所有实验 `fixed_step_seconds = 1/240`、`deterministic = true`，满足 7.A.9 / 12.6.1 的“不依赖帧率/随机种子”要求。

## 5. 新增求解器清单

本轮新增 9 个纯计算模块（均由本项目原创，AGPL-3.0-or-later）：

- 物理：`gwsacousticsolver`、`gwsopticssolver`、`gwsthermosolver`、`gwsrelativitysolver`、`gwsinductionsolver`、`gwsmechanicsadvanced`
- 化学：`gwsatomspectrasolver`、`gwsorbitalsolver`、`gwschemistryadvanced`

对上游/既有代码无修改；未引入任何第三方计算库。单元测试将在下一轮按需求补充（本轮按任务要求只写代码，不做渲染/编译测试）。

## 6. 参考交互设计的落地（2026-12-09）

用户提供两份交互演示设计作为参考，本轮把它们的**算法内核**落到求解器层（非照搬 Canvas 代码）：

### 6.1 原子轨道与电子云交互演示
来源：`C:/Users/QBZ95/Desktop/原子轨道与电子云交互演示v1.1.html`（用户提供参考，非项目资产，不入库）。

参考设计的关键内核：
- **单电子打点**：每个点 = 电子一次"闪现"，点密处 = 概率大处（不是电子多）。
- **径向按 |ψ|² 采样**，不是均匀半径；**方向按角向 |Y|² 接受-拒绝采样**（p 按 cos²、d 按实球谐平方）。
- 10 条演示轨道（1s/2s/2p×3/3d×5）、节面提示、能层标注、1s vs 2s 同尺度对比、单电子慢放。

落地实现：`GwsOrbitalSampler`（`public/lab/gwsorbitalsampler.h`）：
- 确定性 xorshift32 PRNG（显式种子 `0x9E3779B9`）——同一轨道同一种子得到同一批点，可回代验收；
- 径向 CDF 反变换（2048 bin）+ 方向接受-拒绝；10 条轨道元数据（颜色/能层/节面 ID）；
- `MostProbableRadiusA0` 解析峰值：1s=a₀、2s=3+√5≈5.236、2p=4a₀、3d=9a₀。
- 数据资产 `DT-orbital-catalog.json`（10 条轨道，节点数交叉校验全部通过）。

### 6.2 氢原子发射光谱交互演示
来源：`C:/Users/QBZ95/Desktop/物化地/氢原子发射光谱交互演示.html`（用户提供参考，非项目资产，不入库）。

参考设计的关键内核：
- 放电管→能级跃迁→棱镜分光→光谱屏的分立亮线；一条谱线 ↔ 一次跃迁；
- 波长→RGB 分段映射、可见/紫外/红外分区、氢/钠/汞谱线指纹对比（"光谱条形码"）。

落地实现：`GwsSpectrumSolver`（`public/lab/gwsspectrumsolver.h`）：
- `WavelengthToRgb`（可见区分段线性 + 边缘衰减，不可见区淡紫/淡棕标注）；
- `FingerprintLibrary` 氢/钠/汞谱线库；`HydrogenTransitionNm` 复用严格 Rydberg（真空值）；
- `ScreenYForWavelength` / `SpectrumXForWavelength` 光谱屏坐标映射。
- 数据资产 `DT-spectral-fingerprints.json`（氢 8 线含 4 条可见、钠 7 线、汞 6 线）。

**精度差异说明**：参考 HTML 用 `λ=1239.84/(ΔE/96.485)` 近似（→ Hα≈656.3 nm 空气波长）；
本项目求解器统一用严格 Rydberg 公式（真空波长，Hα≈656.47 nm），数据契约要求真空值，二者约 0.17 nm 差异属空气折射率修正，非误差。

**修改清单**：两份参考设计只做算法参考，未复制其 JS/Canvas 代码入库；既有求解器无修改；未引入第三方库。
本轮按要求**未做渲染/编译测试**，仅静态核对 UE API 与跑 Python 数据生成自检。

## 7. 分子空间结构与电子分布（用户追加，2026-12-09）

补齐 CHEM-BOND 的可视化内核——"原子在哪"（VSEPR，已有）之外，再补"电子怎么分布、哪里吸哪里推、什么颜色"。

### 7.1 已有：GwsMolecularGeometry（VSEPR 空间构型）
- 电子对理想方向（直线/平面三角/四面体/三角双锥/八面体）；
- 孤对优先占赤道位（AX5）与最大分离位（AX6）；`Predict` 输出成键/孤对两类方向向量；
- `StickModel` / `SpaceFillingRadii` 驱动棍棒/空间填充模型。

### 7.2 新增：GwsElectronicEffect（电子分布与吸/推电子效应）
`public/lab/gwselectroneffect.h`，纯静态、double、不依赖 Actor/World：
- `PaulingElectronegativity` / `BondPolarity`：电负性差定 δ−/δ+ 端，`BondType` 判 nonpolar(<0.4)/polar(<1.7)/ionic(≥1.7)；
- `InductiveAtDistance`：诱导效应沿 σ 键链指数衰减 `strength·exp(−α·n)`（α 默认 0.5）；
- `SubstituentEffect` / `SubstituentCatalog`：16 个基团的 +I/+M 推电子 与 −I/−M 吸电子内置表；
- `ChargeColor` / `BondColorStrength`：**吸电子配色**——δ− 富电子=红、δ+ 缺电子=蓝、中性=灰，按带符号强度插值。

### 7.3 数据资产（Python 生成）
- `DT-electronegativity.json`：25 元素 Pauling 电负性 + 键型阈值（IUPAC 教学值）。
- `DT-substituent-effects.json`：16 基团效应 + 诱导衰减系数 + δ± 配色 RGB。

**修改清单**：仅新增模块与数据；既有 VSEPR 求解器未修改；未引入第三方库。本轮按要求未做渲染/编译测试。

## 8. 有机键线式与三维分子模型（用户追加，2026-12-09）

### 8.1 GwsOrganicStructure（键线式解析 + 三维模型）
`public/lab/gwsorganicstructure.h`，纯静态、double、不依赖 Actor/World：
- **键线式文本表示**采用 SMILES 子集（与手绘键线式一一对应）：每个原子符号是一个"尖端/拐点碳"，
  未写出的键按价键自动补氢（尖端补氢）；分支 `(...)`；碳环与芳香环用数字闭合
  （`C1CCCCC1` 环己烷、`c1ccccc1` 苯）；键级 `-`/`=`/`#`/`:`。
- `Parse`：解析为分子图（原子/键/隐式氢），Hill 记法分子式；失败带 Error。
- `GenerateConformer3D`：确定性三维构象（无随机）——链锯齿、六元环椅式起伏、芳香环平面；
  坐标为右手系，转 UE 由调用方经 GwsFrame（手性转换只在 GwsFrame）。
- `BuildStickModel`：棍棒模型（键端点+键级，双键/三键可供渲染层画多根棍）。
- `BuildSpaceFillingModel`：空间填充球（共价半径缩放）+ **红蓝电子云配色**
  （复用 GwsElectronicEffect::ChargeColor，δ− 红、δ+ 蓝、中性灰）。
- `BondChargeStrengths`：每键两端带符号强度 [-1,1]，供渲染层在两核间插值红蓝渐变。

### 8.2 数据资产与自检
`DT-skeletal-examples.json`：10 个键线式示例（甲烷/乙烷/丙烷/异丙醇/环己烷/苯/乙醇/乙酸/苯酚/HCN 片段），
含预期分子式作为验收目标。补氢算法用 Python 复刻自检 **9/9 通过**：
`C→CH4`、`C1CCCCC1→C6H12`、`c1ccccc1→C6H6`、`CC(=O)O→C2H4O2` 等。

**关键修正**：芳香碳价恒为 4（两条芳香键 1.5+1.5=3，余 1 价补氢）；
芳香环**闭合键**也须标为芳香键，否则闭合处碳会多补 1 氢（苯 H=7）。已在解析器修正。

**修改清单**：仅新增模块与数据；既有求解器未修改；未引入第三方库。本轮按要求未做渲染/编译测试。

## 9. 实验页面场景与素材（用户追加，2026-12-09）

针对 `docs/requirements-audit.md` 标出的 P0 缺口「实验器材交互闭环」，补齐数据层与素材生成脚本：

### 9.1 器材铭牌与接线（7.A.5 / 7.A.6 / 12.6.2）
- `DT-apparatus-catalog.json`：22 种器材的型号、量程档位、精度等级、端子颜色规范（红正/黑负/黄绿地线）、
  对应 StaticMesh 路径；覆盖示波器、数字/指针万用表、直流电源、信号发生器、电流表/电压表、电阻箱、
  滑动变阻器、分光计、光具座、滴定管/移液管/量筒、pH 计等。
- `DT-wiring-config.json`：4 组接线配置（欧姆定律/并联电压/法拉第感应/电源内阻），
  每个端子为 `FPortConnection{PortId, WireId, Polarity}`，反接按真实后果提示。
- C++ 新增 `FGwsInstrumentPort` / `FGwsPortConnection` / `FGwsApparatusNameplate` 结构
  （`gwslabtypes.h`），`GwsInstrument::ValidateConnection` / `ParseRangeStep`（`gwsinstrument.h`）。

### 9.2 实验场景与测量判定（7.A.1 / 7.A.8）
- `DT-exp-scenes.json`：16 个实验的场景配置——器材摆放清单、初始状态（如 E=5V/r=1Ω/R=9Ω）、
  交互步骤（放置→调节→读数）、相机预设、重置策略。
- `DT-measurement-profiles.json`：8 个实验的数据表列定义、拟合类型（linear/inverse/exponential/power）、
  期望公式、容差、R²/残差显示开关——实验判定依据测量数据与容差，不依据美术预设。

### 9.3 三维器材素材生成脚本
`tools/scripts/gen-lab-instruments.py` 扩展：在原有 12 个几何体基础上，新增约 40 个器材 StaticMesh 的生成函数：
电气（示波器机身/屏幕/旋钮、万用表、电源、信号发生器、端子红/黑/黄绿）、
光学（光具座、凸/凹透镜、棱镜、双缝、光屏、分光计、光源）、
力学热学（秒表、测力计、天平盘、温度计、加热板、酒精灯）、
化学（滴定管、移液管、量筒、锥形瓶、pH 计、坩埚、试管架、试剂瓶）。
命名前缀 `SM-inst-*`，全部 ASCII；本轮**只写脚本代码，未执行 UE 渲染生成**（按任务要求）。

**修改清单**：仅新增数据资产与脚本，既有求解器未改；未引入第三方库。

## 10. 交互闭环与坐标图渲染（P0 最后两项，2026-12-09）

针对审计报告最后两项 P0 缺口「Actor/UMG 交互闭环、坐标图拟合曲线渲染」，补齐代码：

### 10.1 拟合纯 C++ 层 `GwsFit`
`public/lab/gwsfit.h` + `private/lab/gwsfit.cpp`，UE6 可迁移（不依赖 Actor/World）：
- 四种模型统一化为线性最小二乘闭式解：linear `y=ax+b`、inverse `y=a/x+b`、
  exponential `y=a·e^(bx)`、power `y=a·x^b`；
- 输出系数、`R²=1−SSres/SStot`、原始空间残差、有效/跳过点数；
- 定义域防护（x≠0、y>0），非法点跳过不猜。
- 自检：四种模型各用已知系数造数据，**系数精确还原、R²=1.0**（Python 复刻算法验证）。

### 10.2 坐标图控件 `SGwsChartWidget`
`public/ui/gwschartwidget.h` + `private/ui/gwschartwidget.cpp`：
- Slate 绘制网格/坐标轴/刻度、散点、拟合曲线（96 点采样）、残差竖线、`R²` 标注；
- 散点走 `GwsDraw::DrawDisc`（贝塞尔圆，符合项目绘图约定，不用固定段数多边形）；
- 拟合由 GwsFit 完成，控件只做薄壳渲染。

### 10.3 实验台 Actor 与交互面板
- `AGwsExperimentBench`（`public/private/lab/gwsexperimentbench.*`）：薄壳 Actor，
  `InitializeExperiment/SetParameterA/B/RunStep/RecordMeasurement/ResetExperiment/AnalyzeFit`；
  读数一律由自研求解器给出（电路/单摆/双缝/驻波），**不让 Chaos 反向改实验状态**（12.6.3）；
  `bCanEverTick=false`（事件驱动，不依赖帧率）。
- `SGwsExperimentPanel`（`public/private/ui/gwsexperimentpanel.*`）：参数双滑块 + 执行/重置按钮 +
  读数（显示值/真值/量化误差）+ 坐标图，把「参数→现象→测量」三阶段做成可玩闭环。

**修改清单**：仅新增模块；既有求解器未改；未引入第三方库。
本轮按要求**未做编译/渲染测试**，仅静态核对 UE API（SSlider/SButton/GwsDraw 签名）与 Python 拟合自检。

## 11. 普通分子绘制 + 红蓝电子云（2026-12-10）

参考竞品 KingDraw 的"普通分子怎么画"（线圈/球棍/空间填充 + 电子云绘图元素），
补齐分子电子云显示能力。注意：KingDraw 的"电子云"是结构式编辑器里的绘图符号，
本项目做的是**按电负性着色的静电势示意**（δ− 红 / δ+ 蓝 / 中性灰），教学定性用途，
不是量化 MEP 等值面。

### 11.1 C++（UE 薄壳）
- `SMoleculeViewer` 扩展第四视图 `ElectronCloud`（`EViewMode::ElectronCloud`）：
  - `SetMolecule` 的 Labels 明确为元素符号，据此调 `GwsElectronicEffect::BondPolarity` +
    `BondColorStrength` + `ChargeColor` 算每个原子的 δ± 配色；
  - 电子云晕圈：三层 `GwsDraw::DrawDisc` 半透明叠加（外淡内浓），模拟密度衰减；
  - 新增 `MakeEthanol()` 示例（含 O 的 δ− 红端）、元素标签、红蓝图例；
  - `SetViewMode` 上限 0..3。
- 复用既有：GwsOrganicStructure（键线式解析/3D 构象）、GwsDraw（解析圆）、GwsElectronicEffect（配色）。

### 11.2 HTML 交互演示页
`docs/molecule-electron-cloud.html`，独立可打开、无外部依赖：
- 6 个分子（苯/乙醇/水/丙酮/氨/乙酸）、四种视图、拖动旋转/滚轮缩放、自动旋转开关；
- 电子云视图按 Pauling 电负性差给原子染红蓝晕圈；
- URL hash 支持 `#ethanol,3` 直达（分享/自动化用）。
- 验证：JS 语法检查通过（node --check）；浏览器实际打开，标签标题 `[ethanol v3]` 确认状态正确，
  canvas HUD 显示"乙醇 C2H5OH / 电子云·红蓝静电势示意"。

本轮按要求只写代码与演示页，未跑 UE 编译。
