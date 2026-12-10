// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// Minimal raw-DEFLATE (RFC 1951) inflater for .ggb ZIP entries.
// Pure C++, no UE compression backend, no third-party library -> fully decoupled
// from the engine and portable to UE6. Original implementation.

#include "ggbport/GgbZipReader.h"

namespace
{
	/** 位读取器：DEFLATE 是小端位序。 */
	struct FGwsGgbBitReader
	{
		const uint8* Data;
		int32 ByteLen;
		int32 BitPos = 0;

		uint32 ReadBits(int32 Count)
		{
			uint32 Value = 0;
			for (int32 i = 0; i < Count; ++i)
			{
				const int32 Byte = BitPos / 8;
				const int32 Bit = BitPos % 8;
				if (Byte >= ByteLen) return 0;
				Value |= static_cast<uint32>((Data[Byte] >> Bit) & 1) << i;
				++BitPos;
			}
			return Value;
		}
		void AlignToByte() { BitPos = (BitPos + 7) & ~7; }
	};

	/** Huffman 解码表：按 (码长, 码值) 查符号。 */
	struct FGwsGgbHuffman
	{
		static constexpr int32 MaxBits = 15;
		int32 Counts[MaxBits + 1] = {0};
		int32 Symbols[288] = {0};

		bool Build(const uint8* Lengths, int32 NumSymbols, FString& OutError)
		{
			for (int32 i = 0; i <= MaxBits; ++i) Counts[i] = 0;
			for (int32 i = 0; i < NumSymbols; ++i)
			{
				const int32 L = Lengths[i];
				if (L < 0 || L > MaxBits) { OutError = TEXT("Huffman 码长非法"); return false; }
				++Counts[L];
			}
			Counts[0] = 0;
			int32 Offsets[MaxBits + 2];
			Offsets[0] = 0; Offsets[1] = 0;
			for (int32 i = 1; i <= MaxBits; ++i) Offsets[i + 1] = Offsets[i] + Counts[i];
			for (int32 i = 0; i < NumSymbols; ++i)
			{
				const int32 L = Lengths[i];
				if (L > 0) Symbols[Offsets[L]++] = i;
			}
			return true;
		}

		int32 Decode(FGwsGgbBitReader& Bits) const
		{
			// DEFLATE 的 Huffman 码按位反转后写入（LSB-first 字节流），
			// canonical 解码需按 MSB-first 累积：Code = (Code << 1) | nextBit。
			int32 Code = 0;
			int32 First = 0;
			int32 Index = 0;
			for (int32 L = 1; L <= MaxBits; ++L)
			{
				Code = (Code << 1) | static_cast<int32>(Bits.ReadBits(1));
				const int32 Count = Counts[L];
				if (Code - First < Count)
				{
					return Symbols[Index + (Code - First)];
				}
				Index += Count;
				First = (First + Count) << 1;
			}
			return -1;
		}
	};

