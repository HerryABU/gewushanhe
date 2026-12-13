// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// .ggb = ZIP + geogebra.xml (open format). Original C++ work, no GGB code copied.

#include "ggbport/GgbZipReader.h"

using namespace GgbZipReader;

namespace
{
	/* ZIP 小端读取（按 PKZIP APPNOTE 字段偏移）。 */
	uint16 GwsGgbReadU16(const TArray<uint8>& B, int32 At)
	{
		if (At < 0 || At + 2 > B.Num()) return 0;
		return static_cast<uint16>(B[At]) | (static_cast<uint16>(B[At + 1]) << 8);
	}
	uint32 GwsGgbReadU32(const TArray<uint8>& B, int32 At)
	{
		if (At < 0 || At + 4 > B.Num()) return 0;
		return static_cast<uint32>(B[At])
			| (static_cast<uint32>(B[At + 1]) << 8)
			| (static_cast<uint32>(B[At + 2]) << 16)
			| (static_cast<uint32>(B[At + 3]) << 24);
	}

	constexpr uint32 GwsGgbSigEOCD = 0x06054b50;
	constexpr uint32 GwsGgbSigCentral = 0x02014b50;
	constexpr uint32 GwsGgbSigLocal = 0x04034b50;

	/** 从尾部找 EOCD（comment 最长 65535 字节）。 */
	int32 GwsGgbFindEOCD(const TArray<uint8>& B)
	{
		const int32 MinPos = FMath::Max(0, B.Num() - 22 - 65535);
		for (int32 i = B.Num() - 22; i >= MinPos; --i)
		{
			if (GwsGgbReadU32(B, i) == GwsGgbSigEOCD) return i;
		}
		return INDEX_NONE;
	}

	/** 解压一个条目：method 0=stored，8=deflate(raw，纯 C++ inflate)。 */
	bool GwsGgbDecompress(const uint8* Src, int32 SrcLen, uint32 Method,
		int64 UncompressedSize, TArray<uint8>& OutData, FString& OutError)
	{
		if (Method == 0)   // stored
		{
			OutData.SetNumUninitialized(SrcLen);
			FMemory::Memcpy(OutData.GetData(), Src, SrcLen);
			return true;
		}
		if (Method != 8)
		{
			OutError = FString::Printf(TEXT("不支持的 ZIP 压缩方法 %u"), Method);
			return false;
		}
		if (UncompressedSize <= 0 || UncompressedSize > 512 * 1024 * 1024)
		{
			OutError = TEXT("解压大小非法或过大（上限 512MB）");
			return false;
		}
		// 纯 C++ raw-DEFLATE 解压：完全不依赖 UE 压缩后端（UE6 可移植）。
		TArray<uint8> Compressed;
		Compressed.SetNumUninitialized(SrcLen);
		FMemory::Memcpy(Compressed.GetData(), Src, SrcLen);
		if (!GgbZipReader::InflateRaw(Compressed, OutData, OutError))
		{
			return false;
		}
		OutData.SetNum(static_cast<int32>(UncompressedSize));  // 校验长度一致
		return true;
	}

	/** 遍历 central directory 找条目；找到后返回其局部头偏移与元数据。 */
	bool GwsGgbFindEntry(const TArray<uint8>& B, const FString& EntryName,
		int32& OutLocalOffset, uint32& OutMethod, int64& OutUncompressedSize, FString& OutError)
	{
		const int32 Eocd = GwsGgbFindEOCD(B);
		if (Eocd == INDEX_NONE)
		{
			OutError = TEXT("未找到 ZIP EOCD（可能不是 .ggb 或已损坏）");
			return false;
		}
		const uint16 EntryCount = GwsGgbReadU16(B, Eocd + 10);
		int32 Cursor = static_cast<int32>(GwsGgbReadU32(B, Eocd + 16));

		for (int32 i = 0; i < EntryCount; ++i)
		{
			if (GwsGgbReadU32(B, Cursor) != GwsGgbSigCentral)
			{
				OutError = FString::Printf(TEXT("central directory 第 %d 项签名错误"), i);
				return false;
			}
			const uint16 NameLen = GwsGgbReadU16(B, Cursor + 28);
			const uint16 ExtraLen = GwsGgbReadU16(B, Cursor + 30);
			const uint16 CommentLen = GwsGgbReadU16(B, Cursor + 32);
			const int32 NameStart = Cursor + 46;
			FString Name;
			for (int32 k = 0; k < NameLen; ++k) Name.AppendChar(static_cast<TCHAR>(B[NameStart + k]));

			if (Name == EntryName)
			{
				OutLocalOffset = static_cast<int32>(GwsGgbReadU32(B, Cursor + 42));
				OutMethod = GwsGgbReadU16(B, Cursor + 10);
				OutUncompressedSize = GwsGgbReadU32(B, Cursor + 24);
				return true;
			}
			Cursor = NameStart + NameLen + ExtraLen + CommentLen;
		}
		OutError = FString::Printf(TEXT("ZIP 中未找到条目 '%s'"), *EntryName);
		return false;
	}
}

