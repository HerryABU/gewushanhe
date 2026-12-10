// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwscalendar.h"
#include "core/gwsastronomyprecision.h"

namespace
{
	constexpr double GwsCalSynodicMonth = 29.530588853;   // 朔望月（日）
	constexpr double GwsCalRefNewMoon = 2451550.09765;    // 2000-01-06 18:14 UT 新月（J2000 基准）

	/** 月亮黄经（Meeus 主要摄动项，精度约几角分，足够定朔到小时级）。 */
	double GwsCalMoonLongitude(double JD)
	{
		const double T = (JD - 2451545.0) / 36525.0;
		const double Deg = 180.0 / 3.14159265358979323846;
		const double Rad = 1.0 / Deg;
		const double L = 218.3164477 + 481267.88123421 * T - 0.0015786 * T * T + 0.00000054 * T * T * T;
		const double D = 297.8501921 + 445267.1114034 * T - 0.0018819 * T * T;
		const double M = 357.5291092 + 35999.0502909 * T - 0.0001536 * T * T;
		const double Mp = 134.9633964 + 477198.8675055 * T + 0.0087414 * T * T;
		const double F = 93.2720950 + 483202.0175233 * T - 0.0036539 * T * T;
		// E 章动项影响很小省略；主要摄动（角秒）。
		const double DL = 6.289 * FMath::Sin(Mp * Rad)
			+ 1.274 * FMath::Sin((2.0 * D - Mp) * Rad)
			+ 0.658 * FMath::Sin(2.0 * D * Rad)
			+ 0.214 * FMath::Sin(2.0 * Mp * Rad)
			- 0.186 * FMath::Sin(M * Rad)
			- 0.114 * FMath::Sin(2.0 * F * Rad);
		return FMath::Fmod(L + DL / 3600.0, 360.0);
	}

	/** 日月黄经差（太阳黄经 - 月亮黄经，归一化到 -180..180）。 */
	double GwsCalSunMoonLongitudeDiff(double JD)
	{
		const double SunLon = GwsAstroPrecision::SolarEclipticLongitudeDeg(JD);
		double Diff = SunLon - GwsCalMoonLongitude(JD);
		while (Diff > 180.0) Diff -= 360.0;
		while (Diff < -180.0) Diff += 360.0;
		return Diff;
	}

	/** 传统七十二候名（每节气三候）。 */
	const TCHAR* GwsCalPentadNames[72] = {
		/* 立春 */ TEXT("东风解冻"), TEXT("蛰虫始振"), TEXT("鱼陟负冰"),
		/* 雨水 */ TEXT("獭祭鱼"), TEXT("候雁北"), TEXT("草木萌动"),
		/* 惊蛰 */ TEXT("桃始华"), TEXT("仓庚鸣"), TEXT("鹰化为鸠"),
		/* 春分 */ TEXT("玄鸟至"), TEXT("雷乃发声"), TEXT("始电"),
		/* 清明 */ TEXT("桐始华"), TEXT("田鼠化为鴽"), TEXT("虹始见"),
		/* 谷雨 */ TEXT("萍始生"), TEXT("鸣鸠拂其羽"), TEXT("戴胜降于桑"),
		/* 立夏 */ TEXT("蝼蝈鸣"), TEXT("蚯蚓出"), TEXT("王瓜生"),
		/* 小满 */ TEXT("苦菜秀"), TEXT("靡草死"), TEXT("麦秋至"),
		/* 芒种 */ TEXT("螳螂生"), TEXT("鵙始鸣"), TEXT("反舌无声"),
		/* 夏至 */ TEXT("鹿角解"), TEXT("蜩始鸣"), TEXT("半夏生"),
		/* 小暑 */ TEXT("温风至"), TEXT("蟋蟀居宇"), TEXT("鹰始鸷"),
		/* 大暑 */ TEXT("腐草为萤"), TEXT("土润溽暑"), TEXT("大雨时行"),
		/* 立秋 */ TEXT("凉风至"), TEXT("白露降"), TEXT("寒蝉鸣"),
		/* 处暑 */ TEXT("鹰乃祭鸟"), TEXT("天地始肃"), TEXT("禾乃登"),
		/* 白露 */ TEXT("鸿雁来"), TEXT("玄鸟归"), TEXT("群鸟养羞"),
		/* 秋分 */ TEXT("雷始收声"), TEXT("蛰虫坯户"), TEXT("水始涸"),
		/* 寒露 */ TEXT("鸿雁来宾"), TEXT("雀入大水为蛤"), TEXT("菊有黄华"),
		/* 霜降 */ TEXT("豺乃祭兽"), TEXT("草木黄落"), TEXT("蛰虫咸俯"),
		/* 立冬 */ TEXT("水始冰"), TEXT("地始冻"), TEXT("雉入大水为蜃"),
		/* 小雪 */ TEXT("虹藏不见"), TEXT("天气上升地气下降"), TEXT("闭塞而成冬"),
		/* 大雪 */ TEXT("鹖鴠不鸣"), TEXT("虎始交"), TEXT("荔挺出"),
		/* 冬至 */ TEXT("蚯蚓结"), TEXT("麋角解"), TEXT("水泉动"),
		/* 小寒 */ TEXT("雁北乡"), TEXT("鹊始巢"), TEXT("雉始雊"),
		/* 大寒 */ TEXT("鸡始乳"), TEXT("征鸟厉疾"), TEXT("水泽腹坚")
	};
}

