# 日地月与太阳系统一模型

## 统一约定

- **计算层永远用右手黄道系**：`+X` 春分点，`+Y` 沿黄经增加方向，`+Z` 黄道北极。
- **只有输出给 UE 时才转左手**：`GwsCelestialMechanics::UeFromRightHandedEcliptic` 内部只调 `GwsFrame::LeftHandedDirection`，调用方零转码。
- `GwsAstronomy::HorizontalFromEquatorial` 已改为把方位角交给 `GwsFrame` 生成方向矢量，
  修掉原先“方位角是右手、矢量却按左手拼”的隐患。
- 顶层入口：`Source/gewushanhe/public/environment/gwscelestialmechanics.h`（命名空间 `GwsCelestialMechanics`）。
- 精确常数走 `GwsSym`：拉格朗日三角点的 `√3/2`、Hill 半径的 `1/3` 都由符号数构造，
  只在最终写进 `FVector` 时调用唯一的浮点出口 `Approximate()`。π 在 GwsSym 能力外，仍用 double。

## 已实现

| 能力 | 函数 | 说明 |
|---|---|---|
| 日地/太阳系 | `ComputeSolarSystem(JD)` | J2000 近似轨道根数，八颗行星日心黄道位置（AU，右手系）；复用 `ComputeOrbitalPositionAu` |
| 地月/白道 | `ComputeLunarOrbit(JD)` | 黄经、黄纬、升交点黄经（约 18.6 年退行）、倾角 5.145°、白道极、地月距离 |
| 日月食 | `ComputeEclipse(JD)` | 朔望 + 影锥几何，区分日全食/环食/偏食、月全食/偏食/半影食，给出食分与遮掩比例 |
| 引力平衡点 | `ComputeLagrangePoints(μ, R)` | 共线点 L1/L2/L3 用 Newton 求有效势零点；L4/L5 用 GwsSym 的 √3/2 精确构造 |
| 手性 | `RightHandedFromEcliptic` / `UeFromRightHandedEcliptic` | 唯一的黄道↔UE 转换出口 |

## 精度边界

- 月球用 Meeus 低精度项，食的判定在小时级采样下可靠；不是天文历表级精度。
- 共线点由 Newton 迭代求根，收敛判据 1e-13（归一化坐标）；返回时乘实际距离转 km。
- `FGwsEclipseState` 的 `Magnitude` / `Obscuration` 是几何近似，不能用于科学观测预报。

## 公式渲染统一到 LTX

日地交互面板的公式读数不再用普通 `STextBlock` 拼数学式：
`SGwsAstronomyWidget` 内新增 `SGwsFormulaWidget`（底层 MicroTeX / LTX），
`SetReadout` 时生成 `$\delta=…,\ h=…,\ A=…$` 交给 LTX 排版。
MicroTeX 解析失败时由 `SGwsFormulaWidget::BuildFallback` 自写 Slate 子集兜底。
第三方库清单与修改记录见 `docs/third-party-libraries.md`。

## 验证

自动化用例 `Gws.Geo.CelestialMechanics` 覆盖：

- 春分点右手矢量与 GwsFrame 映射；
- 白道倾角/极矢量与升交点退行；
- 2024-04-08 日食、2025-03-14 月食（±48 小时、1 小时步长扫描）；
- L4/L5 与两主星等距（等边三角形）、L1/L2/L3 分布；
- 八行星与地球 1 AU。

全部 **24 项 Gws 测试通过**。
