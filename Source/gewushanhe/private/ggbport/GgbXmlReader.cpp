// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
// GGB format compatibility: open format only; original C++ work, no GeoGebra
// source code or assets copied. Format facts referenced from the EUPL-1.2
// upstream project (geogebra.org); see NOTICE.md.

#include "ggbport/GgbXmlReader.h"

using namespace GgbXmlReader;

using namespace GgbPort;

namespace
{
	/** 找标签（大小写敏感），返回起始位置；未找到 INDEX_NONE。 */
	int32 GwsGgbFindTag(const FString& Text, const TCHAR* Tag, int32 From)
	{
		const FString Open = FString::Printf(TEXT("<%s"), Tag);
		return Text.Find(Open, ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
	}

	/** 找自闭合/开标签的结束 '>'，返回其后位置；未找到 INDEX_NONE。 */
	int32 GwsGgbTagEnd(const FString& Text, int32 TagStart)
	{
		if (TagStart == INDEX_NONE) return INDEX_NONE;
		const int32 Gt = Text.Find(FString(TEXT(">")), ESearchCase::CaseSensitive, ESearchDir::FromStart, TagStart);
		return Gt == INDEX_NONE ? INDEX_NONE : Gt + 1;
	}

	/** 截取开标签文本（不含 '<' '>'）。 */
	FString GwsGgbOpenTagText(const FString& Text, int32 TagStart)
	{
		const int32 End = GwsGgbTagEnd(Text, TagStart);
		if (TagStart == INDEX_NONE || End == INDEX_NONE) return FString();
		return Text.Mid(TagStart + 1, (End - 1) - (TagStart + 1));
	}
}

FString GgbXmlReader::ExtractAttribute(const FString& TagText, const FString& AttrName)
{
	// 形如 type="point" / label="A" / x="1"；支持单双引号。
	const FString Needle = AttrName + TEXT("=");
	const int32 Pos = TagText.Find(Needle, ESearchCase::CaseSensitive);
	if (Pos == INDEX_NONE) return FString();
	const int32 Eq = Pos + Needle.Len();
	if (Eq >= TagText.Len()) return FString();
	const TCHAR Quote = TagText[Eq];
	if (Quote != TCHAR('"') && Quote != TCHAR('\'')) return FString();
	const int32 Start = Eq + 1;
	const int32 End = TagText.Find(FString::Chr(Quote), ESearchCase::CaseSensitive, ESearchDir::FromStart, Start);
	if (End == INDEX_NONE) return FString();
	return TagText.Mid(Start, End - Start);
}

GgbXmlReader::FGgbReadResult GgbXmlReader::ParseGeogebraXml(const FString& XmlText)
{
	FGgbReadResult R;
	if (XmlText.IsEmpty())
	{
		R.Error = TEXT("geogebra.xml 为空");
		return R;
	}

	int32 SearchFrom = 0;
	while (true)
	{
		const int32 Start = GwsGgbFindTag(XmlText, TEXT("element"), SearchFrom);
		if (Start == INDEX_NONE) break;
		const int32 OpenEnd = GwsGgbTagEnd(XmlText, Start);
		if (OpenEnd == INDEX_NONE) { R.Error = TEXT("element 标签未闭合"); return R; }

		const FString OpenTag = GwsGgbOpenTagText(XmlText, Start);
		const FString Type = ExtractAttribute(OpenTag, TEXT("type"));
		const FString Label = ExtractAttribute(OpenTag, TEXT("label"));

		// 闭合标签与块尾
		const FString CloseTag = TEXT("</element>");
		const int32 Close = XmlText.Find(CloseTag, ESearchCase::CaseSensitive, ESearchDir::FromStart, OpenEnd);
		const int32 BodyEnd = (Close == INDEX_NONE) ? OpenEnd : Close;

		FGgbGeoElement E = GgbPort::MakeElement(Label, Type);
		// 从 <coords x=".." y=".." z=".."/> 取坐标（右手系，Z 可为 0）。
		const int32 CoordsStart = GwsGgbFindTag(XmlText, TEXT("coords"), OpenEnd);
		if (CoordsStart != INDEX_NONE && CoordsStart < BodyEnd)
		{
			const FString CoordsTag = GwsGgbOpenTagText(XmlText, CoordsStart);
			const double X = FCString::Atod(*ExtractAttribute(CoordsTag, TEXT("x")));
			const double Y = FCString::Atod(*ExtractAttribute(CoordsTag, TEXT("y")));
			const double Z = FCString::Atod(*ExtractAttribute(CoordsTag, TEXT("z")));
			E.Position = FVector(X, Y, Z);
			E.DefinitionA = E.Position;
		}
		if (!Label.IsEmpty() && !Type.IsEmpty())
		{
			if (R.Construction.AddElement(E) != INDEX_NONE) ++R.ElementCount;
			else if (!R.Construction.GetError().IsEmpty()) { R.Error = R.Construction.GetError(); return R; }
		}

		SearchFrom = (Close == INDEX_NONE) ? OpenEnd : Close + CloseTag.Len();
	}

	// command 计数（语义留待后续阶段；本阶段只识别存在与名称）。
	SearchFrom = 0;
	while (true)
	{
		const int32 Start = GwsGgbFindTag(XmlText, TEXT("command"), SearchFrom);
		if (Start == INDEX_NONE) break;
		const FString Tag = GwsGgbOpenTagText(XmlText, Start);
		if (!ExtractAttribute(Tag, TEXT("name")).IsEmpty()) ++R.CommandCount;
		const int32 OpenEnd = GwsGgbTagEnd(XmlText, Start);
		SearchFrom = OpenEnd == INDEX_NONE ? Start + 1 : OpenEnd;
	}

	R.bValid = R.ElementCount > 0;
	if (R.ElementCount == 0 && R.Error.IsEmpty())
	{
		R.Error = TEXT("未找到任何 <element>；可能不是 geogebra.xml 或使用了不支持的命名空间");
	}
	return R;
}

FString GgbXmlReader::SolverVersion()
{
	return TEXT("GgbXmlReader 1.0 (geogebra.xml element/coords/command subset; format compatibility only)");
}
