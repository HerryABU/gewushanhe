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
 * C++ 移植说明：来源 org/geogebra/common/plugin/GeoClass.java (commit 1c327959)。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ggbport/GgbGeoClass.h"

using namespace GgbPort;

namespace
{
	/** Java 枚举名 -> 移植枚举；字符串与上游 GeoClass 常量名一致（大小写不敏感）。 */
	EGgbGeoClass GgbGgbClassFromName(const FString& Name)
	{
		if (Name == TEXT("angle"))    return EGgbGeoClass::Angle;
		if (Name == TEXT("boolean"))  return EGgbGeoClass::Boolean;
		if (Name == TEXT("conic"))    return EGgbGeoClass::Conic;
		if (Name == TEXT("function")) return EGgbGeoClass::Function;
		if (Name == TEXT("line"))     return EGgbGeoClass::Line;
		if (Name == TEXT("locus"))    return EGgbGeoClass::Locus;
		if (Name == TEXT("numeric"))  return EGgbGeoClass::Numeric;
		if (Name == TEXT("point"))    return EGgbGeoClass::Point;
		if (Name == TEXT("polygon"))  return EGgbGeoClass::Polygon;
		if (Name == TEXT("segment"))  return EGgbGeoClass::Segment;
		if (Name == TEXT("ray"))      return EGgbGeoClass::Ray;
		if (Name == TEXT("circle"))   return EGgbGeoClass::Circle;
		if (Name == TEXT("text"))     return EGgbGeoClass::Text;
		return EGgbGeoClass::Unknown;
	}
}

EGgbGeoClass GgbPort::GeoClassFromXmlType(const FString& XmlType)
{
	// geogebra.xml 的 type 属性如 "point" / "segment" / "line" 等。
	return GgbGgbClassFromName(XmlType.ToLower());
}

FString GgbPort::XmlTypeFromGeoClass(EGgbGeoClass Class)
{
	switch (Class)
	{
	case EGgbGeoClass::Angle:    return TEXT("angle");
	case EGgbGeoClass::Boolean:  return TEXT("boolean");
	case EGgbGeoClass::Conic:    return TEXT("conic");
	case EGgbGeoClass::Function: return TEXT("function");
	case EGgbGeoClass::Line:     return TEXT("line");
	case EGgbGeoClass::Locus:    return TEXT("locus");
	case EGgbGeoClass::Numeric:  return TEXT("numeric");
	case EGgbGeoClass::Point:    return TEXT("point");
	case EGgbGeoClass::Polygon:  return TEXT("polygon");
	case EGgbGeoClass::Segment:  return TEXT("segment");
	case EGgbGeoClass::Ray:      return TEXT("ray");
	case EGgbGeoClass::Circle:   return TEXT("circle");
	case EGgbGeoClass::Text:     return TEXT("text");
	default:                     return TEXT("unknown");
	}
}

bool GgbPort::IsMovableClass(EGgbGeoClass Class)
{
	// 上游 isMoveable：点/线/圆/线段/射线/多边形可动；数值/文本/布尔/轨迹不可动。
	switch (Class)
	{
	case EGgbGeoClass::Point:
	case EGgbGeoClass::Line:
	case EGgbGeoClass::Circle:
	case EGgbGeoClass::Segment:
	case EGgbGeoClass::Ray:
	case EGgbGeoClass::Polygon:
		return true;
	default:
		return false;
	}
}
