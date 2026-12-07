# 工具函数与坐标系手性约定

> 面向后期维护者。地理、天文、数学、物理实验**共用同一套角度入口**，手性转换只允许发生在一个地方。

---

## 1. 为什么需要这一层

历史上出现过两次真实错误：

1. **地轴倾角符号写反** —— 经纬网贴图与地球球体镜像，夏至落在错误的半球（commit `7cb9262` 修复）。
2. **四元数顺序写反** —— `spin * tilt` 取代 `tilt * spin`，每帧 `AddActorLocalRotation(FRotator)` 又分解回欧拉角，极轴逐渐翻转，表现为"地球躺倒"。

共同根因是：每个人在自己的 `.cpp` 里手写 `sin/cos` 和 `+90`，符号各写各的。现在全部收敛到 `GwsFrame` 命名空间，**调用处零转码**——看不到 `+90`、轴交换或角度翻转。

---

## 2. 两套坐标系，一眼分清

| | 右手（地理/数学） | 左手（UE 引擎） |
|---|---|---|
| 谁在用 | 天文计算、物理实验、经纬度、人的直觉 | Actor、组件、`FRotator`、`FQuat` |
| 方位角 0° | 正北 | `yaw = 0` 朝正东 |
| 方位角增长 | 顺时针（北→东→南→西） | `yaw` 逆时针（+X→+Y） |
| 轴 | 无显式轴，只有角度 | `+X`=东, `+Y`=北, `+Z`=上 |
| 你的代码里写 | **角度**（度） | **向量/四元数** |

关键换算（**只记这一条**）：

```
UE yaw = 90° - azimuth        azimuth = yaw + 90°
Direction(90°, 0°) = (1,0,0) 正东
Direction(0°,  0°) = (0,1,0) 正北
```

函数命名规则：

- **`LeftHanded*`**：输出 **UE 左手系**的量（向量 / yaw / 四元数）
- **`RightHanded*`**：输出 **地理·数学右手系**的量（方位角 / 仰角）

看到函数名里的 `LeftHanded` / `RightHanded`，就知道这一侧该往哪里传、会从哪里出来。

---

## 3. API 速查

声明在 `Source/gewushanhe/public/environment/gwsastronomy.h`，任何 `.cpp` 里 `#include "environment/gwsastronomy.h"` 即可用。

### 角度 → 方向（最常用）

```cpp
// 方位角 + 仰角 → UE 左手单位向量。太阳、日出日落、风、洋流、力方向都用它。
FVector SunDir = GwsFrame::LeftHandedDirection(AzimuthDeg, ElevationDeg);

// 只有方位角（水平面内，Z=0）。地平线射线、电路图的平面矢量用它。
FVector FlatDir = GwsFrame::LeftHandedHorizontal(AzimuthDeg);
```

约定：

- `AzimuthDeg`：从正北（+Y）起**顺时针**，北=0、东=90、南=180、西=270
- `ElevationDeg`：相对水平面**向上为正**，天顶=90、天底=-90

### 方向 → 角度（反解测量值）

```cpp
double Az, El;
GwsFrame::RightHandedPolar(UEDirection, Az, El);
```

`LeftHandedDirection` 的逆。物理实验里从 UE 向量反推"这个力朝哪个方位角"时用。

### 方位角 ↔ Actor yaw

```cpp
double Yaw = GwsFrame::LeftHandedYaw(AzimuthDeg);      // yaw = 90 - az
double Az  = GwsFrame::RightHandedAzimuth(ActorYaw);   // az  = yaw + 90（罗盘读数）
```

### 自转与倾斜（四元数）

```cpp
FQuat Spin = GwsFrame::LeftHandedSpin(SpinDeg);                       // 绕本地 +Z
FQuat Pose = GwsFrame::LeftHandedTiltedSpin(BaseTiltQuat, SpinDeg);   // tilt * spin
```

**顺序不可交换**。`LeftHandedTiltedSpin` 内部固定为 `tilt * spin`，这样极轴方向在自转中保持不变。交换顺序会重现"地球躺倒"。

---

