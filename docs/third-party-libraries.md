# 第三方库与自研库登记（含修改清单）

本项目一律 **不引入付费插件**。本文登记实际使用的计算库、渲染库、许可证与**对上游源码做的每一处修改**。

## 1. 计算库

### 1.1 `GwsSym`（自研，引擎内主用）

- 路径：`Source/gewushanhe/public/gwssymbolicmath.h`
- 能力：`(Num/Den)·√R` 精确符号数，全整数四则、判号、有理化；`Approximate()` 仅用于显示。
- 许可证：AGPL-3.0-or-later（项目原创）。
- 修改：无上游；测试 `Gws.Core.SymbolicMath`。

### 1.2 `GwsGiNaC`（GiNaC 1.8.10 + CLN 1.3.7 补丁版，**仅离线**）

- 路径：`tools/ginac-patch/`，顶层 API `gwssymbolicapi.h`
- 上游：GiNaC GPL-2.0-or-later；CLN GPL-2.0-or-later；GMP LGPL-3.0-or-later
- 派生许可证：AGPL-3.0-or-later，依据见 `tools/ginac-patch/NOTICE.md`
- **对上游的修改**：
  - 新增 `gwsalg.h`：平方根线性组合环、严格有理区间、Machin π 界、`exp` 有理界；
  - `power.cpp`：有理底数 `^(1/2)` 精确化，`√8→2√2`、`√(1/2)→½√2`；最简根号 `hold()` 断递归；`I^I`、`√I` 特殊幂；
  - `mul.cpp`：同指数数值幂合并（`∛2·∛4=2`、`√2·√3=√6`）；
  - `inifcns.cpp`：`csgn` 接入精确判号；
  - `relational.cpp`：`< > ==` 接入精确判号，消除“两个互斥命题都 false”；
  - `numeric.cpp/.h`：`sqrt(numeric)` 严格模式；`pow(numeric,numeric)` 严格模式（保留原重载以兼容内部）；
  - `gwsalg.h` 用 `__has_include` 适配源码树/安装后两种 include 布局。
- 验证：47 项多组断言全过（`probes/validation-results.txt`），GiNaC 自带 45 项回归全绿。
- **不进 UE 包**：MSVC/GCC ABI 不相容，CLN 的 MSVC 移植链未解。

### 1.3 `GwsExpressionTranslator`（自研）

- 路径：`Source/gewushanhe/public/gwsexpressiontranslator.h`
- `EvaluateExact` 走 GwsSym（π/i/符号变量明确拒绝）；`ToFMath` 输出 FMath 字符串。
- 许可证：AGPL-3.0-or-later；测试 `Gws.Core.ExpressionTranslator`。

### 1.4 `MathVM`（第三方，MIT）

- 路径：`Plugins/MathVM/`，许可证原文 `Plugins/MathVM/LICENSE`
- 上游：`https://github.com/rdeioris/MathVM`，MIT，VersionName 20260824
- **对上游的修改**：仅 `MathVM.uplugin` 的 `"Installed": true → false`（改为项目插件语义）；`.uproject` 启用。源码零改动。
- 用途：并行批量浮点求值；结果不当作精确值。UE5.8 编译 20/20 + DLL 链接通过。

### 1.5 明确不采用的

| 库 | 原因 |
|---|---|
| TeX Engine（Fab 付费） | 付费 + Fab 按席位授权，与 AGPL 分发冲突 |
| Universal Math Expression Translator（付费） | 付费；已由 `GwsExpressionTranslator` 自研替代 |
| MHJ Algorithm Math Engine（免费 Blueprint） | float/shunting-yard，与精度优先冲突；能力被 MathVM + GwsSym 覆盖 |

## 2. 渲染库

### 2.1 `GwsDraw`（自研）

- 路径：`Source/gewushanhe/private/ui/gwsdrawgeometry.h`
- 贝塞尔描边圆、圆角盒 SDF 填充圆、弦高反解段数；测试 `Gws.Ui.DrawGeometry`。

### 2.2 `MicroTeX`（第三方，MIT，**主渲染方案**）