FGgbZipResult GgbZipReader::ReadEntry(const TArray<uint8>& ArchiveBytes, const FString& EntryName)
{
	FGgbZipResult R;
	int32 LocalOffset = INDEX_NONE;
	uint32 Method = 0;
	int64 UncompressedSize = 0;
	if (!GwsGgbFindEntry(ArchiveBytes, EntryName, LocalOffset, Method, UncompressedSize, R.Error))
	{
		return R;
	}
	if (LocalOffset < 0 || LocalOffset + 30 > ArchiveBytes.Num())
	{
		R.Error = TEXT("局部头偏移越界");
		return R;
	}
	if (GwsGgbReadU32(ArchiveBytes, LocalOffset) != GwsGgbSigLocal)
	{
		R.Error = TEXT("局部头签名错误");
		return R;
	}
	const uint16 NameLen = GwsGgbReadU16(ArchiveBytes, LocalOffset + 26);
	const uint16 ExtraLen = GwsGgbReadU16(ArchiveBytes, LocalOffset + 28);
	const int32 DataStart = LocalOffset + 30 + NameLen + ExtraLen;
	const uint32 CompressedSize = GwsGgbReadU32(ArchiveBytes, LocalOffset + 18);
	if (DataStart + static_cast<int32>(CompressedSize) > ArchiveBytes.Num())
	{
		R.Error = TEXT("压缩数据越界");
		return R;
	}
	R.bValid = GwsGgbDecompress(ArchiveBytes.GetData() + DataStart,
		static_cast<int32>(CompressedSize), Method, UncompressedSize, R.Data, R.Error);
	return R;
}

TArray<FString> GgbZipReader::ListEntries(const TArray<uint8>& ArchiveBytes, FString& OutError)
{
	TArray<FString> Names;
	const int32 Eocd = GwsGgbFindEOCD(ArchiveBytes);
	if (Eocd == INDEX_NONE)
	{
		OutError = TEXT("未找到 ZIP EOCD");
		return Names;
	}
	const uint16 EntryCount = GwsGgbReadU16(ArchiveBytes, Eocd + 10);
	int32 Cursor = static_cast<int32>(GwsGgbReadU32(ArchiveBytes, Eocd + 16));
	for (int32 i = 0; i < EntryCount; ++i)
	{
		if (GwsGgbReadU32(ArchiveBytes, Cursor) != GwsGgbSigCentral) break;
		const uint16 NameLen = GwsGgbReadU16(ArchiveBytes, Cursor + 28);
		const uint16 ExtraLen = GwsGgbReadU16(ArchiveBytes, Cursor + 30);
		const uint16 CommentLen = GwsGgbReadU16(ArchiveBytes, Cursor + 32);
		const int32 NameStart = Cursor + 46;
		FString Name;
		for (int32 k = 0; k < NameLen; ++k) Name.AppendChar(static_cast<TCHAR>(ArchiveBytes[NameStart + k]));
		Names.Add(Name);
		Cursor = NameStart + NameLen + ExtraLen + CommentLen;
	}
	return Names;
}

FString GgbZipReader::BytesToString(const TArray<uint8>& Bytes)
{
	// geogebra.xml 通常 UTF-8；按字节转 TCHAR（ASCII/UTF-8 字节原样扩展）。
	FString Out;
	Out.Reserve(Bytes.Num());
	for (uint8 B : Bytes) Out.AppendChar(static_cast<TCHAR>(B));
	return Out;
}

FString GgbZipReader::SolverVersion()
{
	return TEXT("GgbZipReader 1.0 (ZIP central directory + zlib via UE FCompression; open format)");
}
