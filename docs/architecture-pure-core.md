# 架构规范：纯核心层与 UE 薄壳分离

> 用户原则（2026-12-10）：**除物理引擎依赖外，其他尽量不要完全依赖 UE。**
> 本规范定义"纯核心层"红线与"UE 薄壳"模式，供 6 个 Subsystem + DataAsset + Interface 的重构统一遵循。

## 1. 分层

```
┌─────────────────────────────────────────┐
│ 表现层（允许依赖 UE）                     │
│   ui/ 下 Slate 控件、GameMode             │
│   lab/gwsexperimentbench.h（物理引擎例外） │
└─────────────────────────────────────────┘
                    │ 调用
┌─────────────────────────────────────────┐
│ UE 薄壳层（UCLASS/USTRUCT/UFUNCTION）     │
│   Subsystem ×6 / DataAsset ×1 /          │
│   Interface ×2                           │
│   职责：生命周期、蓝图可见、委托广播、序列化 │
└─────────────────────────────────────────┘
                    │ 持有实例 / 转发
┌─────────────────────────────────────────┐
│ 纯核心层 public/core/（零 UE 框架依赖）    │
│   职责：全部判定/解析/路由/加载策略/查询逻辑 │
│   只 include CoreMinimal + 数据协议头       │
└─────────────────────────────────────────┘
```

## 2. 纯核心层红线（硬性）

1. **禁止** include：`GameFramework/`、`Components/`、`Engine/`、`Widgets/`、`Styling/`、`Rendering/`、`Blueprint/`、`Kismet/`、`UObject/`、`Subsystems/`；
2. **禁止** UE 反射宏：`UCLASS`、`USTRUCT`、`UFUNCTION`、`UPROPERTY`、`UINTERFACE`、`GENERATED_BODY`；
3. **允许** 的 UE 基础类型（属 CoreMinimal，`FString`/`FName`/`FVector`/`TArray`/`TMap`/`double`/`int32`）——它们是值类型/容器，不是框架；
4. 数据协议头（`gwstypes.h`）虽有 USTRUCT/UPROPERTY，但纯核心层只读取其**值语义**（不反射、不序列化），视为协议而非框架依赖；
5. 纯函数或值语义类，无 UObject 生命周期、无 `GetWorld()`、无 Tick 依赖；
6. 确定性：无随机、无 DeltaTime、无帧率耦合。

**物理引擎例外**：`lab/gwsexperimentbench.h`（`AGwsExperimentBench : AActor`）因 Chaos 刚体/受力需要 Actor，保留 UE 依赖；但其读数逻辑仍调用纯求解器，不让物理层反向改实验状态（12.6.3）。

## 3. UE 薄壳模式

每个 B 类壳按此模式改造（示例 DoorCore）：

```cpp
// 纯核心（public/core/gwsdoorcore.h）—— 无 UCLASS
namespace GwsDoorCore {
  struct FCore { TMap<FName, FGwsDoorSpec> Doors; };
  bool Register(FCore& Core, const FGwsDoorSpec& Spec);
  bool TryGet(const FCore& Core, FName Id, FGwsDoorSpec& Out);
  bool CanTraverse(const FCore& Core, FName Id, FName World);
  bool ParseJson(const FString& Json, TArray<FGwsDoorSpec>& Out, FString& Err);
}

// UE 薄壳（portal/gwsdoorcoresubsystem.h）—— 保留外部 API 不变
UCLASS()
class UGwsDoorCoreSubsystem : public UGameInstanceSubsystem {
  UFUNCTION bool RegisterDoor(const FGwsDoorSpec& Spec);       // 转发 Core.Register
  UFUNCTION bool TryGetDoor(FName Id, FGwsDoorSpec& Out) const; // 转发 Core.TryGet
  ...
private:
  GwsDoorCore::FCore Core;   // 唯一状态源
  FOnGwsDoorRegistered OnDoorRegistered;  // 委托留在壳层（UObject 广播）
};
```

**验收**：壳的 UFUNCTION 签名不变 → 所有既有调用点无需修改；逻辑全在 Core → 可脱离 UE 单测。

## 4. 目录约定

- 纯核心：`Source/gewushanhe/public/core/gws<名>.h` + `private/core/gws<名>.cpp`
- UE 薄壳：保持原路径（`portal/`、`world/`、`loading/`、`environment/`、`lab/`）
- 门禁脚本：`tools/scripts/check-decoupling.py`

## 5. 验收

