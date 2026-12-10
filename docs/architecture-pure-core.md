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
