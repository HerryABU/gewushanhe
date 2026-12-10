// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "gwsstdtypes.h"

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cstdint>
#include <algorithm>

/**
 * 粒子调度纯核心（需求第 5 节：触碰动物卡触发，两类四种）。
 * 零 UE 框架依赖，Niagara 只是 UE 薄壳；配置绑定与 NI/NO/AS/MB 编码解耦。
 *
 * 四类表现型：特定区域烟雾 / 全身烟雾 / 环绕光圈 / 纵向细线光线。
 * 硬性规则（5.1）："特定区域烟雾"不能只绑定触碰点——实际发生变化的每个部位
 * 都必须有烟雾覆盖；持续时间须与该部位过渡时间匹配。本核心用 CheckCoverage 校验，
 * 不满足则拒绝触发（宁可不放，也不出"只触碰点冒烟"的错误表现）。
 *
 * 见 docs/architecture-pure-core.md。
 */
namespace GwsParticleCore
{
	/** 四类表现型（烟雾类 2 + 光线类 2）。 */
	enum class EParticleKind : uint8_t
	{
		AreaSmoke,          // 特定区域烟雾：覆盖变化部位
		FullBodySmoke,      // 全身烟雾：覆盖范围 = 实际变化范围
		RingLight,          // 环绕光圈
		VerticalLineLight   // 纵向细线光线（上升/下降引导）
	};

	/** 部位绑定方式（需求 5.1 四种）。 */
	enum class EBindMode : uint8_t
	{
		BoneNode,            // 骨骼节点
		SkeletalMeshSection, // 骨骼网格部位
		MaterialRegion,      // 材质区域
		ConfiguredPartList   // 配置化部位列表
	};

	/** 单个部位的绑定配置：绑定方式 + 目标名 + 该部位过渡时长（秒）。 */
	struct FGwsPartBinding
	{
		std::string PartName;          // "head" / "arm.L" / "back" / "tail"...
		EBindMode Mode = EBindMode::ConfiguredPartList;
		std::string Target;            // 骨骼名/材质槽/部位标识
		double TransitionSeconds = 0.0;   // 部位变化过渡时间，烟雾持续时间须 >= 此值
	};

	/** 一个粒子表现型的完整配置。 */
	struct FGwsParticleConfig
	{
		std::string ConfigId;                 // "smoke-area-head" 等，稳定键
		EParticleKind Kind = EParticleKind::AreaSmoke;
		std::string NiagaraAssetTag;          // Niagara 资产的**标签**（非硬编码路径），UE 壳查表
		std::vector<FGwsPartBinding> Bindings; // 覆盖的部位列表（含触碰点可单独列）
		double DurationSeconds = 0.0;     // 烟雾/光线持续时间
		int32_t MaxConcurrent = 8;          // 该型同屏上限
	};

	/** 一次变身触发的上下文（与具体动物编码无关）。 */
	struct FGwsTriggerContext
	{
		std::string TouchPointPart;                    // 触碰点部位（如 "head"）
		std::vector<std::string> ChangedParts;              // **实际发生变化**的部位（各绑定方式统一成名字）
		int32_t ScalabilityLevel = 3;                // 0=低 ... 3=高；降级时裁剪数量
	};

	/** 覆盖校验结果。 */
	struct FGwsCoverageResult
	{
		std::vector<std::string> UncoveredParts;   // 变化部位中未被烟雾覆盖的
		std::vector<std::string> ShortDurationParts; // 持续时间短于部位过渡的
		bool bValid = false;
	};

	/**
	 * 校验烟雾配置是否覆盖了所有实际变化部位，且持续时间 >= 各部位过渡时间。
	 * 光线类不参与部位覆盖校验（返回 bValid=true，空列表）。
	 */
	FGwsCoverageResult CheckCoverage(
		const FGwsParticleConfig& Config, const FGwsTriggerContext& Context);

	/**
	 * 决定某配置在当前 Scalability 下是否可触发：
	 *   - 烟雾类必须通过 CheckCoverage；
	 *   - 同屏数量不超过 Min(配置上限, 分级上限)。
	 */
	bool CanTrigger(const FGwsParticleConfig& Config,
		const FGwsTriggerContext& Context, int32_t CurrentConcurrent);

	/** Scalability 分级对应的同屏硬上限（低→高）：8/16/32/64。 */
	int32_t ScalabilityCap(int32_t Level);

	/** 四种表现型的稳定 tag 字符串（配置/数据资产用）。 */
	std::string KindTag(EParticleKind Kind);
	EParticleKind KindFromTag(const std::string& Tag);

	/** 从 data/json 片段构造配置（由数据驱动，不在动物逻辑里硬编码）。 */
	bool ParseConfig(const std::string& JsonText, FGwsParticleConfig& OutConfig, std::string& OutError);
}