- 门禁脚本对 `public/core/` 与 `private/core/` 零违规；
- 每个 B 类壳的 `.cpp` 中不再包含判定/解析/路由逻辑（只剩转发与委托广播）；
- 物理引擎例外白名单仅含 `gwsexperimentbench`。

## 6. 实施结果（2026-12-10）

已完成 7 个纯核心模块的抽出，UE 壳的 if 全部为 JSON 解析/文件 IO/转发检查，无判定逻辑残留：

| UE 壳（保留外部 API） | 纯核心 | 抽出的逻辑 |
|---|---|---|
| UGwsDoorCoreSubsystem | GwsDoorCore | 注册校验/通行判定/portal 计数 |
| UGwsWorldRegistry (DataAsset) | GwsWorldRegistryCore | 查找/校验（重复/earth/meta） |
| UGwsWorldRouterSubsystem | GwsWorldRouterCore | OpenWorld 校验 + 当前世界状态 |
| UGwsGeoQueryService | GwsGeoQueryCore | 全部 10 个地理查询 |
| UGwsTimeSystemSubsystem | GwsTimeCore | 时间锚点/推进/暂停 |
| UGwsZoneLoadingSubsystem | GwsZoneLoadingCore | 区块注册/邻接预加载判定 |
| UGwsLabConfigSubsystem | GwsLabConfigCore | 按世界参数读写/重力 |

**未抽（无需抽）**：
- 两个 UInterface（IGwsGeoQueryInterface / IGwsLabSolverInterface）：纯虚声明、零实现逻辑，
  UINTERFACE 是蓝图反射必需壳，不绑定任何逻辑；实现已在 GwsGeoQueryCore。
- ui/ 下 Slate 控件与 GameMode：表现层，天生依赖 UE。
- AGwsExperimentBench：物理引擎例外（Chaos 刚体需 Actor）。

**门禁**：`python tools/scripts/check-decoupling.py` 通过；深度扫描 `public/core` + `private/core`
零 UCLASS/USTRUCT/UFUNCTION/UPROPERTY/GENERATED_BODY/GameFramework/Widgets/Subsystems/UObject/Engine 依赖。

**验收方式**：按惯例未启动 UE 编译；转发一致性靠逐函数核对 API 签名与判定规则。

## 7. 计算库完全独立 UE（用户硬约束 2026-12-10）

用户明确要求：**CAS、物/理/化/地计算引擎、GGB 移植——代码里不 #include 任何 UE 头文件、
不链接 UE 库，完全独立 UE**（为 UE6 迁移）。

### 已落地：Source/ThirdParty/SciCore/（纯标准 C++ 计算库，去 gws 前缀专业命名）

25 个头文件，全部：
- 只 include 标准库（`<string>/<vector>/<map>/<cmath>/<cstdint>` 等）；
- 零 `FString/TArray/TMap/FVector/FMath/GEWUSHANHE_API/TEXT/UPROPERTY` 等 UE 符号；
- 用 `g++ -std=c++17 -fsyntax-only` **独立编译通过**（无需 UE include path）；
- 符号运算回归通过（1/3+1/3+1/3==1、√2×√2==2）。

库清单：
- `gwssymbolicmath.h`（GwsSym 精确符号数，整数运算核心）
- `gwsstdtypes.h`（纯 std 基础类型：GwsStdVec3、GwsStdLinearColor、Clamp）
- 12 个求解器：力学/声学/原子光谱/化学/电路/电磁/感应/光学/轨道/相对论/光谱/热学
- 地理核心：天文精度/行星 VSOP87/农历 72 候/粒子/门/时间/世界路由/世界注册表/区域加载/数据协议

### 门禁

`python tools/scripts/check-std-calclibs.py`：扫描 SciCore 禁止 UE token + g++ 独立编译，
任一违规 exit 1。当前 25/25 通过。

### 数据资产

VSOP87B 截断系数（真实 IMCCE 数据，via cosinekitty/astronomy）：
`Content/geo/astronomy/planets/VSOP87-truncated.csv`（779 项，33KB），
每变量每 T 幂取幅度最大的 6 项；角分~度级，教学用途，非完整 VSOP87。

### 边界与剩余

- **纯 std 库已可用**：新计算逻辑直接 include `Source/ThirdParty/SciCore/*.h`，零 UE。
- **UE 侧旧库仍在原路径**（`Source/gewushanhe/public/{core,lab,ggbport,environment}`）：
  它们仍用 UE 类型；调用点切到纯 std 库需要 std::string↔FString 适配（下阶段）。
- 本轮按用户惯例只写代码、未启动 UE 编译；纯 std 库用 g++ 独立验证。
