# UE 数学/公式能力的免费替代方案

用户明确要求：**付费插件不要**。本文记录选型、已落地内容与剩余缺口。

## 决策矩阵

| 需求 | 最初的付费方案 | 结论 | 实际采用 |
|---|---|---|---|
| UMG 里渲染 LaTeX 公式 | TeX Engine（Fab，约 ¥239，按席位授权，版本信息 5.2–5.7/5.8 不一致） | **排除**：付费 + Fab EULA 按席位，与 AGPL-3.0 分发有冲突 | 候选：MicroTeX（MIT，C++ 内嵌、无需 TeX 安装）；或自写 Slate 子集渲染（见“剩余缺口”） |
| 运行时表达式求值 / 并行批量 | MathVM（Fab 付费页） | 上游源码是 **MIT**，直接使用源码即可 | **已安装** `Plugins/MathVM`（MIT，VersionName 20260824），支持 UE 5.3–5.8，本机 5.8 编译通过（20/20） |
| 解方程/3D 函数图像 | MHJ Algorithm Math Engine | 免费 Blueprint 实现（GitHub），但内部是 float/shunting-yard，与本项目“精度优先”冲突 | 不引入；需要精确结果时走 `GwsSym`，需要浮点批量时走 MathVM |
| LaTeX/Excel/MATLAB → FMath 字符串 | Universal Math Expression Translator（付费） | **排除**：付费 | **自写** `GwsExpressionTranslator`（本项目 AGPL-3.0-or-later） |

## 已落地

### 1. MathVM（MIT，第三方插件）

- 位置：`Plugins/MathVM/`，许可证原文 `Plugins/MathVM/LICENSE`
- `.uproject` 已启用；`MathVM.uplugin` 的 `Installed` 改为 `false`（项目插件语义）
- 编译验证：`Build.bat gewushanheEditor Win64 Development` → `Result: Succeeded`，
  11 个 MathVM 源文件全部编译，`UnrealEditor-MathVM.dll/.lib` 链接成功
- 用途：并行批量求值（`FMathVM` 的 `MathVMRun*` 系列），结果作为**浮点近似**使用，
  不参与判号/精确比较

### 2. GwsExpressionTranslator（自写，替代 UMET/MHJ 的精确部分）

顶层入口：`Source/gewushanhe/public/gwsexpressiontranslator.h`，命名空间 `GwsExpressionTranslator`。

```
EvaluateExact(Expression, OutValue, OutError) -> bool   // 精确路线：GwsSym 符号数
ToFMath(Expression, OutError)                  -> FString // 互操作路线：FMath 代码字符串
ToString(Value)                                -> FString
```

精确路线支持的语法：数字（含小数，按十进制展开成精确分数）、`+ - * /`、括号、隐式乘法、
`\frac{a}{b}`、`\sqrt{N}`（N 为非负整数）、`^{整数}`、一元正负号。
**π、i、符号变量、非整数指数一律明确报错**，绝不退回 double。

FMath 路线支持 `\frac`、`\sqrt`、`\sin/\cos/\tan/\log/\exp`、`\pi`、`\times/\cdot`、
`\left/\right`、希腊字母变量、`^{...}`，输出示例：

```
\frac{\sin(x)}{\cos(y)}  ->  (FMath::Sin(x) / FMath::Cos(y))
\sqrt{x}+1               ->  FMath::Sqrt(x)+1
x^{2}                    ->  FMath::Pow(x, 2)
\pi                      ->  PI
```

自动化测试 `Gws.Core.ExpressionTranslator` 已通过；连同既有测试共 **22 项 Gws 测试全绿**。

## 剩余缺口：公式渲染

免费候选：

| 候选 | 许可证 | 形态 | 评估 |
|---|---|---|---|
| MicroTeX | MIT | C++ 内嵌库，直接产出绘图指令/路径，无需安装 TeX | 最合适；需加 C ABI shim 或按 MSVC 源码编译，字体资源随包分发（Knuth/OFL 等字体许可证保留） |
| KaTeX | MIT | JavaScript，输出 HTML/MathML | 适合 WebUI/Slate WebBrowser 场景，非原生 UMG |
| 自写 Slate 子集 | AGPL-3.0-or-later | 用 `GwsDraw` + `MakeText` 画分数、根号、上下标 | 零依赖，但与 TeX 排版差距大；只覆盖本项目教学公式子集 |

**已按“MicroTeX 主 + 自写 Slate 子集辅”的混合方案接入**：

- `Plugins/GwsFormula/`：MicroTeX（MIT）核心源码 + tinyxml2，全部由 MSVC 编译；
  自有 `Graphics2D` 后端产出 `FGwsFormulaDrawList`。
- `Source/gewushanhe/private/ui/gwsformulawidget.cpp`：`SGwsFormulaWidget` 绘制清单，
  MicroTeX 解析失败自动降级到自写极简子集（分数/上下标）。
- 测试 `Gws.Ui.FormulaMicroTeX` 通过；全部 23 项 Gws 测试通过。
- 上游修改清单、许可证与 ABI 核查见 `docs/third-party-libraries.md`。

## 许可证边界

- MathVM：MIT，保留版权声明；与 AGPL-3.0 兼容。
- 自写代码：AGPL-3.0-or-later。
- 付费插件一律不引入，避免 Fab EULA 的按席位限制与分发冲突。
