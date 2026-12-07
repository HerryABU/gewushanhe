# 二维画圆的三种数学路径（GwsDraw）

> 面向维护者：Slate **没有** `MakeCircles`。以前的做法是"手写 20 段 / 72 段多边形"，
> 半径一大就看出折角，半径一小又白扔顶点。本文件记录现在的做法——**给容差，让数学决定形状**。

代码：`Source/gewushanhe/private/ui/gwsdrawgeometry.h`（header-only，命名空间 `GwsDraw`）。
测试：`Gws.Ui.DrawGeometry`（`Source/gewushanhe/private/tests/gwsautomationtests.cpp`）。

---

## 1. 三种路径，各有各的用途

| 需求 | 走哪条路 | Slate API | 为什么 |
|---|---|---|---|
| **描边**圆 / 圆弧 | 三次贝塞尔圆弧 | `MakeCubicBezierSpline` | 解析曲线，误差 0.027%·R，且引擎按平坦度自适应细分 |
| **填充**圆（原子球、日盘底色） | 圆角盒 SDF | `MakeGradient` + `CornerRadius` | 着色器逐像素解 `\|p−c\|−r`，任意尺寸都是正圆，顶点只要 4 个 |
| 需要**顶点数组**（自绘路径、扇形填充、miter 拐角） | 弦高反解段数 | `MakeLines` | 容差→段数，公式可验算，不再猜一个整数 |

三条路都在 `GwsDraw` 里，调用处不出现 `PI`、不出现段数：

```cpp
GwsDraw::DrawDisc(OutDrawElements, LayerId, AllottedGeometry, Center, R, FillColor);
GwsDraw::DrawCircleStroke(OutDrawElements, LayerId, Paint, Center, R, EdgeColor, 1.5f);
GwsDraw::DrawBall(OutDrawElements, LayerId, AllottedGeometry, Paint, Center, R, Fill, Edge);
```

---

## 2. 描边圆：为什么 4 段贝塞尔就够

整圆拆成 4 段 90° 弧。每段的三次贝塞尔控制点臂长：

```
d = R · (4/3) · tan(Δ/4)
```

Δ = 90° 时 `d = 0.5522847498…·R`，即矢量绘图里的 **kappa 常数**（与 `4/3·(√2−1)` 恒等，
测试用这两条独立推导交叉校验，容差 1e-12）。径向误差上界 `0.00027·R`：半径 100px 时约 0.027px，
比任何抗锯齿核都小。

Slate 侧不用我们管细分：`FSlateElementBatcher::AddSplineElement` 用
`Subdivide(...)` 做 **De Casteljau 平坦度细分**（`MaxBiasTimesTwo`），曲线的屏幕空间误差始终在阈值内——
这就是为什么高 DPI / 缩放后不需要手动加段数。

⚠️ 两个单位陷阱（都从引擎源码确认过）：

- **厚度是屏幕像素**（`AddSplineElement`：`HalfThickness = 0.5*Thickness`，再除以 layout scale 转局部空间）。
  传入 `2.0f` 和 `MakeLines` 的厚度语义一致，不要传"局部单位"。
- **点坐标是 `PaintGeometry` 的局部单位**，与 `MakeLines` 相同。

---

## 3. 填充圆：圆 == 圆角半径等于半宽的圆角矩形

`MakeGradient` 的 `CornerRadius` 非零时，`AddGradientElement` 切换着色器到 `ESlateShader::RoundedBox`，
传入 `PixelParams = (0,0,LocalSize.X,LocalSize.Y)`、`PixelParams2 = CornerRadius`。像素着色器里：

```hlsl
float2 pos = size * UV;  float2 center = size / 2;
// 解析符号距离：length(pos - center) - radius
```

半径取 `size/2` 时这个 SDF 描述的正是圆。于是：

- 顶点只要 **4 个**（一个 quad），与半径无关；
- 边缘由 `smoothstep` 做 1px 抗锯齿带，不会出现多边形的棱；
- `CornerRadius` 的单位是**局部单位**（与 `LocalSize` 同一套），所以直接传半径数值即可。

旧实现（`SSubsolarGlobe` 的底色）是 `Y += 1.5f` 的行扫描 `MakeBox`，约 80 个元素，
暗底上能看到横向条纹；现在一个 SDF quad 解决。

⚠️ `MakeGradient` 会 `check(GradientStops.Num() > 0)`，所以至少要给一个 stop；`DrawDisc` 给两个同色 stop
（渐变首尾同色 = 纯色），顺带保证 RoundedBox 路径的 fill/border 两个颜色一致。

---

## 4. 需要顶点数组时：弦高（sagitta）反解段数

多边形逼近圆的间隙就是弦高：

```
s = R · (1 − cos(π/n))      ⇒      n = π / acos(1 − s/R)
```

`GwsDraw::CircleSegmentCount(R, 0.25f)` 就是这条公式的实现：容差给 0.25px，R=60 得到 39 段
（老的硬编码是 20 段，弦高 0.37px 已可见）。测试里同时验证了**最小性**——
把段数减一必须超差，否则就是在浪费顶点。

`BuildCirclePoints` / `BuildArcPoints` 用同一套容差，按扫掠比例分配段数，小弧不浪费。

---

## 5. 精度细节：不要用 `PI`

UE 的 `PI` 宏是 **float** 常量（`3.1415926535897932f`）。任何"用两条公式互相验证"的推导都会被它
卡在 1e-7 量级（本次就撞到过：kappa 两条推导差 5e-8，1e-9 容差直接失败）。
几何计算一律用 `GwsDraw::Pi`（double），测试容差才能收到 1e-12。

---

## 6. 修改检查清单

1. `Build.bat` 编译通过（本机 UBA 有已知缺陷，见下）。
2. `UnrealEditor-Cmd.exe <uproject> -ExecCmds="Automation RunTests Gws" -unattended -nullrhi -nosplash -testexit="Automation Test Queue Empty"`
   全绿（当前 20 项，含 `Gws.Ui.DrawGeometry`）。
3. 新控件不要再出现 `for (int32 S = 0; S <= 20; ++S)` 这类固定段数的圆。
