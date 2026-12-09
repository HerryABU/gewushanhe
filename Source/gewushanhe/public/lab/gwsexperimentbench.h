// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "lab/gwslabtypes.h"
#include "lab/gwsfit.h"
#include "gwsexperimentbench.generated.h"

/**
 * 实验台薄壳 Actor（需求 7.A.1 / 12.6.3）：把「参数 → 现象 → 测量」三阶段串成可玩实验。
 *
 * 边界（硬性）：Actor 只做表现与交互，实验读数一律由自研求解器计算；
 * 本类**不**让 Chaos 物理反向修改实验状态（12.6.3），也不在类内硬编码实验数据
 * （实验定义来自 DT-exp-* JSON 数据资产）。
 *
 * 玩家可调参数（ValueA / ValueB）经 ApplyParameters 写入，RunStep 调求解器得到读数，
 * RecordMeasurement 把 (X,Y) 记入测量表供坐标图拟合；所有结果可复现。
 */
UCLASS()
class GEWUSHANHE_API AGwsExperimentBench : public AActor
{
	GENERATED_BODY()

public:
	AGwsExperimentBench();

	/** 载入实验定义中的初始参数（由 GameMode/数据资产调用）。 */
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void InitializeExperiment(const FString& ExperimentId, double InValueA, double InValueB);

	/** 玩家调节参数（只读写入本 Actor 的薄壳状态，不改核心求解器）。 */
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void SetParameterA(double Value);
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void SetParameterB(double Value);

	/** 执行一次求解：按当前参数算出真值并经仪器量化为显示值。 */
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	FGwsMeasurement RunStep();

	/** 记录一个测量点（x=自变量，y=上一步读数）到测量表。 */
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void RecordMeasurement(double X, double Y);

	/** 取当前测量表（供坐标图控件）。 */
	UFUNCTION(BlueprintPure, Category = "Gws|Lab")
	void GetMeasurements(TArray<double>& OutX, TArray<double>& OutY) const;

	UFUNCTION(BlueprintPure, Category = "Gws|Lab")
	int32 GetMeasurementsCount() const { return MeasuredX.Num(); }

	/** 对已记录数据拟合（C++ 侧）；蓝图侧用 GetFitRSquared 取决定系数。 */
	GwsFit::FGwsFitResult AnalyzeFit(GwsFit::EGwsFitType Type) const;

	/** 蓝图友好的拟合摘要：返回 R²（判不出为 0）。 */
	UFUNCTION(BlueprintPure, Category = "Gws|Lab")
	double GetFitRSquared(int32 FitTypeIndex) const;

	/** 重置实验到初始状态（清空测量表）。 */
	UFUNCTION(BlueprintCallable, Category = "Gws|Lab")
	void ResetExperiment();

	UFUNCTION(BlueprintPure, Category = "Gws|Lab")
	FString GetExperimentId() const { return ExperimentId; }

	/** 仪表规格（量程/精度/位数），来自器材数据资产。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gws|Lab")
	FGwsInstrumentSpec InstrumentSpec;

private:
	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	FString ExperimentId;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	double ValueA = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	double ValueB = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	double InitialValueA = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	double InitialValueB = 0.0;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	TArray<double> MeasuredX;

	UPROPERTY(VisibleAnywhere, Category = "Gws|Lab")
	TArray<double> MeasuredY;
};
