// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// .ggb is a standard ZIP archive; this reader is original C++ work on an open
// format fact. No GeoGebra code or assets are copied. See NOTICE.md.

#pragma once

#include "CoreMinimal.h"

/**
 * .ggb ZIP 容器读取（P4 完成）：解析 ZIP central directory，取出指定条目（默认 geogebra.xml）。
 *
 * 设计约束：
 *   - 不引第三方库；ZIP 结构解析为纯 C++（小端读取，逐字段 memcpy）；
 *   - 解压用自带的纯 C++ raw-DEFLATE 实现（GgbInflate.cpp，RFC1951），
 *     不依赖任何引擎压缩后端（UE6 可移植；也不需要 adler32 校验）；
 *   - 只依赖 CoreMinimal 基础类型，不依赖 Actor/World/UMG/压缩模块（完全解耦）；
 *   - 确定性、无随机。
 */
namespace GgbZipReader
{
	/** 读取结果。 */
	struct FGgbZipResult
	{
		TArray<uint8> Data;      // 解压后的文件字节
		FString Error;
		bool bValid = false;
	};

	/**
	 * 从 .ggb 的字节内容中读取指定条目（默认 geogebra.xml）。
	 * @param ArchiveBytes 整个 .ggb 文件的字节
	 * @param EntryName    要读的条目名（相对包内路径，如 "geogebra.xml"）
	 */
	GEWUSHANHE_API FGgbZipResult ReadEntry(const TArray<uint8>& ArchiveBytes, const FString& EntryName);

	/** 列出 ZIP 内所有条目名（调试/校验用）。 */
	GEWUSHANHE_API TArray<FString> ListEntries(const TArray<uint8>& ArchiveBytes, FString& OutError);

	/** 把字节数组按 UTF-8/Latin-1 转 FString（geogebra.xml 通常是 UTF-8）。 */
	GEWUSHANHE_API FString BytesToString(const TArray<uint8>& Bytes);

	/** 纯 C++ raw-DEFLATE 解压（RFC1951），供 ZIP 条目解压使用；不依赖引擎压缩后端。 */
	GEWUSHANHE_API bool InflateRaw(const TArray<uint8>& Compressed, TArray<uint8>& OutData, FString& OutError);

	GEWUSHANHE_API FString SolverVersion();
}
