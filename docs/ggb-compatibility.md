# GeoGebra 兼容性评估与本项目路线

> 文档目的：记录"是否把 GeoGebra（GGB）搬进 UE 项目"这一问题的核实结论、许可证边界与项目决策；
> 回答用户提供的调研文本中的三个判断偏差，避免后续重复讨论。
> 本轮（2026-12-09）只写代码与文档，未做渲染/编译测试。

## 1. 结论先行

**不重写 GeoGebra，也不嵌入浏览器；只兼容数据格式 + 用纯 C++ 自研教学级动态几何子集。**

理由：GGB 的核心价值是"依赖图 + 约束 + 动态动点"，这一层可以用纯 C++ 独立实现，且符合本项目
UE6 可移植要求（不依赖 Actor/World）；完整 GGB 的脚本引擎/素材/CAS 全套不是本项目所需，
引入它们只会带来许可证与工程负担。

## 2. 对调研文本的三条修正（均已核实官方来源）

### 修正 1：UE 内置浏览器是免费的，Coherent Gameface 不是唯一路径

调研称"嵌入浏览器需引入付费 Coherent Gameface"。**不准确**：
Epic 官方文档显示 `WebBrowser` 是 UE 的 Runtime 模块，基于 CEF，提供
`SWebBrowserView` / `IWebBrowserSingleton` / `IWebBrowserWindow::ExecuteJavascript`，引擎自带、无额外付费。

但该路线对本项目的真实障碍不是价格，而是：
- 浏览器中的几何对象无法在 UE 3D 世界里被原生拾取/操作；
- 离线打包 CEF 体积与平台适配成本；
- 与 12.9 的 UE6（Actor/Blueprint 移除、Verse + Scene Graph）迁移方向相反。

所以"不嵌入"的结论正确，但理由应改为上面三条，而非"付费"。

### 修正 2：Giac 是 GPLv3-only，不是 GPLv3+

调研称 Giac "GPLv3+"。Giac/Xcas 官网原文："license GPL3, for commercial dual-license contact us"，
即 **GPLv3 仅此版本**，商业使用需另购双许可。

对本项目的含义：
- GPLv3 与本项目 AGPL-3.0 的关系：GPLv3 §13 允许把 GPLv3 作品与 AGPLv3 作品合并、
  整体按 AGPLv3 分发，因此**许可证上不构成障碍**；
- 但 Giac 约 15 万行 C++、依赖 PARI/CoCoA/NTL/GSL/GMP/MPFR，构建可能长达数十分钟，
  且与本项目此前踩过的 GiNaC/CLN MSVC 移植坑同类（见 `docs/symbolic-math-library-evaluation.md`）；
- 本项目已有 `GwsSym`（精确符号数）+ 打了补丁的 GiNaC（仅离线对照），教学级代数需求已覆盖，
  无引入 Giac 的必要。

### 修正 3：EUPL → AGPL 是 outbound 兼容，且只覆盖源代码

调研称 EUPL v1.2 与 AGPLv3 兼容——结论正确，但需精确化：
- EUPL v1.2 的 Appendix"Compatible Licences"明确列出 GNU AGPL v3；
- Joinup FAQ 原文："you may distribute under the AGPL a larger derivative work integrating
  components covered by the EUPL and by the AGPL"——这是 **outbound 兼容**（合并成更大作品后
  整体按 AGPL 分发），不是把 EUPL 代码重新授权为 AGPL；
- 只覆盖**源代码**，不覆盖 GeoGebra 的安装包、界面素材、语言文件、品牌（这些是 GeoGebra
  非商业许可 / CC BY-NC-SA）。

因此本项目选择**只兼容 .ggb 文件格式**（ZIP + XML 是公开格式事实），不复制任何 GGB 代码或素材，
是许可证上最干净的路径。

## 3. 项目路线：GwsDynamicGeometry（纯 C++ 教学子集）

`Source/gewushanhe/public/geo/gwsdynamicgeometry.h` + `private/geo/gwsdynamicgeometry.cpp`：

- **几何对象**：自由点、直线、线段、圆、滑动条、动态动点；
- **约束**：点在线/圆上、两点距离、平行、垂直、中点；
- **依赖图 DAG**：Kahn 拓扑排序 + 循环依赖检测 + 脏标记增量重算（`RecomputeFrom`）：
  拖动一个自由点只重算其下游，不做全量刷新；
- **动态动点**：沿 Line/Segment/Circle 按参数 t 运动（`SetDynamicParameter`）；
- **轨迹（locus）**：扫描 t 采样位置序列（`SampleLocus`），只读、无副作用；
- **确定性**：迭代约束投影固定 64 次上限、无随机、无帧率依赖。

### 手性约定（回应"右手系不是已有转换代码吗"）

GwsFrame 已有的 `LeftHandedDirection`/`RightHandedPolar` 处理的是**方向/角度**；
`GwsCelestialMechanics::UeFromRightHandedEcliptic` 处理的是**黄道坐标**（经纬度角）。
动态几何用的是**通用右手笛卡尔位置**（x-y 平面 + z 向上），三者语义不同，不能直接混用。

本项目为此在 `GwsFrame` 补了 `LeftHandedPosition`（右手位置 → UE 左手位置，保留长度），
内部仍复用 `LeftHandedDirection` 做方向转换，因此**手性逻辑仍只有 GwsFrame 一处**；
`GwsDynamicGeometry::UePositionFromRightHanded` 只是转调它，不自行写 sin/cos 或轴取反。

### MSVC / GCC 提醒的落实

本次新增代码**不链接任何 GCC 产物**：纯自研源码进 UE 模块，由 UBT/MSVC 现场编译，
不存在 GiNaC/CLN 早期那种 MSVC/GCC ABI 混链问题。已静态核对：
- TArray::Contains/SetNumZeroed、FMath::Lerp 泛型（FVector + double）、FVector::CrossProduct/Distance 均存在；
- 未复现旧坑：无 `FMath::Log10`/`FMath::IsInf`、无 TMap 花括号初始化、无 UE `PI` 宏误用；
- 匿名 namespace 辅助函数统一 `GwsDg*` 前缀，避免 unity blob 合并时重名；
- 越界防护：RecomputeFrom 的约束投影先检查 `K.ObjectA` 边界再访问脏标记数组。

## 4. 数据来源与修改清单

- 新增：纯 C++ 模块 `GwsDynamicGeometry`，`GwsFrame::LeftHandedPosition`。
- 未引入任何第三方库；未复制 GeoGebra 代码/素材；既有求解器未修改。
- 官方文档来源：
  - EUPL v1.2 Appendix / Joinup FAQ（许可证兼容）
  - Giac/Xcas 官网（GPL3 license、GeoGebra CAS 关系）
  - Epic Developer Documentation WebBrowser 模块（UE 内置 CEF 浏览器）
