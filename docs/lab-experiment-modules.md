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
| `CHEM-SPECTRA` | 原子谱线 | 巴尔末系 / 莱曼系对照 | `GwsAtomSpectraSolver` | Rydberg（约化质量修正）、Bohr 能级 | 可见光 ≤ 0.1 nm；其余 ≤ 0.5% |
| `CHEM-ORBITAL` | 电子云与轨道 | 节点计数 / 电子云等值面对照 | `GwsOrbitalSolver` | 径向节点 `n−l−1`、角度节点 `l`、实球谐、杂化角 | 节点数与量子数一致 |
| `CHEM-BOND` | 化学键与结构 | VSEPR 几何 / 键角对照 | `GwsMolecularGeometry` | 孤对数、`sp/sp²/sp³` 109.5°/120°/180° | 与 VSEPR 预测一致 |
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