- 路径：`Plugins/GwsFormula/Source/GwsFormula/Private/MicroTeX/`
- 资源：`Plugins/GwsFormula/Resources/MicroTeX/`（78 个字体/映射资源，字体许可证随包保留）
- 上游：`https://github.com/NanoMichael/MicroTeX`，MIT；排版核心为纯 C++17 + tinyxml2。
- 同时 vendored：`tinyxml2.cpp/.h`，zlib 许可证（`LICENSE-tinyxml2`）。
- **对上游的修改（全部为 MSVC/UE 兼容）**：
  1. `utils/nums.h` 与 `box/box_group.cpp`：`PI → TeXPi`，避开 UE 的 `PI` 宏（功能前缀原则）；
  2. `atom/atom_char.h`、`box/box_factory.h`、`box/box_single.h`：前向声明 `Char` 统一为 `class`，消除 MSVC C4099；
  3. 未使用的异常变量 `catch (...& e)` → `catch (...&)`（C4101）；确有使用处保留并恢复命名；
  4. 遮蔽变量加功能前缀：`i → matrixI / largerI`、`box → splitBox`、`x → wideX`（C4456）；
  5. `res/parser/font_parser.cpp`：`accumulate` 返回值显式 `(void)`（C4834）；
  6. `core/parser.cpp`：`return isalpha(c) != 0`（C4800）；
  7. 仅保留核心源码（atom/box/core/fonts/graphic/res/utils），**不引入上游任何平台后端**；
  8. 新增自有后端 `GwsFormulaLibrary.cpp`：实现 `tex::Font`、`tex::TextLayout`、`tex::Graphics2D`，
     把排版结果录成 `FGwsFormulaDrawList`（字形/线段/矩形），交给 Slate 绘制；
  9. `GwsFormula.Build.cs`：`bEnableExceptions=true`、`bUseRTTI=true`、`bUseUnity=false`（上游字体注册依赖各 .cpp 的静态初始化顺序，unity 合并会在运行时崩溃）、
     `PrivateDefinitions.Add("_HAS_STD_BYTE=0")`、`Projects` 依赖。

### 2.3 自写 Slate 子集（辅助兜底）

- 路径：`Source/gewushanhe/public/ui/gwsformulawidget.h` + `private/ui/gwsformulawidget.cpp`
- MicroTeX 解析失败时自动用 `SGwsFormulaWidget::BuildFallback`：普通字符、`/` 分数（带分数线）、`^` 上标。
- `SGwsFormulaWidget::OnPaint` 用 Slate `MakeText/MakeLines/MakeBox` 绘制 MicroTeX 或兜底清单。

## 3. 编译器与 ABI 核查（重要）

**所有第三方源码都由 MSVC 在 UE 模块内现场编译**，不链接任何 MSYS2/GCC 产物：

- MicroTeX 上游 CMake 有 MSVC 分支；vendored 目录内**无任何** `.a/.so/.dll/.lib`；
- 源码中无 `__attribute__`、GCC inline asm 等专属语法（已 grep 核实）；
- MSVC 严格模式暴露的问题按上文逐条修补，编译通过后 `UnrealEditor-GwsFormula.dll` 链接成功；
- 这与 GiNaC/CLN 的情况相反：那边是 GCC 编出的库想链进 UE，ABI 不可调和，故只作离线对照。

## 4. 验证

- `Gws.Ui.FormulaMicroTeX`：`E=mc^2`、`\frac{1}{2}`、`\sqrt{x^2+y^2}`、`\int_0^1 x^2 dx` 四个公式
  均产出绘制清单，并验证兜底子集产出字形与分数线。
- 全部 **23 项 Gws 自动化测试通过**。

## 5. 统一天文模型

`docs/celestial-mechanics.md`：日地、太阳系、地月/白道、日月食与拉格朗日点统一为右手黄道系，
唯一手性出口是 `GwsFrame`；精确常数（√3/2、1/3）走 `GwsSym`；公式读数统一由 LTX/MicroTeX 渲染。

## 6. 本轮新增实验计算库（2026-12-09）

按需求第 7.A 节补齐 16 个实验模块（8 物理 + 8 化学），覆盖矩阵见 `docs/lab-experiment-modules.md`。

**新增 9 个自研纯计算库**（`Source/gewushanhe/public/lab/`，均 AGPL-3.0-or-later，无第三方依赖）：
`GwsAcousticsSolver`、`GwsOpticsSolver`、`GwsThermoSolver`、`GwsRelativitySolver`、
`GwsInductionSolver`、`GwsMechanicsAdvanced`、`GwsAtomSpectraSolver`、`GwsOrbitalSolver`、
`GwsChemistryAdvanced`。

**对上游/既有代码的修改：无。** 本轮未引入任何第三方计算库或渲染库，也未修改 GiNaC/MicroTeX/MathVM。

**数据资产**（`tools/scripts/gen-lab-data.py` 纯 Python 生成）：元素表、氢谱线、轨道采样、实验定义索引，
来源标注为 NIST ASD / IUPAC / 解析公式；均为自生成数据，不涉及第三方库许可证。

**不渲染测试**：按当前任务要求，本轮只写代码与数据资产，未做编译/自动化测试/截图验证；
UE API 兼容性只做了静态核对（`FMath::LogX` 替代不存在的 `Log10`，`!IsFinite` 替代不存在的 `IsInf`）。

## 7. GeoGebra / Giac / GiNaC 决策补记（2026-12-09）

针对"是否把 GGB 搬进 UE"的调研，核实结论见 `docs/ggb-compatibility.md`：
- **不引入 Giac**：官网确认 GPLv3-only（非 or-later），虽与 AGPL 作品可合并（GPLv3 §13），
  但 15 万行 + 多依赖 + MSVC 移植风险，与项目已有的 `GwsSym`/GiNaC 补丁重复；
