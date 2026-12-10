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
 *   - 上游来源：org/geogebra/common/kernel/Construction.java (commit 1c327959)
 *   - 移植范围：GeoElement 容器与 label 索引（上游 ArrayList<GeoElement> + HashMap<String,GeoElement>），
 *     不含算法步骤/宏/分组/撤销栈等 UI 状态。
 *   - 语义对照：addElement/removeElement/getElement(label)/indexOf/lookupLabel/getElements。
 *   - 合并作品按 AGPL-3.0-or-later 分发。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later
// Ported-from: EUPL-1.2 GeoGebra Construction.java

#pragma once

#include "CoreMinimal.h"
#include "ggbport/GgbGeoElement.h"

namespace GgbPort
{
	/** GeoGebra Construction 的 C++ 容器子集：元素列表 + label 索引 + 依赖边注册。 */
	class GEWUSHANHE_API FGgbConstruction
	{
	public:
		/** 添加一个元素（复制语义）；label 重复时返回 INDEX_NONE 并置 Error。 */
		int32 AddElement(const FGgbGeoElement& Element);

		/** 按 label 查找元素索引（大小写敏感，与 GGB label 一致）；未找到 INDEX_NONE。 */
		int32 IndexOfLabel(const FString& Label) const;

		/** 按索引取元素（只读）；越界返回 nullptr。 */
		const FGgbGeoElement* GetElement(int32 Index) const;

		/** 按 label 取元素（只读）；未找到 nullptr。 */
		const FGgbGeoElement* GetElementByLabel(const FString& Label) const;

		/** 元素数量。 */
		int32 Num() const { return Elements.Num(); }

		/** 取全部元素（只读引用）。 */
		const TArray<FGgbGeoElement>& GetElements() const { return Elements; }

		/** 注册依赖边：Dependent 依赖 Target，同步写入双方的 Dependencies/Dependents。 */
		bool RegisterDependency(int32 Dependent, int32 Target);

		/** 移除元素（会清理其它元素对它的依赖引用）；删除后索引会变，谨慎用于运行时。 */
		bool RemoveElement(int32 Index);

		/** 清空构造。 */
		void Reset();

		/** 最近一次错误（空=无）。 */
		FString GetError() const { return Error; }

	private:
		TArray<FGgbGeoElement> Elements;
		TMap<FString, int32> LabelIndex;   // label -> 元素索引
		FString Error;
	};
}
