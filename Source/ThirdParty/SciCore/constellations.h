// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "core_types.h"

/**
 * 星座亮星表查询核心（纯 std，零 UE 依赖，需求 8.A.2.1）。
 * 数据源 Content/geo/astronomy/constellations.json（IAU 88 星座 + J2000 亮星）。
 * 支持按 IAU 缩写/中文名/最亮星查、按天区（赤纬带）过滤、银心方向。
 *
 * 全部 J2000 赤道坐标（RA 小时，Dec 度）；确定性、可独立编译。
 */
namespace Constellations
{
	/** 一颗星座亮星。 */
	struct FBrightStar
	{
		std::string Abbr;        // IAU 三字母缩写
		std::string NameZh;      // 中文名
		std::string NameLatin;   // 拉丁名
		std::string StarName;    // 最亮星名
		double RaJ2000h = 0.0;   // 赤经（小时 0..24）
		double DecJ2000deg = 0.0;// 赤纬（度 -90..90）
		double Vmag = 0.0;       // 视星等
	};

	/** 天区（北半球/赤道/南半球）。 */
	enum class ESkyRegion : uint8_t { Northern, Equatorial, Southern };

	/** 赤纬 -> 天区。 */
	ESkyRegion SkyRegionOf(double DecDeg);

	/** 按 IAU 缩写查（大小写不敏感）；未找到返回 false。 */
	bool FindByAbbr(const std::vector<FBrightStar>& Stars, const std::string& Abbr, FBrightStar& OutStar);

	/** 按中文名查；未找到 false。 */
	bool FindByChineseName(const std::vector<FBrightStar>& Stars, const std::string& NameZh, FBrightStar& OutStar);

	/** 按天区过滤，返回子集。 */
	std::vector<FBrightStar> FilterByRegion(const std::vector<FBrightStar>& Stars, ESkyRegion Region);

	/** 视星等 <= 阈值的最亮星（按 Vmag 升序），用于"观星"科普。 */
	std::vector<FBrightStar> BrightestFirst(const std::vector<FBrightStar>& Stars, double MaxVmag);

	/** 银心方向（J2000）：Sgr A*，赤经/赤纬。 */
	void GalacticCenter(double& OutRaH, double& OutDecDeg);

	/**
	 * 轻量解析 constellations.json 的 constellations 数组（纯 std，无 JSON 库）。
	 * 只需字段 abbr/nameZh/nameLatin/brightestStar/raJ2000h/decJ2000deg/vMag。
	 */
	bool ParseJson(const std::string& JsonText, std::vector<FBrightStar>& OutStars, std::string& OutError);
}
