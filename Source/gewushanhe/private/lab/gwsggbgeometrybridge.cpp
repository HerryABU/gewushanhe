// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsggbgeometrybridge.h"
#include "ggbport/GgbExpression.h"

using namespace GwsGgbGeometryBridge;

namespace
{
	/** GGB GeoClass -> 动态几何对象类型；不可映射返回 false。 */
	bool GwsBridgeMapClass(GgbPort::EGgbGeoClass Class, GwsDynamicGeometry::EGwsGeoObjectType& OutType)
	{
		switch (Class)
		{
		case GgbPort::EGgbGeoClass::Point:   OutType = GwsDynamicGeometry::EGwsGeoObjectType::Point;  return true;
		case GgbPort::EGgbGeoClass::Line:    OutType = GwsDynamicGeometry::EGwsGeoObjectType::Line;   return true;
		case GgbPort::EGgbGeoClass::Segment: OutType = GwsDynamicGeometry::EGwsGeoObjectType::Segment; return true;
		case GgbPort::EGgbGeoClass::Circle:  OutType = GwsDynamicGeometry::EGwsGeoObjectType::Circle; return true;
		case GgbPort::EGgbGeoClass::Numeric: OutType = GwsDynamicGeometry::EGwsGeoObjectType::Slider; return true;
		case GgbPort::EGgbGeoClass::Locus:   OutType = GwsDynamicGeometry::EGwsGeoObjectType::DynamicPoint; return true;
		default: return false;
		}
	}
}

FGgbBridgeResult GwsGgbGeometryBridge::ToDynamicGeometry(const GgbPort::FGgbConstruction& Source)
{
	FGgbBridgeResult R;
	const TArray<GgbPort::FGgbGeoElement>& SourceElements = Source.GetElements();

	// 第一遍：逐元素映射类型与坐标/参数（索引与源一一对应，便于依赖边复制）。
	TArray<int32> SourceToTarget;
	SourceToTarget.SetNum(SourceElements.Num());
	for (int32 i = 0; i < SourceElements.Num(); ++i)
	{
		SourceToTarget[i] = INDEX_NONE;
		const GgbPort::FGgbGeoElement& Src = SourceElements[i];
		GwsDynamicGeometry::EGwsGeoObjectType TargetType;
		if (!GwsBridgeMapClass(Src.GeoClass, TargetType))
		{
			++R.SkippedElements;
			R.Warnings.Add(FString::Printf(TEXT("元素 %s 类型不可映射，跳过"), *Src.Label));
			continue;
		}

		GwsDynamicGeometry::FGwsGeoObject Obj;
		Obj.Label = Src.Label;
		Obj.Type = TargetType;
		Obj.Position = Src.Position;       // 右手系 -> 右手系，不转手性
		Obj.ParamA = Src.DefinitionA;
		Obj.ParamB = Src.DefinitionB;
		Obj.Value = Src.Value;
		// DynamicPoint 的 PathIndex 在 GGB 源里没有直接字段，留 INDEX_NONE，
		// 调用方可在得到结果后用 GwsDynamicGeometry 的 API 补设。
		Obj.T = 0.0;

		const int32 Index = R.Geometry.Objects.Add(Obj);
		SourceToTarget[i] = Index;
		++R.ConvertedElements;
	}

	// 第二遍：复制依赖边（源索引 -> 目标索引），跳过被跳过的元素。
	for (int32 i = 0; i < SourceElements.Num(); ++i)
	{
		if (SourceToTarget[i] == INDEX_NONE) continue;
		const GgbPort::FGgbGeoElement& Src = SourceElements[i];
		GwsDynamicGeometry::FGwsGeoObject& Dst = R.Geometry.Objects[SourceToTarget[i]];
		for (int32 Dep : Src.Dependencies)
		{
			if (Dep >= 0 && Dep < SourceToTarget.Num() && SourceToTarget[Dep] != INDEX_NONE)
			{
				Dst.Dependencies.AddUnique(SourceToTarget[Dep]);
			}
		}
	}

	// 校验依赖图（纯函数，无副作用）；循环依赖则报错但不丢弃已转换对象。
	TArray<int32> Topo;
	FString GraphError;
	if (!GwsDynamicGeometry::ValidateGraph(R.Geometry, Topo, GraphError))
	{
		R.Error = GraphError;
		R.bValid = false;
		return R;
	}
	R.Geometry.bValid = true;
	R.bValid = true;
	return R;
}

bool GwsGgbGeometryBridge::EvaluateToValue(const FString& Expression,
	const TMap<FString, double>& Variables, double& OutValue, FString& OutError)
{
	const GgbPort::FGgbParseResult Parsed = GgbPort::ParseExpression(Expression);
	if (!Parsed.bValid)
	{
		OutError = Parsed.Error;
		OutValue = 0.0;
		return false;
	}
	bool bHadUndefined = false;
	return GgbPort::EvaluateExpression(Parsed.Expr, Variables, OutValue, bHadUndefined, OutError);
}

FString GwsGgbGeometryBridge::SolverVersion()
{
	return TEXT("GwsGgbGeometryBridge 1.0 (GGB model -> GwsDynamicGeometry; pure math layer, no Actor/World)");
}
