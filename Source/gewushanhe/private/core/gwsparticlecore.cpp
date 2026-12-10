// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsparticlecore.h"

namespace
{
	bool GwsParticleIsSmoke(GwsParticleCore::EParticleKind Kind)
	{
		return Kind == GwsParticleCore::EParticleKind::AreaSmoke
			|| Kind == GwsParticleCore::EParticleKind::FullBodySmoke;
	}

	/** 轻量 JSON 字段读取（纯 C++，不依赖 UE Json 设施）。 */
	FString GwsParticleJsonString(const FString& Json, const TCHAR* Key)
	{
		const FString Needle = FString::Printf(TEXT("\"%s\""), Key);
		const int32 Pos = Json.Find(Needle, ESearchCase::CaseSensitive);
		if (Pos == INDEX_NONE) return FString();
		const int32 Colon = Json.Find(FString(TEXT(":")), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos + Needle.Len());
		if (Colon == INDEX_NONE) return FString();
		const int32 Open = Json.Find(FString(TEXT("\"")), ESearchCase::CaseSensitive, ESearchDir::FromStart, Colon + 1);
		if (Open == INDEX_NONE) return FString();
		const int32 Close = Json.Find(FString(TEXT("\"")), ESearchCase::CaseSensitive, ESearchDir::FromStart, Open + 1);
		if (Close == INDEX_NONE) return FString();
		return Json.Mid(Open + 1, Close - Open - 1);
	}

	double GwsParticleJsonNumber(const FString& Json, const TCHAR* Key, double Fallback)
	{
		const FString Needle = FString::Printf(TEXT("\"%s\""), Key);
		const int32 Pos = Json.Find(Needle, ESearchCase::CaseSensitive);
		if (Pos == INDEX_NONE) return Fallback;
		const int32 Colon = Json.Find(FString(TEXT(":")), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos + Needle.Len());
		if (Colon == INDEX_NONE) return Fallback;
		int32 i = Colon + 1;
		while (i < Json.Len() && FChar::IsWhitespace(Json[i])) ++i;
		int32 Start = i;
		while (i < Json.Len() && (FChar::IsDigit(Json[i]) || Json[i] == TCHAR('.') || Json[i] == TCHAR('-'))) ++i;
		if (Start == i) return Fallback;
		return FCString::Atod(*Json.Mid(Start, i - Start));
	}
}

GwsParticleCore::FGwsCoverageResult GwsParticleCore::CheckCoverage(
	const FGwsParticleConfig& Config, const FGwsTriggerContext& Context)
{
	FGwsCoverageResult R;
	// 光线类不涉及部位覆盖。
	if (!GwsParticleIsSmoke(Config.Kind))
	{
		R.bValid = true;
		return R;
	}

	// 配置覆盖的部位名集合（触碰点单独列出不能替代变化部位）。
	TSet<FString> Covered;
	for (const FGwsPartBinding& B : Config.Bindings)
	{
		Covered.Add(B.PartName);
	}

	for (const FString& Changed : Context.ChangedParts)
	{
		if (!Covered.Contains(Changed))
		{
			R.UncoveredParts.Add(Changed);   // 硬性失败：变化部位没有烟雾
			continue;
		}
		// 持续时间必须 >= 该部位过渡时间。
		for (const FGwsPartBinding& B : Config.Bindings)
		{
			if (B.PartName != Changed) continue;
			if (Config.DurationSeconds + 1e-9 < B.TransitionSeconds)
			{
				R.ShortDurationParts.Add(Changed);
			}
			break;
		}
	}

	R.bValid = R.UncoveredParts.IsEmpty() && R.ShortDurationParts.IsEmpty();
	return R;
}

bool GwsParticleCore::CanTrigger(const FGwsParticleConfig& Config,
	const FGwsTriggerContext& Context, int32 CurrentConcurrent)
{
	if (GwsParticleIsSmoke(Config.Kind))
	{
		const FGwsCoverageResult Coverage = CheckCoverage(Config, Context);
		if (!Coverage.bValid)
		{
			return false;   // 宁可不放，也不出"只触碰点冒烟、变化部位无烟"
		}
	}
	const int32 Cap = FMath::Min(Config.MaxConcurrent, ScalabilityCap(Context.ScalabilityLevel));
	return CurrentConcurrent < Cap;
}

