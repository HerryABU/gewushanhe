# 项目长期约定（gewushanhe）

## 数值与精度（用户明确要求，优先级最高）

- **严禁用 float/double 模仿符号数学**。√2 不是 1.41421356，1/3 不是 0.33333333。
  需要分数、根号时用 `GwsSym`（`Source/gewushanhe/public/gwssymbolicmath.h`），
  内部全整数运算，慢一点无所谓，**准确性优先**。
- 比较/判号/相等一律走 `GwsSym::Compare` / `GwsSym::Sign`，禁止 `Approximate()` 参与判定
  （它只是绘制与日志的出口）。
- UE 的 `PI` 宏是 float 常量，几何/曲率推导用 `GwsDraw::Pi`(double) 或 `GwsSym`。
- 测试断言要能**回代**（如 `(A/B)*B == A`），不要只断言字符串或靠 epsilon 容差。

## 绘图约定

- Slate 没有 `MakeCircles`。画圆一律走 `GwsDraw`（`private/ui/gwsdrawgeometry.h`）：
  描边用三次贝塞尔圆弧（kappa = 4/3·tan(π/8)），填充用圆角盒 SDF（`MakeGradient` + `CornerRadius`），
  需要顶点数组时用弦高反解段数。**禁止再写固定 20 段/72 段的多边形圆**。

## 坐标系

- 手性转换只允许发生在 `GwsFrame`（`environment/gwsastronomy.h`），调用处零转码。
  详见 `docs/handedness-and-utility-functions.md`。

## 构建

- 本机 UBA 有已知假失败：`Exited with error code 9666` → `[NoUba]` 报 `error code 5` 且无编译器输出。
  兜底：在 `Engine/Source` 下 `cl.exe @<file>.obj.rsp`，再
  `link.exe @UnrealEditor-gewushanhe.dll.rsp /IMPLIB:<...>.lib`（`*.lib.rsp` 里的裸 `/DEF` 会 LNK1146，别用）。
- 自动化测试必须带 `-testexit="Automation Test Queue Empty"`，日志在 `Saved/Logs/gewushanhe.log`。