- **不嵌入浏览器**：UE 内置 WebBrowser（免费 CEF），但无法在 3D 世界原生操作几何对象，
  且与 UE6 迁移方向相反；
- **不复制 GGB 代码/素材**：EUPL→AGPL 为 outbound 兼容且只覆盖源代码，素材/品牌受非商业许可限制；
  本项目只兼容 `.ggb` 的 ZIP+XML 格式事实。
- **自研**：`GwsDynamicGeometry` 纯 C++ 教学子集（依赖图/约束/动态动点/轨迹），
  手性经 `GwsFrame::LeftHandedPosition` 唯一出口；无第三方库、无 GCC 产物、全部 MSVC 现场编译。

## 8. GeoGebra Java → C++ 移植启动（2026-12-09）

- 决策：不重写完整 GGB，移植教学子集；许可证边界见 `Source/gewushanhe/public/ggbport/NOTICE.md`。
- 取证：GitHub API 取回上游 EUPL-1.2 源码头原文（逐字保留在移植文件顶部）、
  `Construction.java`、`GeoElement.java`、`GeoClass.java`，锁定 commit `1c327959`（5.4.940.0）。
  完整仓库克隆（约 2.1GB）在代理下 RPC 中断失败，但 API 逐文件取证足够支撑 P1。
- 已移植（P1）：`GeoClass` 枚举子集、`GeoElement` 数据模型子集
  （`public/ggbport/GgbGeoClass.h`、`GgbGeoElement.h` + 对应 private 实现）。
  算法语义对齐上游（getGeoClassType / isIndependent / isPointOnPath / isMoveable），
  值语义化为 C++ struct，不含 UI/渲染/动画。
- 纪律：每个文件保留 EUPL 头 + AGPL SPDX + 来源 commit；代码放主模块源码树，MSVC 现场编译，
  无 GCC 产物；手性经 GwsFrame；未复制任何 GGB 素材/品牌。
- 后续：P2 表达式解析（GParser）、P3 并入 GwsDynamicGeometry 的 DAG、P4 .ggb XML 载入。

## 9. GGB 移植 P1-P4 推进（2026-12-10）

在上次 P1（GeoClass/GeoElement）基础上补齐：
- `GgbConstruction.h/.cpp`：元素容器 + label→索引映射 + 依赖边注册（对齐上游 Construction.java）；
- `GgbExpression.h/.cpp`：GGB 表达式解析子集（递归下降，+-*/^/一元/括号/函数/变量符号表），
  来源 GParser.java + FunctionParser.java，保留 EUPL 头；语义自检通过；
- `GgbXmlReader.h/.cpp`：geogebra.xml 兼容读取（element/coords/command，纯字符串解析、无第三方库），
  只兼容公开格式事实，不复制 GGB 代码/素材。
- 未做：ZIP 解压（用 UE 内置 FCompression，留作调用方接入）、P3 与 GwsDynamicGeometry 的合并评估。
- 全部 MSVC 现场编译、无 GCC 产物、无旧坑（Log10/IsInf/TMap 花括号/PI 宏）；手性经 GwsFrame。
- 只写代码未启动（按惯例）。

## 10. GGB 移植 P4 完成 + P3 桥接（2026-12-10）

- **P4 完成**：`GgbZipReader.h/.cpp` + `GgbInflate.cpp`——ZIP EOCD/central directory/local header 解析，
  raw-DEFLATE **纯 C++ 自实现**（RFC1951：fixed + dynamic Huffman + LZ77 复制，MSB-first canonical 解码），
  stored 直接拷贝；不引第三方库、不依赖 UE 压缩后端。
  - 关键修正：最初试图给 raw deflate 补 zlib 头 + adler32 交 `FCompression::UncompressMemory`，
    自检发现 adler32 需对**原文**计算（压缩时未知），且 UE5.8 的 zlib 后端不明确 → 改为纯自实现，彻底解耦。
  - 自检：Python 构造真实 .ggb（deflate/dynamic Huffman 块），逐行复刻 C++ inflate 算法解开原文；
    MSB-first 解码修正后 PURE INFLATE OK。按惯例未启动 UE 编译。
- **P3 桥接**：`lab/gwsggbgeometrybridge.h/.cpp`——`GgbConstruction` → `GwsDynamicGeometry` 构造
  （类型映射 + 依赖边复制 + DAG 校验），`EvaluateToValue` 用 GGB 表达式求值驱动数值。
  两个内核都不修改，桥接只读转换。
- **解耦红线（用户强调）**：新增纯层文件只 include CoreMinimal + 纯数据头；
  零 GameFramework/Widgets/Actor/Subsystem/UInterface/Compression 依赖；薄壳（Actor/Slate）仍在更上层。