## 4. 可直接复制的用法示例

### 4.1 太阳位置（日地关卡的真实写法）

```cpp
const FGwsSunState Sun = GwsAstronomy::ComputeSun(JulianDay, LatitudeDeg, 0.0, 0.0);
// 下面这一行就是全部转换，没有 sin/cos、没有轴交换
const FVector SunDir = GwsFrame::LeftHandedDirection(Sun.AzimuthDeg, Sun.ElevationDeg);
GroundSun->SetActorLocation(GroundOrigin + SunDir * GroundRadius);
```

### 4.2 日轨小时点

```cpp
const FGwsSunState Sample = GwsAstronomy::ComputeSun(JulianDayHours, LatitudeDeg, 0.0, 0.0);
const FVector SampleDir = GwsFrame::LeftHandedDirection(Sample.AzimuthDeg, Sample.ElevationDeg);
Dot->SetActorLocation(GroundOrigin + SampleDir * Radius);
```

### 4.3 罗盘朝向（相机 yaw → 方位角）

```cpp
const double ViewAzimuth = GwsFrame::RightHandedAzimuth(static_cast<double>(CameraYaw));
Compass->SetBearing(ViewAzimuth);
```

### 4.4 物理实验：电场力方向

```cpp
// 电场方向用"从北顺时针"的方位角表达，直接转成 UE 向量施加力
FVector Force = GwsFrame::LeftHandedDirection(FieldAzimuthDeg, FieldElevationDeg) * Charge * FieldStrength;
```

### 4.5 物理实验：从实际连接图反解角度

```cpp
FVector WireDirection = EndPoint - StartPoint;
double Az, El;
GwsFrame::RightHandedPolar(WireDirection, Az, El);   // 得到导线在地理/数学约定下的朝向
```

---

## 5. 反例：绝对不要这样写

```cpp
// 错：手写 sin/cos，轴交换靠记忆，符号极易翻
const FVector SunDir(
    FMath::Cos(ElRad) * FMath::Sin(AzRad),
    FMath::Cos(ElRad) * FMath::Cos(AzRad),
    FMath::Sin(ElRad));

// 错：手动 +90，散落在多个文件
const double ViewAzimuth = FMath::Fmod(CameraYaw + 450.0, 360.0);

// 错：逐帧欧拉角累加，极轴会翻倒
Actor->AddActorLocalRotation(FRotator(0.0f, DeltaSeconds * 24.0f, 0.0f));

// 错：四元数顺序交换
SetActorRotation(LeftHandedSpin(SpinDeg) * BaseTiltQuat);
```

这些写法在项目里都出现过，也都被修过。新增代码不要重蹈覆辙。

---

## 6. 验证

自动化测试 `Gws.Core.FrameHandedness`（`Source/gewushanhe/private/tests/gwsautomationtests.cpp`）覆盖：

- 四方方位：北=+Y、东=+X、南=-Y、西=-X、天顶=+Z
- 水平向量的 Z=0
- `LeftHandedDirection` ↔ `RightHandedPolar` 往返转换（7 个方位 × 4 个仰角）
- yaw ↔ azimuth 换算
- 四元数顺序：验证 `tilt * spin` 保持极轴不变、交换顺序会让极轴翻倒

运行方式（项目文档里的标准命令，**必须带 `-testexit`**）：

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" `
  "<项目路径>\gewushanhe.uproject" `
  "-ExecCmds=Automation RunTests Gws.Core.FrameHandedness" `
  "-testexit=Automation Test Queue Empty" -NoZenAutoLaunch -unattended -nop4 -nullrhi
```

期望日志：`Test Completed. Result={Success} Name={FrameHandedness}`

---

## 7. 扩展约定

新增工具函数时遵守：

1. 输入用**地理/数学约定**（度），输出按命名前缀决定手性
2. 函数名必须带 `LeftHanded` / `RightHanded`，不允许裸名
3. 轴映射、角度归一化、符号修正全部在函数内部，调用处零转码
4. 在 `Gws.Core.FrameHandedness` 测试里补对应断言
5. 更新本文档
