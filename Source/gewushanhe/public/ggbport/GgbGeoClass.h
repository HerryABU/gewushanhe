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
 *   - 上游来源：org/geogebra/common/plugin/GeoClass.java（commit 1c327959）
 *   - 移植范围：仅取教学子集枚举值；去掉 Java 的 UI 资源 ID / 本地化字符串字段
 *   - 合并作品按 AGPL-3.0-or-later 分发（EUPL-1.2 Appendix 列出 AGPLv3，outbound 兼容）
 *   - 保留上游 EUPL 声明如上，不得删除
 */
// SPDX-License-Identifier: AGPL-3.0-or-later
// Ported-from: EUPL-1.2 GeoGebra GeoClass.java

#pragma once

#include "CoreMinimal.h"

namespace GgbPort
{
	/**
	 * GeoGebra GeoClass 的教学子集（上游枚举的 C++ 表达）。
	 * 上游完整枚举含 80+ 项（含 UI 控件/表格/3D），本移植只保留几何/代数核心。
	 * 顺序与上游一致，便于 .ggb XML 的 type 字符串对照。
	 */
	enum class EGgbGeoClass : uint8
	{
		Angle,       // ANGLE
		Boolean,     // BOOLEAN
		Conic,       // CONIC
		Function,    // FUNCTION
		Line,        // LINE
		Locus,       // LOCUS
		Numeric,     // NUMERIC
		Point,       // POINT
		Polygon,     // POLYGON
		Segment,     // SEGMENT
		Ray,         // RAY
		Circle,      // CIRCLE
		Text,        // TEXT
		Unknown      // 上游未覆盖的类型
	};

	/** 上游 GeoClass 的 XML type 字符串 -> 本移植枚举（geogebra.xml 用）。 */
	GEWUSHANHE_API EGgbGeoClass GeoClassFromXmlType(const FString& XmlType);

	/** 本枚举 -> 上游 XML type 字符串（回写/对照用）。 */
	GEWUSHANHE_API FString XmlTypeFromGeoClass(EGgbGeoClass Class);

	/** 是否为"可动几何对象"（上游 isMoveable 的静态判据子集）。 */
	GEWUSHANHE_API bool IsMovableClass(EGgbGeoClass Class);
}
