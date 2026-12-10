// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "constellations.h"

namespace
{
	std::string JsonString(const std::string& Text, const std::string& Key)
	{
		const std::string Needle = "\"" + Key + "\"";
		const size_t Pos = Text.find(Needle);
		if (Pos == std::string::npos) return "";
		const size_t Colon = Text.find(':', Pos + Needle.size());
		if (Colon == std::string::npos) return "";
		const size_t Open = Text.find('"', Colon + 1);
		if (Open == std::string::npos) return "";
		const size_t Close = Text.find('"', Open + 1);
		if (Close == std::string::npos) return "";
		return Text.substr(Open + 1, Close - Open - 1);
	}

	double JsonNumber(const std::string& Text, const std::string& Key, double Fallback = 0.0)
	{
		const std::string Needle = "\"" + Key + "\"";
		const size_t Pos = Text.find(Needle);
		if (Pos == std::string::npos) return Fallback;
		const size_t Colon = Text.find(':', Pos + Needle.size());
		if (Colon == std::string::npos) return Fallback;
		size_t i = Colon + 1;
		while (i < Text.size() && std::isspace(static_cast<unsigned char>(Text[i]))) ++i;
		const size_t Start = i;
		while (i < Text.size() && (std::isdigit(static_cast<unsigned char>(Text[i]))
			|| Text[i] == '.' || Text[i] == '-' || Text[i] == '+')) ++i;
		if (Start == i) return Fallback;
		return std::stod(Text.substr(Start, i - Start));
	}

	std::string Lower(std::string S)
	{
		std::transform(S.begin(), S.end(), S.begin(), [](unsigned char C) { return std::tolower(C); });
		return S;
	}

	/** 提取下一个 {...} 对象片段。 */
	bool NextObject(const std::string& Text, size_t& Cursor, std::string& OutObj)
	{
		const size_t Start = Text.find('{', Cursor);
		if (Start == std::string::npos) return false;
		int Depth = 0;
		for (size_t i = Start; i < Text.size(); ++i)
		{
			if (Text[i] == '{') ++Depth;
			else if (Text[i] == '}')
			{
				if (--Depth == 0) { Cursor = i + 1; OutObj = Text.substr(Start, i - Start + 1); return true; }
			}
		}
		return false;
	}
}

Constellations::ESkyRegion Constellations::SkyRegionOf(double DecDeg)
{
	if (DecDeg > 30.0) return ESkyRegion::Northern;
	if (DecDeg < -30.0) return ESkyRegion::Southern;
	return ESkyRegion::Equatorial;
}

bool Constellations::FindByAbbr(const std::vector<FBrightStar>& Stars,
	const std::string& Abbr, FBrightStar& OutStar)
{
	const std::string Want = Lower(Abbr);
	for (const FBrightStar& S : Stars)
	{
		if (Lower(S.Abbr) == Want) { OutStar = S; return true; }
	}
	return false;
}

bool Constellations::FindByChineseName(const std::vector<FBrightStar>& Stars,
	const std::string& NameZh, FBrightStar& OutStar)
{
	for (const FBrightStar& S : Stars)
	{
		if (S.NameZh == NameZh) { OutStar = S; return true; }
	}
	return false;
}

std::vector<Constellations::FBrightStar> Constellations::FilterByRegion(
	const std::vector<FBrightStar>& Stars, ESkyRegion Region)
{
	std::vector<FBrightStar> Out;
	for (const FBrightStar& S : Stars)
	{
		if (SkyRegionOf(S.DecJ2000deg) == Region) Out.push_back(S);
	}
	return Out;
}

std::vector<Constellations::FBrightStar> Constellations::BrightestFirst(
	const std::vector<FBrightStar>& Stars, double MaxVmag)
{
	std::vector<FBrightStar> Out;
	for (const FBrightStar& S : Stars)
	{
		if (S.Vmag <= MaxVmag) Out.push_back(S);
	}
	std::sort(Out.begin(), Out.end(), [](const FBrightStar& A, const FBrightStar& B)
	{
		return A.Vmag < B.Vmag;
	});
	return Out;
}

void Constellations::GalacticCenter(double& OutRaH, double& OutDecDeg)
{
	OutRaH = 17.7611;
	OutDecDeg = -29.0081;   // Sgr A*, J2000
}

bool Constellations::ParseJson(const std::string& JsonText,
	std::vector<FBrightStar>& OutStars, std::string& OutError)
{
	OutStars.clear();
	const size_t ArrPos = JsonText.find("\"constellations\"");
	if (ArrPos == std::string::npos)
	{
		OutError = "no constellations array";
		return false;
	}
	size_t Cursor = ArrPos;
	std::string Obj;
	while (NextObject(JsonText, Cursor, Obj))
	{
		FBrightStar S;
		S.Abbr = JsonString(Obj, "abbr");
		S.NameZh = JsonString(Obj, "nameZh");
		S.NameLatin = JsonString(Obj, "nameLatin");
		S.StarName = JsonString(Obj, "brightestStar");
		S.RaJ2000h = JsonNumber(Obj, "raJ2000h");
		S.DecJ2000deg = JsonNumber(Obj, "decJ2000deg");
		S.Vmag = JsonNumber(Obj, "vMag");
		if (!S.Abbr.empty()) OutStars.push_back(S);
	}
	if (OutStars.empty())
	{
		OutError = "no valid constellation entries";
		return false;
	}
	OutError.clear();
	return true;
}
