// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * 中国农历 + 72 候纯核心（需求 8.A.3）：节气/朔望/闰月/七十二候。
 * 零 UE 框架依赖，复用 GwsAstroPrecision 的节气与太阳黄经（同为纯 core）。
 *
 * 农历规则（中国标准 GB/T 31738 简化天文算法）：
 *   - 朔望月以“合朔”（日月黄经相等）为初一；
 *   - 冬至所在月为农历十一月；
 *   - 两个冬至间若含 13 个朔望月，则置闰：第一个不含“中气”的月为闰月。
 * 72 候：每节气分三候（初候/二候/三候），约 5 日一候，全年 72 候。
 *
 * 精度：节气 <0.01 日；合朔约分钟级（Meeus 截断级数）。适合教学/叙事，
 *      非国家授时中心权威历书。只写代码不启动。
 */
namespace GwsCalendar
{
	/** 农历日期。 */
	struct FLunarDate
	{
		int32 Year = 0;          // 农历年（以春节年计）
		int32 Month = 0;         // 1..12
		bool bLeapMonth = false; // 是否闰月
		int32 Day = 0;           // 1..30
		FString ToString() const;
	};

	/** 候（72候之一）。 */
	struct FPentad
	{
		int32 Index = 0;                  // 0..71
		int32 SolarTermIndex = 0;         // 所属节气 0..23
		int32 SubIndex = 0;               // 0=初候 1=二候 2=三候
		FString Name;                     // 如 "东风解冻"
		double StartJulianDay = 0.0;
		double EndJulianDay = 0.0;
	};

	/** 合朔（新月）的儒略日：从给定 JD 起下一个朔。 */
	GEWUSHANHE_API double NextNewMoon(double AfterJulianDay);

	/** 公历 JD -> 农历日期。 */
	GEWUSHANHE_API FLunarDate JulianDayToLunar(double JulianDay);

	/** 农历年是否有闰月；有则返回闰月月份（1..12），否则 0。 */
	GEWUSHANHE_API int32 LeapMonthOfYear(int32 LunarYear);

	/** 由 JD 求所属候（0..71）。 */
	GEWUSHANHE_API int32 PentadIndex(double JulianDay);

	/** 候名（72候按顺序）；Index 0..71。 */
	GEWUSHANHE_API FString PentadName(int32 Index);

	/** 构造完整 72 候（指定公历年）。 */
	GEWUSHANHE_API TArray<FPentad> MakePentads(int32 Year);
}
