# 特殊计算顶层库登记

本文件是**特殊计算顶层库的唯一登记表**。新增这类库时：头文件放在约定位置 → 在本文登记 → 写清许可证与测试入口。

## 判定标准

「特殊计算顶层库」指：不以某个 Actor/UI 页面为生命周期、可被其他源文件直接 include 并调用的计算能力层。
它的入口是**命名空间 + 头文件**，不是某个类的私有方法。

## 登记表

| 库 / 命名空间 | 入口头文件 | 能力 | 许可证 | 文档 / 测试 |
|---|---|---|---|---|
| `GwsSym` | `Source/gewushanhe/public/gwssymbolicmath.h` | 精确符号数：`(Num/Den)·√R`，全整数四则、精确判号/相等、有理化；唯一浮点出口 `Approximate()` 仅供绘制/日志 | 本项目原创，AGPL-3.0-or-later | `docs/symbolic-math.md`；`Gws.Core.SymbolicMath` |
| `GwsExpressionTranslator` | `Source/gewushanhe/public/gwsexpressiontranslator.h` | 外部公式字符串 → GwsSym 精确数（`EvaluateExact`），或 → FMath 代码字符串（`ToFMath`）；π/i/符号变量明确拒绝 | 本项目原创，AGPL-3.0-or-later | `docs/ue-math-plugins.md`；`Gws.Core.ExpressionTranslator` |
| `MathVM`（第三方插件） | `Plugins/MathVM/Source/MathVM/Public/` | 并行表达式求值、批量采样与简易绘图；结果只作浮点近似 | MIT（见 `Plugins/MathVM/LICENSE`） | `docs/ue-math-plugins.md`；UE5.8 编译通过 |
| `GwsFormula`（第三方排版 + 自研后端） | `Plugins/GwsFormula/Source/GwsFormula/Public/GwsFormulaLibrary.h` | LaTeX → MicroTeX 排版 → Slate 绘制清单；MSVC 现场编译 | MicroTeX/tinyxml2 MIT+zlib，本项目部分 AGPL-3.0-or-later | `docs/third-party-libraries.md`；`Gws.Ui.FormulaMicroTeX` |
| `SGwsFormulaWidget`（自研兜底） | `Source/gewushanhe/public/ui/gwsformulawidget.h` | MicroTeX 失败时的极简 Slate 公式子集（分数/上下标） | AGPL-3.0-or-later | `docs/third-party-libraries.md`；`Gws.Ui.FormulaMicroTeX` |
| `GwsGiNaC`（补丁版） | `tools/ginac-patch/gwssymbolicapi.h` | 离线精确符号计算：任意有理次幂、n 次根、π/e/I、复数幂、严格有理区间判号 | **派生作品 AGPL-3.0-or-later**；上游 GiNaC/CLN 为 GPL-2.0-or-later，见 `tools/ginac-patch/NOTICE.md` | `tools/ginac-patch/README.md`；`probes/` |
| `GwsCelestialMechanics` | `Source/gewushanhe/public/environment/gwscelestialmechanics.h` | 右手黄道系日地月/太阳系统一计算：白道、日月食、L1-L5；经 `GwsFrame` 转 UE | AGPL-3.0-or-later | `docs/celestial-mechanics.md`；`Gws.Geo.CelestialMechanics` |
| `GwsFrame` / `GwsAstronomy` | `Source/gewushanhe/public/environment/gwsastronomy.h` | 左右手系统一转换入口（调用处零转码）、开普勒轨道 | 本项目原创，AGPL-3.0-or-later | `docs/handedness-and-utility-functions.md`；`Gws.Core.FrameHandedness` |
| `GwsDraw` | `Source/gewushanhe/private/ui/gwsdrawgeometry.h` | 画圆的数学路径：贝塞尔描边、圆角盒 SDF 填充、弦高反解段数 | 本项目原创，AGPL-3.0-or-later | `docs/drawing-geometry.md`；`Gws.Ui.DrawGeometry` |
| `FGwsSunState` 等 | `Source/gewushanhe/public/environment/gwsgeotypes.h` | 天文状态量（含昼长/晨昏线时角） | 本项目原创，AGPL-3.0-or-later | `docs/handedness-and-utility-functions.md` |
| `GwsMechanicsSolver` | `Source/gewushanhe/public/lab/gwsmechanicssolver.h` | 力学实验求解（斜面小球等） | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsElectromagneticsSolver` | `Source/gewushanhe/public/lab/gwselectromagneticsolver.h` | 电场力/洛伦兹力/库仑力，方向走 `GwsFrame` | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsCircuitSolver` / `GwsCircuitTopology` | `Source/gewushanhe/public/lab/gwscircuitsolver.h`、`gwscircuittopology.h` | MNA 节点电压、串并联等效、连接文本互转、滑变/电阻箱/电表模型 | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsInstrument` | `Source/gewushanhe/public/lab/gwsinstrument.h` | 指针角度、数字读数（电流表/电压表） | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsChemistrySolver` | `Source/gewushanhe/public/lab/gwschemistrysolver.h` | 数据驱动反应模板、元素守恒配平、焓变/自发性/现象描述 | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsMolecularGeometry` | `Source/gewushanhe/public/lab/gwsmoleculargeometry.h` | VSEPR、孤对方向、棍棒/空间填充模型 | 本项目原创，AGPL-3.0-or-later | 自动化测试 `Gws.Lab*` |
| `GwsAcousticsSolver` | `Source/gewushanhe/public/lab/gwsacousticsolver.h` | 驻波/共振、多普勒、声强级 dB（PHY-SOUND） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsOpticsSolver` | `Source/gewushanhe/public/lab/gwsopticssolver.h` | Snell/TIR、薄透镜、Cauchy 色散、双缝、Malus、1/c（PHY-OPTICS） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsThermoSolver` | `Source/gewushanhe/public/lab/gwsthermosolver.h` | 传导/对流/辐射、相变潜热、卡诺（PHY-THERMO） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsRelativitySolver` | `Source/gewushanhe/public/lab/gwsrelativitysolver.h` | γ、时间膨胀、长度收缩、质能、红移、弱场透镜（PHY-REL） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsInductionSolver` | `Source/gewushanhe/public/lab/gwsinductionsolver.h` | 法拉第感应、霍尔、电磁波（PHY-FIELD 进阶） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsMechanicsAdvanced` | `Source/gewushanhe/public/lab/gwsmechanicsadvanced.h` | 斜面、滑轮、碰撞、摩擦、浮力、伯努利（PHY-MECH/GRAV 进阶） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsAtomSpectraSolver` | `Source/gewushanhe/public/lab/gwsatomspectrasolver.h` | Rydberg/Bohr、电子排布构造原理（CHEM-ATOM/SPECTRA） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsOrbitalSolver` | `Source/gewushanhe/public/lab/gwsorbitalsolver.h` | 节点计数、实球谐采样、杂化角（CHEM-ORBITAL） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsChemistryAdvanced` | `Source/gewushanhe/public/lab/gwschemistryadvanced.h` | Arrhenius、Gibbs/平衡、pH、Nernst、法拉第电解（CHEM-RATE/ENERGY/SOLN） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` |
| `GwsOrbitalSampler` | `Source/gewushanhe/public/lab/gwsorbitalsampler.h` | 确定性 \|ψ\|² 电子云打点（径向 CDF + 角向接受拒绝）、轨道元数据（CHEM-ORBITAL） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` §6.1 |
| `GwsSpectrumSolver` | `Source/gewushanhe/public/lab/gwsspectrumsolver.h` | 波长→RGB、氢/钠/汞谱线指纹、光谱屏映射（CHEM-SPECTRA） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` §6.2 |
| `GwsElectronicEffect` | `Source/gewushanhe/public/lab/gwselectroneffect.h` | Pauling 电负性、键极性、诱导衰减、+I/−I/+M/−M 基团、δ± 配色（CHEM-BOND） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` §7 |
| `GwsOrganicStructure` | `Source/gewushanhe/public/lab/gwsorganicstructure.h` | 键线式(SMILES子集)解析、尖端补氢、碳环/芳香环、三维构象、棍棒/空间填充、红蓝电子云配色（CHEM-BOND） | 本项目原创，AGPL-3.0-or-later | `docs/lab-experiment-modules.md` §8 |

## 顶层 API 约定

1. **调用处零转码**：手性转换只在 `GwsFrame` 发生；判号只在 `GwsSym::Sign/Compare` 或 `GwsGiNaC::Sign/Compare` 发生。
2. **精度优先**：需要分数/根号/π 时禁止用 float/double 顶替；宁可慢、宁可 `known=false`，也不猜。
3. **失败要响**：判不出来返回 `known=false` 或 `IsValid()==false`；严格模式（`gws_set_strict_sqrt/pow`）下不允许静默浮点化。
4. **可回代测试**：断言要能代回原式（如 `(A/B)*B==A`），不要只断言字符串或 epsilon 容差。
5. **每个顶层库有独立文档或测试入口**，不把实现细节散落在调用方。

## 许可证声明约定

- 本项目原创代码：**AGPL-3.0-or-later**，与根目录 `LICENSE` 一致。
- 第三方派生的特殊计算库（目前只有补丁版 GiNaC）：必须在自己的目录放 `NOTICE.md`，
  写清上游版权、上游许可证、"or later" 升级依据、GPLv3 §13 / AGPLv3 §13 的合并依据。
  本例：`tools/ginac-patch/NOTICE.md`。
- 顶层 API 头文件头部必须有许可证声明；内部实现头（`gwsalg.h`）也要保留上游声明。
- `Saved/` 下的源码包与构建中间产物不入版本库；其许可证文本只在本地复核时用。

## 边界

补丁版 GiNaC **只作离线对照/独立进程**，没有链接进 UE 模块：MSVC 与 GCC 的 C++ ABI 不相容，
CLN 的 MSVC 移植链未解（细节见 `docs/symbolic-math-library-evaluation.md`）。
引擎内的精确符号计算仍由 `GwsSym` 承担。
