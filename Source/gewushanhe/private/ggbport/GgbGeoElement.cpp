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
 * C++ 移植说明：来源 org/geogebra/common/kernel/geos/GeoElement.java (commit 1c327959)。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ggbport/GgbGeoElement.h"
#include "environment/gwsastronomy.h"   // GwsFrame：手性唯一出口

GgbPort::FGgbGeoElement GgbPort::MakeElement(const FString& Label, const FString& XmlType)
{
	FGgbGeoElement E;
	E.Label = Label;
	E.GeoClass = GeoClassFromXmlType(XmlType);
	E.bIndependent = true;
	E.bVisible = true;
	return E;
}

bool GgbPort::IsMoveable(const FGgbGeoElement& Element)
{
	if (!IsMovableClass(Element.GeoClass) || !Element.bVisible)
	{
		return false;
	}
	// 上游语义：自由对象可动；路径上的点可沿路径动；受约束对象由算法驱动。
	return Element.bIndependent || Element.bOnPath;
}

FVector GgbPort::UePosition(const FGgbGeoElement& Element)
{
	// 手性转换只在 GwsFrame，本移植不写 sin/cos 或轴取反。
	return GwsFrame::LeftHandedPosition(Element.Position);
}