	/* RFC1951 固定 Huffman 表与长度/距离表。 */
	const int32 GwsGgbLengthBase[29] = {
		3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
	const int32 GwsGgbLengthExtra[29] = {
		0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
	const int32 GwsGgbDistBase[30] = {
		1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,
		4097,6145,8193,12289,16385,24577 };
	const int32 GwsGgbDistExtra[30] = {
		0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };

	/** 从输入流构造 fixed Huffman 长度表。 */
	void GwsGgbBuildFixed(FGwsGgbHuffman& Lit, FGwsGgbHuffman& Dist, FString& Err)
	{
		uint8 LitLens[288];
		for (int32 i = 0; i <= 143; ++i) LitLens[i] = 8;
		for (int32 i = 144; i <= 255; ++i) LitLens[i] = 9;
		for (int32 i = 256; i <= 279; ++i) LitLens[i] = 7;
		for (int32 i = 280; i <= 287; ++i) LitLens[i] = 8;
		Lit.Build(LitLens, 288, Err);
		uint8 DistLens[30];
		for (int32 i = 0; i < 30; ++i) DistLens[i] = 5;
		Dist.Build(DistLens, 30, Err);
	}

	/** 解码 dynamic Huffman 的码长表。 */
	bool GwsGgbBuildDynamic(FGwsGgbHuffman& Lit, FGwsGgbHuffman& Dist,
		FGwsGgbBitReader& Bits, FString& Err)
	{
		const int32 HLit = static_cast<int32>(Bits.ReadBits(5)) + 257;
		const int32 HDist = static_cast<int32>(Bits.ReadBits(5)) + 1;
		const int32 HClen = static_cast<int32>(Bits.ReadBits(4)) + 4;
		static const int32 Order[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
		uint8 CLens[19] = {0};
		for (int32 i = 0; i < HClen; ++i) CLens[Order[i]] = static_cast<uint8>(Bits.ReadBits(3));
		FGwsGgbHuffman CodeLen;
		if (!CodeLen.Build(CLens, 19, Err)) return false;

		// 展开 (HLit+HDist) 个长度，含 16/17/18 重复码。
		TArray<uint8> Lengths;
		Lengths.Reserve(HLit + HDist);
		while (Lengths.Num() < HLit + HDist)
		{
			const int32 Sym = CodeLen.Decode(Bits);
			if (Sym < 0) { Err = TEXT("码长表解码失败"); return false; }
			if (Sym <= 15) Lengths.Add(static_cast<uint8>(Sym));
			else if (Sym == 16)
			{
				if (Lengths.IsEmpty()) { Err = TEXT("重复码 16 无前值"); return false; }
				const int32 Repeat = static_cast<int32>(Bits.ReadBits(2)) + 3;
				const uint8 Prev = Lengths.Last();
				for (int32 i = 0; i < Repeat; ++i) Lengths.Add(Prev);
			}
			else if (Sym == 17)
			{
				const int32 Repeat = static_cast<int32>(Bits.ReadBits(3)) + 3;
				for (int32 i = 0; i < Repeat; ++i) Lengths.Add(0);
			}
			else if (Sym == 18)
			{
				const int32 Repeat = static_cast<int32>(Bits.ReadBits(7)) + 11;
				for (int32 i = 0; i < Repeat; ++i) Lengths.Add(0);
			}
		}
		Lengths.SetNum(HLit + HDist);
		if (!Lit.Build(Lengths.GetData(), HLit, Err)) return false;
		if (!Dist.Build(Lengths.GetData() + HLit, HDist, Err)) return false;
		return true;
	}

	/** 复制长度/距离对（支持重叠，即 LZ77 back-reference）。 */
	bool GwsGgbCopyMatch(TArray<uint8>& Out, int32 Dist, int32 Length, FString& Err)
	{
		if (Dist <= 0 || Dist > Out.Num()) { Err = TEXT("LZ77 距离越界"); return false; }
		for (int32 i = 0; i < Length; ++i)
		{
			Out.Add(Out[Out.Num() - Dist]);
		}
		return true;
	}
}

bool GgbZipReader::InflateRaw(const TArray<uint8>& Compressed, TArray<uint8>& Out, FString& OutError)
{
	const uint8* Src = Compressed.GetData();
	const int32 SrcLen = Compressed.Num();
	Out.Reset();
{
	FGwsGgbBitReader Bits{Src, SrcLen, 0};
	bool bFinal = false;
	while (!bFinal)
	{
		bFinal = Bits.ReadBits(1) != 0;
		const int32 Type = static_cast<int32>(Bits.ReadBits(2));
		if (Type == 0)   // stored
		{
			Bits.AlignToByte();
			const int32 Len = static_cast<int32>(Bits.ReadBits(16));
			static_cast<void>(Bits.ReadBits(16));   // ~Len，不校验
			for (int32 i = 0; i < Len; ++i) Out.Add(static_cast<uint8>(Bits.ReadBits(8)));
			continue;
		}
		FGwsGgbHuffman Lit, Dist;
		if (Type == 1) GwsGgbBuildFixed(Lit, Dist, OutError);
		else if (Type == 2)
		{
			if (!GwsGgbBuildDynamic(Lit, Dist, Bits, OutError)) return false;
		}
		else { OutError = TEXT("非法 DEFLATE 块类型"); return false; }

		while (true)
		{
			const int32 Sym = Lit.Decode(Bits);
			if (Sym < 0) { OutError = TEXT("Huffman 符号解码失败"); return false; }
			if (Sym < 256)
			{
				Out.Add(static_cast<uint8>(Sym));
			}
			else if (Sym == 256)
			{
				break;   // end of block
			}
			else if (Sym <= 285)
			{
				const int32 Li = Sym - 257;
				int32 Length = GwsGgbLengthBase[Li] + static_cast<int32>(Bits.ReadBits(GwsGgbLengthExtra[Li]));
				const int32 DSym = Dist.Decode(Bits);
				if (DSym < 0 || DSym >= 30) { OutError = TEXT("距离符号非法"); return false; }
				const int32 Distance = GwsGgbDistBase[DSym] + static_cast<int32>(Bits.ReadBits(GwsGgbDistExtra[DSym]));
				if (!GwsGgbCopyMatch(Out, Distance, Length, OutError)) return false;
			}
			else
			{
				OutError = TEXT("非法字面量符号");
				return false;
			}
		}
	}
	}
	return true;
}