FString GwsCalendar::FLunarDate::ToString() const
{
	const TCHAR* MonthName = bLeapMonth ? TEXT("闰") : TEXT("");
	return FString::Printf(TEXT("%d年%s%d月%d日"), Year, MonthName, Month, Day);
}

double GwsCalendar::NextNewMoon(double AfterJulianDay)
{
	// 以基准新月估算序号，再对"日月黄经差=0"做牛顿迭代。
	const double K = FMath::Floor((AfterJulianDay - GwsCalRefNewMoon) / GwsCalSynodicMonth);
	double JD = GwsCalRefNewMoon + (K + 1.0) * GwsCalSynodicMonth;
	for (int32 i = 0; i < 8; ++i)
	{
		const double Diff = GwsCalSunMoonLongitudeDiff(JD);
		// 月亮相对太阳每日约 12.19°，差分步长小。
		JD += Diff / 12.19;
		if (FMath::Abs(Diff) < 1e-6) break;
	}
	return JD;
}

int32 GwsCalendar::LeapMonthOfYear(int32 LunarYear)
{
	// 简化判定：取该年春节附近的两个冬至，数中间朔望月个数。
	// 若 13 个月则置闰；找第一个不含中气的月。
	// 教学用途，权威历法以紫金山天文台为准。
	const double WinterSolsticeA = GwsAstroPrecision::SolarTermJulianDay(LunarYear - 1, 18); // 冬至 idx=18
	const double WinterSolsticeB = GwsAstroPrecision::SolarTermJulianDay(LunarYear, 18);
	if (WinterSolsticeB <= WinterSolsticeA) return 0;

	TArray<double> NewMoons;
	double NM = WinterSolsticeA;
	while (NM < WinterSolsticeB)
	{
		NM = NextNewMoon(NM - 0.01);
		if (NM < WinterSolsticeB) NewMoons.Add(NM);
	}
	// 冬至月（农历十一月）到下一冬至月之间 13 个朔望月 -> 置闰。
	if (NewMoons.Num() < 13) return 0;

	// 中气：太阳黄经为 30° 的倍数（含冬至 270°）。检查每月是否含中气。
	auto HasMidTerm = [&](double MonthStart, double MonthEnd) -> bool
	{
		for (int32 k = 0; k < 12; ++k)
		{
			const double Target = 30.0 * k;
			const double Approx = WinterSolsticeA + (Target - 270.0) / 360.0 * 365.2422;
			for (double JD = Approx - 20.0; JD <= Approx + 20.0; JD += 1.0)
			{
				if (JD <= MonthStart || JD > MonthEnd) continue;
				double Lon = GwsAstroPrecision::SolarEclipticLongitudeDeg(JD);
				while (Lon < Target - 180.0) Lon += 360.0;
				while (Lon > Target + 180.0) Lon -= 360.0;
				if (FMath::Abs(Lon - Target) < 0.5) return true;
			}
		}
		return false;
	};
	for (int32 i = 1; i < NewMoons.Num() - 1; ++i)
	{
		if (!HasMidTerm(NewMoons[i - 1], NewMoons[i]))
		{
			// 返回该无中气月在冬至后的序号（1..12 简化）。
			return i;
		}
	}
	return 0;
}

