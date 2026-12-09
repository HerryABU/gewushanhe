// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * 动态几何核心（参考 GeoGebra 的能力子集，纯 C++ 自研，非衍生作品）。
 *
 * 设计约束（需求 12.9 UE6 可移植 / 7.A.9）：
 *   - 不依赖 Actor/World/UEngine，全部 double，可在任意线程调用；
 *   - 用依赖图（DAG）+ 脏标记做增量重算，拖动自由点只重算下游；
 *   - 坐标一律右手系（数学/地理惯例），转 UE 左手由调用方经 GwsFrame（手性转换唯一出口）；
 *   - 确定性：同一初始状态 + 同一参数 = 同一结果，无浮点随机、无帧率依赖。
 *
 * 与 GGB 的关系：只实现"点/线/圆 + 约束 + 动态动点 + 轨迹"这一教学子集，
 * 不解析 ggb 脚本、不复制 GeoGebra 素材；文件格式兼容见 docs/ggb-compatibility.md。
 */
namespace GwsDynamicGeometry
{
	/** 几何对象类型。 */
	enum class EGwsGeoObjectType : uint8
	{
		Point,        // 自由点：参数化坐标，可拖动
		Line,         // 直线：由两点定义
		Segment,      // 线段：由两端点定义
		Circle,       // 圆：由圆心 + 半径点定义
		Slider,       // 滑动条：标量参数
		DynamicPoint  // 动点：沿路径按参数 t 运动
	};

	/** 约束类型（教学常用子集）。 */
	enum class EGwsConstraintType : uint8
	{
		PointOnObject,   // 点 A 在线/圆 B 上
		Distance,        // |A-B| = value
		Parallel,        // 线 A ∥ 线 B
		Perpendicular,   // 线 A ⊥ 线 B
		Midpoint,        // 点 C 是线段 AB 中点
		FixedDistance    // 两点距离固定（等价 Distance，用当前值锁定）
	};

	/** 一个几何对象。Dependencies 存所依赖对象索引（DAG 的边）。 */
	struct FGwsGeoObject
	{
		FString Label;                       // "A" / "f" / "c"
		EGwsGeoObjectType Type = EGwsGeoObjectType::Point;
		FVector Position;                    // Point/DynamicPoint 当前位置（右手系）
		FVector ParamA;                      // Line/Segment 第一点 或 Circle 圆心
		FVector ParamB;                      // Line/Segment 第二点 或 Circle 半径点
		double Value = 0.0;                  // Slider 值 或 Circle 半径
		double T = 0.0;                      // DynamicPoint 路径参数（0..1 或 0..2π）
		int32 PathIndex = INDEX_NONE;        // DynamicPoint 所沿 Line/Segment/Circle 的对象索引
		TArray<int32> Dependencies;          // DAG 前驱：本对象依赖谁
	};

	/** 一条约束。 */
	struct FGwsConstraint
	{
		EGwsConstraintType Type = EGwsConstraintType::Distance;
		int32 ObjectA = INDEX_NONE;
		int32 ObjectB = INDEX_NONE;
		int32 ObjectC = INDEX_NONE;
		double Value = 0.0;                  // Distance 的目标值
	};

	/** 轨迹采样配置。 */
	struct FGwsLocusConfig
	{
		int32 DynamicPointIndex = INDEX_NONE;
		int32 SampleCount = 128;             // 采样点数（钳制 4..4096）
	};

	/** 整个构造（场景）。 */
	struct FGwsConstruction
	{
		TArray<FGwsGeoObject> Objects;
		TArray<FGwsConstraint> Constraints;
		FString Error;                       // 校验/求解失败原因
		bool bValid = false;
	};

	/** 创建自由点。 */
	GEWUSHANHE_API int32 AddPoint(FGwsConstruction& C, const FString& Label, const FVector& Position);

	/** 创建由两点定义的直线/线段。 */
	GEWUSHANHE_API int32 AddLine(FGwsConstruction& C, const FString& Label, int32 PointA, int32 PointB, bool bSegment);

	/** 创建由圆心 + 半径点定义的圆。 */
	GEWUSHANHE_API int32 AddCircle(FGwsConstruction& C, const FString& Label, int32 CenterPoint, int32 RadiusPoint);

	/** 创建滑动条（标量参数）。 */
	GEWUSHANHE_API int32 AddSlider(FGwsConstruction& C, const FString& Label, double Value);

	/** 创建动态动点，沿 PathIndex（Line/Segment/Circle）按参数 T 运动。 */
	GEWUSHANHE_API int32 AddDynamicPoint(FGwsConstruction& C, const FString& Label, int32 PathIndex, double T);

	/** 添加约束。 */
	GEWUSHANHE_API void AddConstraint(FGwsConstruction& C, EGwsConstraintType Type,
		int32 A, int32 B, int32 CIndex, double Value);

	/** 校验依赖图：拓扑排序 + 循环依赖检测；成功返回 true 并写出拓扑序。 */
	GEWUSHANHE_API bool ValidateGraph(const FGwsConstruction& C, TArray<int32>& OutTopoOrder, FString& OutError);

	/**
	 * 全量求解：按拓扑序重算所有对象（含约束投影）。
	 * 用于初始化或结构变化后；运行时拖动用 RecomputeFrom 做增量重算。
	 */
	GEWUSHANHE_API void RecomputeAll(FGwsConstruction& C);

	/** 增量重算：从 ChangedIndex 出发，只重算其下游（脏标记传递）。 */
	GEWUSHANHE_API void RecomputeFrom(FGwsConstruction& C, int32 ChangedIndex);

	/** 设置滑动条值并触发下游重算。 */
	GEWUSHANHE_API void SetSliderValue(FGwsConstruction& C, int32 SliderIndex, double Value);

	/** 设置动态动点参数 t 并重算自身位置（沿路径求值）。 */
	GEWUSHANHE_API void SetDynamicParameter(FGwsConstruction& C, int32 DynamicPointIndex, double T);

	/** 采样动点轨迹（改变 t 扫描路径，得到位置序列，右手系）。 */
	GEWUSHANHE_API TArray<FVector> SampleLocus(const FGwsConstruction& C, const FGwsLocusConfig& Config);

	/** 点到直线的垂足（约束投影用），纯几何。 */
	GEWUSHANHE_API FVector ProjectPointOnLine(const FVector& P, const FVector& A, const FVector& B);

	/**
	 * 右手位置 -> UE 左手位置：唯一出口，内部转调 GwsFrame::LeftHandedPosition，
	 * 几何模块不自行写 sin/cos 或坐标取反（避免手性逻辑散落）。
	 */
	GEWUSHANHE_API FVector UePositionFromRightHanded(const FVector& RightHandedPosition);

	GEWUSHANHE_API FString SolverVersion();
}