int32 GwsParticleCore::ScalabilityCap(int32 Level)
{
	static const int32 Caps[4] = { 8, 16, 32, 64 };
	return Caps[FMath::Clamp(Level, 0, 3)];
}

FString GwsParticleCore::KindTag(EParticleKind Kind)
{
	switch (Kind)
	{
	case EParticleKind::AreaSmoke:        return TEXT("smoke-area");
	case EParticleKind::FullBodySmoke:    return TEXT("smoke-fullbody");
	case EParticleKind::RingLight:        return TEXT("light-ring");
	case EParticleKind::VerticalLineLight:return TEXT("light-vertical");
	default:                              return TEXT("unknown");
	}
}

GwsParticleCore::EParticleKind GwsParticleCore::KindFromTag(const FString& Tag)
{
	if (Tag == TEXT("smoke-area"))     return EParticleKind::AreaSmoke;
	if (Tag == TEXT("smoke-fullbody")) return EParticleKind::FullBodySmoke;
	if (Tag == TEXT("light-ring"))     return EParticleKind::RingLight;
	if (Tag == TEXT("light-vertical")) return EParticleKind::VerticalLineLight;
	return EParticleKind::AreaSmoke;
}

bool GwsParticleCore::ParseConfig(const FString& JsonText, FGwsParticleConfig& OutConfig, FString& OutError)
{
	if (JsonText.IsEmpty())
	{
		OutError = TEXT("粒子配置为空");
		return false;
	}
	OutConfig.ConfigId = GwsParticleJsonString(JsonText, TEXT("config_id"));
	const FString KindTagText = GwsParticleJsonString(JsonText, TEXT("kind"));
	if (OutConfig.ConfigId.IsEmpty() || KindTagText.IsEmpty())
	{
		OutError = TEXT("config_id 与 kind 必填");
		return false;
	}
	OutConfig.Kind = KindFromTag(KindTagText);
	OutConfig.NiagaraAssetTag = GwsParticleJsonString(JsonText, TEXT("niagara_tag"));
	OutConfig.DurationSeconds = GwsParticleJsonNumber(JsonText, TEXT("duration_seconds"), 0.0);
	OutConfig.MaxConcurrent = static_cast<int32>(GwsParticleJsonNumber(JsonText, TEXT("max_concurrent"), 8));

	// 部位绑定：从 "part_bindings" 数组中解析每个 {part, mode, target, transition_seconds}。
	const FString BindingsKey = TEXT("\"part_bindings\"");
	const int32 ArrPos = JsonText.Find(BindingsKey, ESearchCase::CaseSensitive);
	if (ArrPos != INDEX_NONE)
	{
		int32 Cursor = ArrPos + BindingsKey.Len();
		while (true)
		{
			const int32 ObjStart = JsonText.Find(FString(TEXT("{")), ESearchCase::CaseSensitive, ESearchDir::FromStart, Cursor);
			if (ObjStart == INDEX_NONE) break;
			const int32 ObjEnd = JsonText.Find(FString(TEXT("}")), ESearchCase::CaseSensitive, ESearchDir::FromStart, ObjStart + 1);
			if (ObjEnd == INDEX_NONE) break;
			const FString Obj = JsonText.Mid(ObjStart, ObjEnd - ObjStart + 1);
			FGwsPartBinding B;
			B.PartName = GwsParticleJsonString(Obj, TEXT("part"));
			B.Target = GwsParticleJsonString(Obj, TEXT("target"));
			B.TransitionSeconds = GwsParticleJsonNumber(Obj, TEXT("transition_seconds"), 0.0);
			const FString Mode = GwsParticleJsonString(Obj, TEXT("mode"));
			if (Mode == TEXT("bone_node")) B.Mode = EBindMode::BoneNode;
			else if (Mode == TEXT("skel_section")) B.Mode = EBindMode::SkeletalMeshSection;
			else if (Mode == TEXT("material_region")) B.Mode = EBindMode::MaterialRegion;
			else B.Mode = EBindMode::ConfiguredPartList;
			if (!B.PartName.IsEmpty()) OutConfig.Bindings.Add(B);
			Cursor = ObjEnd + 1;
		}
	}
	OutError.Empty();
	return true;
}