GwsCalendar::FLunarDate GwsCalendar::JulianDayToLunar(double JD)
{
	FLunarDate Result;
	const int32 LunarYear = FMath::Floor((JD - 2451545.0) / 365.2422) + 2000;
	const int32 Leap = LeapMonthOfYear(LunarYear);

	// 找不超过 JD 的最近合朔，作为本月初一。
	double MonthStart = NextNewMoon(JD - GwsCalSynodicMonth - 1.0);
	while (MonthStart > JD) MonthStart = NextNewMoon(MonthStart - GwsCalSynodicMonth - 0.01);
	Result.Day = FMath::Max(1, static_cast<int32>(FMath::Floor(JD - MonthStart)) + 1);

	// 月份：从该年冬至月（十一月）推算，考虑闰月。
	const double WinterSolstice = GwsAstroPrecision::SolarTermJulianDay(LunarYear - 1, 18);
	int32 MonthsSinceWinter = 0;
	double Probe = WinterSolstice;
	while (Probe < MonthStart && MonthsSinceWinter < 15)
	{
		Probe = NextNewMoon(Probe - 0.01);
		++MonthsSinceWinter;
	}
	int32 Month = ((11 - 1 + MonthsSinceWinter) % 12) + 1;
	if (Leap > 0 && MonthsSinceWinter >= Leap)
	{
		// 简化：闰月 insertion 后月份序号后移。
		if (MonthsSinceWinter == Leap)
		{
			Result.bLeapMonth = true;
			Month = Leap;
		}
		else
		{
			Month = ((11 - 1 + MonthsSinceWinter - 1) % 12) + 1;
		}
	}
	Result.Year = LunarYear;
	Result.Month = Month;
	return Result;
}

int32 GwsCalendar::PentadIndex(double JD)
{
	// 每节气三候，节气 0=立春（黄经315°）。以立春为锚。
	const double SpringStart = GwsAstroPrecision::SolarTermJulianDay(FMath::Floor((JD - 2451545.0) / 365.2422) + 2000, 21);
	if (JD < SpringStart) return 71;
	const double Days = JD - SpringStart;
	return FMath::Clamp(static_cast<int32>(FMath::Floor(Days / 5.0)), 0, 71);
}

FString GwsCalendar::PentadName(int32 Index)
{
	const int32 I = ((Index % 72) + 72) % 72;
	return FString(GwsCalPentadNames[I]);
}

TArray<GwsCalendar::FPentad> GwsCalendar::MakePentads(int32 Year)
{
	TArray<FPentad> Out;
	const double SpringStart = GwsAstroPrecision::SolarTermJulianDay(Year, 21); // 立春
	for (int32 i = 0; i < 72; ++i)
	{
		FPentad P;
		P.Index = i;
		P.SolarTermIndex = (21 + i / 3) % 24;
		P.SubIndex = i % 3;
		P.Name = PentadName(i);
		P.StartJulianDay = SpringStart + i * 5.0;
		P.EndJulianDay = P.StartJulianDay + 5.0;
		Out.Add(P);
	}
	return Out;
}
