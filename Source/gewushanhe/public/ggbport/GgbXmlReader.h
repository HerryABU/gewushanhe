// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// GGB format compatibility: ZIP + geogebra.xml is an open format fact;
// no GeoGebra source code or assets are copied here (this file is original work,
// placed alongside EUPL-derived ports for coherence). See NOTICE.md.
// Upstream format reference: geogebra.org (EUPL-1.2 project); see NOTICE.md.

#pragma once

#include "CoreMinimal.h"
#include "ggbport/GgbConstruction.h"

/**
 * .ggb 格式兼容读取器（P4）：解析已解压的 geogebra.xml 文本，重建 GgbConstruction。
 *
 * 定位：只兼容"文件格式"这一公开事实（.ggb = ZIP 包，内含 geogebra.xml），
 * 不复制 GeoGebra 代码/素材；XML 标签语义来自 GGB 公开文档。
 * ZIP 解压由调用方用 UE 内置压缩能力完成（见 README 的接入说明）。
 *
 * 支持的 XML 子集：<element type label> + <coords x y z>，<command name> + <input a0..>。
 * 纯字符串解析、不引第三方库、确定性、无随机。
 */
namespace GgbXmlReader
{
	/** 解析结果：构造 + 元素数/命令数 + 错误。 */
	struct FGgbReadResult
	{
		GgbPort::FGgbConstruction Construction;
		int32 ElementCount = 0;
		int32 CommandCount = 0;
		FString Error;
		bool bValid = false;
	};

	/** 解析 geogebra.xml 字符串（仅 construction 内的 element/command）。 */
	GEWUSHANHE_API FGgbReadResult ParseGeogebraXml(const FString& XmlText);

	/** 从一段 XML 中提取指定属性名的值（大小写敏感，支持单/双引号）；未找到返回空。 */
	GEWUSHANHE_API FString ExtractAttribute(const FString& TagText, const FString& AttrName);

	GEWUSHANHE_API FString SolverVersion();
}
