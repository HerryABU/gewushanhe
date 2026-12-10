// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "geo/gwsdynamicgeometry.h"
#include "ggbport/GgbConstruction.h"

/**
 * P3 桥接：GGB 移植数据模型 <-> GwsDynamicGeometry 自研动态几何核心。
 *
 * 解耦红线（需求 12.9 / 用户强调）：本文件是**纯数学层**——
 *   - 只 include CoreMinimal + 纯数据头，绝不 include Actor/World/UMG/GameMode/Subsystem；
 *   - 全部 double + 值语义 struct，可在任意线程调用；
 *   - UE6 迁移时可直接搬走，薄壳（Actor/Slate）在更上层，不反向污染本层。
 *
 * 职责：把 GGB 的 element/表达式"翻译"成动态几何的构造，不修改任一内核：
 *   - GGB point/line/segment/circle/numeric -> FGwsGeoObject + 依赖边；
 *   - GGB 表达式字符串（含变量）经 GgbPort::ParseExpression/EvaluateExpression 求值，
 *     驱动 numeric/slider 的 Value 或动点参数 T。
 * 坐标一律右手系（与两个内核一致），手性转换留给渲染层经 GwsFrame。
 */
namespace GwsGgbGeometryBridge
{
	/** 转换结果：动态几何构造 + 转换统计 + 错误。 */
	struct FGgbBridgeResult
	{
		GwsDynamicGeometry::FGwsConstruction Geometry;
		int32 ConvertedElements = 0;
		int32 SkippedElements = 0;
		TArray<FString> Warnings;
		FString Error;
		bool bValid = false;
	};

	/**
	 * 把 GgbPort::FGgbConstruction 转换为 GwsDynamicGeometry::FGwsConstruction。
	 * label 保持一致，依赖边按 GGB 元素引用重建；不支持的 GeoClass 计入 Skipped。
	 */
	GEWUSHANHE_API FGgbBridgeResult ToDynamicGeometry(const GgbPort::FGgbConstruction& Source);

	/**
	 * 用 GGB 表达式求值结果写入 numeric/slider 的 Value。
	 * @param Expression  GGB 表达式（如 "a+1" / "sin(b)"）
	 * @param Variables   变量符号表（滑块当前值）
	 * @param OutValue    求值结果
	 * @return 成功 true；解析/定义域错误 false 并写 OutError
	 */
	GEWUSHANHE_API bool EvaluateToValue(const FString& Expression,
		const TMap<FString, double>& Variables, double& OutValue, FString& OutError);

	GEWUSHANHE_API FString SolverVersion();
}
