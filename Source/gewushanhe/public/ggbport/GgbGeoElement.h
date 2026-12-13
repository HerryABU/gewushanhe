/*
 * GeoGebra - Dynamic Mathematics for Everyone
 * Copyright (c) GeoGebra GmbH, Altenbergerstr. 69, 4040 Linz, Austria
 * https://www.geogebra.org
 *
 * This file is licensed by GeoGebra GmbH under the EUPL 1.2 licence and
 * may be used under the EUPL 1.2 in compatible projects (see Article 5
 * and the Appendix of EUPL 1.2 for details).
 * You may obtain a copy of the licence at:
 * https://interoperable-europe.ec.europa.eu/collection/eupl/eupl-text-eupl-12
 *
 * Note: The overall GeoGebra software package is free to use for
 * non-commercial purposes only.
 * See https://www.geogebra.org/license for full licensing details
 *
 * ---------------------------------------------------------------------------
 * C++ 移植说明（格物山禾）：
 *   - 上游来源：org/geogebra/common/kernel/geos/GeoElement.java (commit 1c327959)
 *   - 移植范围：仅数据模型（label / geoClass / 独立性与路径标志 / 坐标与定义对象），
 *     不含 Java 的渲染、UI、动画、样式等 175KB 大类正文。
 *   - 语义对照：getGeoClassType()->GeoClass、isIndependent()->bIndependent、
 *     isPointOnPath()->bOnPath、getParentAlgorithm()->ParentIndex。
 *   - 坐标一律右手系；转 UE 经 GwsFrame::LeftHandedPosition（手性唯一出口）。
 *   - 合并作品按 AGPL-3.0-or-later 分发。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later
// Ported-from: EUPL-1.2 GeoGebra GeoElement.java

#pragma once

#include "CoreMinimal.h"
#include "ggbport/GgbGeoClass.h"

namespace GgbPort
{
	/**
	 * GeoElement 数据模型子集（对齐上游语义，非完整类）。
	 * 上游 GeoElement 是抽象基类；本移植用单一 struct + GeoClass 判别，适合 C++ 值语义。
	 */
	struct FGgbGeoElement
	{
		FString Label;                       // 上游 label，如 "A" / "f" / "c"
		EGgbGeoClass GeoClass = EGgbGeoClass::Unknown;

		FVector Position;                    // Point 的坐标（右手系）
		FVector DefinitionA;                 // Line/Segment 起点 或 Circle 圆心
		FVector DefinitionB;                 // Line/Segment 终点 或 Circle 半径点
		double Value = 0.0;                  // Numeric 值 / Slider 参数 / Circle 半径

		bool bIndependent = true;            // 上游 isIndependent()：自由对象
		bool bOnPath = false;                // 上游 isPointOnPath()：点在路径上
		bool bVisible = true;                // 上游 isVisible()
		int32 ParentIndex = INDEX_NONE;      // 上游 getParentAlgorithm() 的索引化表达
		TArray<int32> Dependencies;          // 本对象依赖的上游（DAG 正向边）
		TArray<int32> Dependents;            // 依赖本对象的下游（DAG 反向边）
	};

	/** 由上游 XML 的 <element type="..."> 构造数据模型骨架。 */
	GEWUSHANHE_API FGgbGeoElement MakeElement(const FString& Label, const FString& XmlType);

	/** 上游 isMoveable() 的移植：类可动 且 非独立对象需按路径/约束判定。 */
	GEWUSHANHE_API bool IsMoveable(const FGgbGeoElement& Element);

	/** 右手位置 -> UE 左手位置，唯一出口转调 GwsFrame。 */
	GEWUSHANHE_API FVector UePosition(const FGgbGeoElement& Element);
}
