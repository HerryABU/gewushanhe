// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"

/**
 * CHEM-ORBITAL 电子云蒙特卡洛采样器（参考「原子轨道与电子云交互演示」设计）。
 *
 * 与解析求解器 GwsOrbitalSolver 的分工：
 *   - GwsOrbitalSolver 给节点数/实球谐/杂化角等「结构」量；
 *   - 本模块给「电子闪现点」——按 |psi|^2 概率采样，点密处即概率大处。
 *
 * 关键设计（与参考演示一致）：
 *   1. 径向概率由 CDF 反变换采样（不是均匀半径），保证点密度 = 径向概率密度；
 *   2. 方向由接受-拒绝按角向 |Y|^2 采样（p 按 cos^2、d 按对应实球谐平方）；
 *   3. 使用确定性 PRNG（xorshift32 + 显式种子），同一轨道同种子得到同一批点，
 *      验收可回代、可对照，满足需求 12.6.1（不依赖帧率/随机种子）。
 *
 * 全部纯静态函数、double、不依赖 Actor/World。坐标单位为 a0（玻尔半径）。
 */
namespace GwsOrbitalSampler
{
	/** 可演示的轨道 ID。s/d 各一条，p 三条（x/y/z）。 */
	enum class EGwsOrbitalId : uint8
	{
		S1s,
		S2s,
		P2px,
		P2py,
		P2pz,
		D3dxy,
		D3dyz,
		D3dxz,
		D3dz2,
		D3dx2y2
	};

	/** 轨道元数据（UI 展示用；颜色为 0xRRGGBB，与参考演示配色一致）。 */
	struct FGwsOrbitalMeta
	{
		EGwsOrbitalId Id = EGwsOrbitalId::S1s;
		FString Label;              // "1s" / "2px" / "3dz^2"
		FString Shell;              // "K" / "L" / "M"
		uint32 ColorRgb = 0x6FD8FF;
		double BoundaryA0 = 0.0;    // 主球壳边界；p/d 为 0 表示无主边界
		TArray<FString> NodeIds;    // "r2" 径向节面；"pl:x" 等平面节面；"cone" 锥面
	};

	/** 单个电子闪现点（a0 单位）。 */
	struct FGwsFlashPoint
	{
		double X = 0.0;
		double Y = 0.0;
		double Z = 0.0;
	};

	/** 采样器状态：确定性 PRNG，显式种子。 */
	struct FGwsSamplerState
	{
		uint32 Seed = 0x9E3779B9u;
	};

	/** 取全部可演示轨道的元数据。 */
	GEWUSHANHE_API TArray<FGwsOrbitalMeta> OrbitalCatalog();

	/** 由 ID 取元数据；非法返回 S1s。 */
	GEWUSHANHE_API FGwsOrbitalMeta Metadata(EGwsOrbitalId Id);

	/** 由标签取轨道 ID（"1s"/"2px"/"3dz2" 等，忽略大小写）；未知返回 S1s。 */
	GEWUSHANHE_API EGwsOrbitalId OrbitalIdFromLabel(const FString& Label);

	/** 初始化采样器（写入种子）。 */
	GEWUSHANHE_API void Init(FGwsSamplerState& State, uint32 Seed);

	/** 采样单个闪现点。同一状态顺序调用得到确定序列；状态被推进。 */
	GEWUSHANHE_API FGwsFlashPoint Sample(FGwsSamplerState& State, EGwsOrbitalId Id);

	/** 批量采样 N 个点（0<=N<=上限；上限保护 100000）。 */
	GEWUSHANHE_API TArray<FGwsFlashPoint> SampleBatch(FGwsSamplerState& State, EGwsOrbitalId Id, int32 Count);

	/** 径向概率密度 w(r)（未归一化），用于验收/绘图；与采样 CDF 一致。 */
	GEWUSHANHE_API double RadialWeight(EGwsOrbitalId Id, double RadiusA0);

	/** 该轨道最可几半径（a0），由径向权重的解析峰值给出。 */
	GEWUSHANHE_API double MostProbableRadiusA0(EGwsOrbitalId Id);

	GEWUSHANHE_API FString SolverVersion();
}
