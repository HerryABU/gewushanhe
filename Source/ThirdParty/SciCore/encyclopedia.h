// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core_types.h"

/**
 * 动物科普条目核心（纯 std，零 UE 依赖，验收10）。
 * 数据 Content/main/card/encyclopedia.json：真实分布地 + 柯本带 + 实验联动引用。
 * 数据驱动可扩展，不写死在场景；内容需审核（数据记 reviewed 字段）。
 */
namespace Encyclopedia
{
    struct FEntry
    {
        std::string Id, NameZh, LatinName;
        std::string Distribution;              // 真实分布地
        std::vector<std::string> KoppenZones;  // 关联柯本带代码
        std::vector<std::string> ExperimentRefs; // 实验联动引用（如 PHY-THERMO）
        std::string Fact;                      // 科普讲解
        bool bReviewed = false;                // 审核标记
    };

    bool FindEntry(const std::vector<FEntry>& Entries, const std::string& Id, FEntry& Out);
    std::vector<FEntry> ByKoppen(const std::vector<FEntry>& Entries, const std::string& ZoneCode);
    std::vector<FEntry> ByExperiment(const std::vector<FEntry>& Entries, const std::string& ExperimentId);
    /** 校验：条目必须有分布地/柯本带且已审核。 */
    bool ValidateEntry(const FEntry& E, std::string& Err);
    bool ParseJson(const std::string& Json, std::vector<FEntry>& Out, std::string& Err);
}
