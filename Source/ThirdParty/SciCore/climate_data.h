// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core_types.h"

/**
 * 气候数据查询核心（纯 std，零 UE 依赖，需求 8.A.5-8.A.8）。
 * 数据：Content/geo/climate/{koppen-zones,ocean-currents,monsoon-config}.json
 * 全部为公开分类/教科书数据的定性配置，非测量级数据。
 */
namespace ClimateData
{
    struct FKoppenZone { std::string Code, Name, Criteria, Regions; };
    struct FOceanCurrent { std::string Name, Type, Path, Effect; };
    struct FMonsoon { std::string Region, Summer, Winter, Effect; };

    /** 由纬度+年均温+年降水粗判柯本带（教学近似；返回代码如 "Cfa"/"ET"）。 */
    std::string GuessKoppenCode(double LatDeg, double AnnualMeanTempC, double AnnualRainMm);

    /** 查柯本带详情；未找到返回 false。 */
    bool FindZone(const std::vector<FKoppenZone>& Zones, const std::string& Code, FKoppenZone& OutZone);

    /** 寒流/暖流过滤。 */
    std::vector<FOceanCurrent> CurrentsByType(const std::vector<FOceanCurrent>& Currents, const std::string& Type);

    /** 按区域名查季风（子串匹配）。 */
    bool FindMonsoon(const std::vector<FMonsoon>& Monsoons, const std::string& Region, FMonsoon& OutMonsoon);

    bool ParseKoppen(const std::string& Json, std::vector<FKoppenZone>& Out, std::string& Err);
    bool ParseCurrents(const std::string& Json, std::vector<FOceanCurrent>& Out, std::string& Err);
    bool ParseMonsoons(const std::string& Json, std::vector<FMonsoon>& Out, std::string& Err);
}
