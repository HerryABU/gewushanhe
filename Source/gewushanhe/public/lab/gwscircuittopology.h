// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "lab/gwslabtypes.h"

/**
 * 通用电路拓扑求解：节点电压法（MNA 简化版）。
 *
 * 用途：把"实际连接图"（元件 + 节点）求解为各支路电流/电压，
 * 是电路图 <-> 实际连接图互转的计算基础。
 *
 * 约定：
 *   - 每个元件连接两个节点（NodeA / NodeB），节点名任意字符串。
 *   - 至少一个节点名必须是 "GND"（参考地）。
 *   - 电阻元件 ResistanceOhm > 0，EmfVolt = 0。
 *   - 理想电压源 EmfVolt != 0，其 InternalResistanceOhm 可为零。
 *   - 电流正方向：从 NodeA 流向 NodeB。
 */
namespace GwsCircuitTopology
{
	/** 求解任意两端网络。成功时 Error 为空。 */
	GEWUSHANHE_API FGwsCircuitSolution Solve(const TArray<FGwsCircuitElement>& Elements);

	/** 把串联电阻连接成一个等效元件（教学用简化）。 */
	GEWUSHANHE_API FGwsCircuitElement SeriesEquivalent(const TArray<FGwsCircuitElement>& Resistors, const FString& NodeA, const FString& NodeB);

	/** 把并联电阻连接成一个等效元件。 */
	GEWUSHANHE_API FGwsCircuitElement ParallelEquivalent(const TArray<FGwsCircuitElement>& Resistors, const FString& NodeA, const FString& NodeB);

	/** 创建滑动变阻器：TotalResistanceOhm 为满阻值，Fraction 0..1。 */
	GEWUSHANHE_API FGwsCircuitElement MakeSlider(const FString& Id, const FString& NodeA, const FString& NodeB, double TotalResistanceOhm, double Fraction);

	/** 创建电阻箱：直接设定阻值。 */
	GEWUSHANHE_API FGwsCircuitElement MakeResistanceBox(const FString& Id, const FString& NodeA, const FString& NodeB, double ResistanceOhm);

	/** 创建电表：bIdeal=true 时理想电流表(0Ω)或理想电压表(∞Ω)。 */
	GEWUSHANHE_API FGwsCircuitElement MakeMeter(const FString& Id, const FString& NodeA, const FString& NodeB, bool bAmmeter, bool bIdeal);

	/** 元件列表 -> 连接描述文本（实际连接图的文本表示，可序列化/比对）。 */
	GEWUSHANHE_API FString DescribeConnections(const TArray<FGwsCircuitElement>& Elements);

	/** 连接描述文本 -> 元件列表（与 DescribeConnections 互逆）。 */
	GEWUSHANHE_API bool ParseConnections(const FString& Description, TArray<FGwsCircuitElement>& OutElements, FString& OutError);

	GEWUSHANHE_API FString SolverVersion();
}
