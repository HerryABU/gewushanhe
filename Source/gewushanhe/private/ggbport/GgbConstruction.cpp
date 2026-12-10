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
 * C++ 移植说明：来源 org/geogebra/common/kernel/Construction.java (commit 1c327959)。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ggbport/GgbConstruction.h"

int32 GgbPort::FGgbConstruction::AddElement(const FGgbGeoElement& Element)
{
	Error.Empty();
	if (Element.Label.IsEmpty())
	{
		Error = TEXT("GeoElement 的 label 不可为空");
		return INDEX_NONE;
	}
	if (LabelIndex.Contains(Element.Label))
	{
		Error = FString::Printf(TEXT("label 重复：%s"), *Element.Label);
		return INDEX_NONE;
	}
	const int32 Index = Elements.Add(Element);
	LabelIndex.Add(Element.Label, Index);
	return Index;
}

int32 GgbPort::FGgbConstruction::IndexOfLabel(const FString& Label) const
{
	const int32* Found = LabelIndex.Find(Label);
	return Found ? *Found : INDEX_NONE;
}

const GgbPort::FGgbGeoElement* GgbPort::FGgbConstruction::GetElement(int32 Index) const
{
	return Elements.IsValidIndex(Index) ? &Elements[Index] : nullptr;
}

const GgbPort::FGgbGeoElement* GgbPort::FGgbConstruction::GetElementByLabel(const FString& Label) const
{
	const int32 Index = IndexOfLabel(Label);
	return Index == INDEX_NONE ? nullptr : GetElement(Index);
}

bool GgbPort::FGgbConstruction::RegisterDependency(int32 Dependent, int32 Target)
{
	Error.Empty();
	if (!Elements.IsValidIndex(Dependent) || !Elements.IsValidIndex(Target) || Dependent == Target)
	{
		Error = TEXT("依赖边索引非法或自依赖");
		return false;
	}
	Elements[Dependent].Dependencies.AddUnique(Target);
	Elements[Target].Dependents.AddUnique(Dependent);
	return true;
}

bool GgbPort::FGgbConstruction::RemoveElement(int32 Index)
{
	Error.Empty();
	if (!Elements.IsValidIndex(Index))
	{
		Error = TEXT("删除索引越界");
		return false;
	}
	const FString Label = Elements[Index].Label;
	// 清理其它元素对它的引用（上游 removeElement 的依赖清理子集）。
	for (FGgbGeoElement& E : Elements)
	{
		E.Dependencies.Remove(Index);
		E.Dependents.Remove(Index);
		// 索引平移：大于 Index 的引用减一。
		for (int32& D : E.Dependencies) if (D > Index) --D;
		for (int32& D : E.Dependents)   if (D > Index) --D;
	}
	Elements.RemoveAt(Index);
	LabelIndex.Remove(Label);
	// 重建 label 索引（索引已平移）。
	LabelIndex.Reset();
	for (int32 i = 0; i < Elements.Num(); ++i)
	{
		LabelIndex.Add(Elements[i].Label, i);
	}
	return true;
}

void GgbPort::FGgbConstruction::Reset()
{
	Elements.Reset();
	LabelIndex.Reset();
	Error.Empty();
}
