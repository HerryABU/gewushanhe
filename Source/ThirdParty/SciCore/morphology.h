// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "core_types.h"

/**
 * 动物形态差异配置核心（纯 std，零 UE 依赖，验收5）。
 * MB = 介于 NO(不变) 与 AS(全变) 之间：部分全变、部分保留，默认可见。
 * 硬性要求（需求 7.1/202行）：必须在 Skeletal Mesh / Material / Skeleton /
 * SkeletonMask(骨骼蒙版) 层面可配置，**不允许仅用 UI 文案伪装**。
 * 编码与表现解耦：配置按 card_id + code 绑定，不硬编码在动物逻辑里。
 */
namespace Morphology
{
    enum class ECardCode : uint8_t { NI, NO, AS, MB };

    /** 一个部位的实际变更规格（至少一项实体资源变更才算真变化）。 */
    struct FPartChange
    {
        std::string PartName;                 // head/arm.L/back/tail...
        bool bSkeletalMeshSwapped = false;    // 换骨骼网格
        std::string TargetMeshTag;            // SM/SK 标签
        bool bMaterialSwapped = false;        // 换材质
        std::string TargetMaterialTag;
        bool bSkeletonRemapped = false;       // 换骨架
        std::string TargetSkeletonTag;
        bool bBoneMasked = false;             // 骨骼蒙版
        std::string BoneMaskTag;
        bool bVisible = true;                 // 默认可见
    };

    /** 一张卡的形态配置。 */
    struct FMorphConfig
    {
        std::string CardId;
        ECardCode Code = ECardCode::NI;
        std::vector<FPartChange> Parts;
    };

    /** 该部位是否发生了"真实"形态变更（实体资产层面）。 */
    bool HasRealChange(const FPartChange& Part);

    /** 统计实际变更部位数 / 总部位数。 */
    void CountChanges(const FMorphConfig& Config, int32_t& OutChanged, int32_t& OutTotal);

    /** MB 校验：必须存在至少一处真实变更，且至少一处保留（部分全变、部分保留）。 */
    bool ValidateMb(const FMorphConfig& Config, std::string& OutError);

    /** 代码->slug。 */
    std::string CodeSlug(ECardCode Code);
    ECardCode CodeFromSlug(const std::string& Slug);

    bool ParseConfig(const std::string& JsonText, FMorphConfig& OutConfig, std::string& OutError);
}
