// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsexperimentbench.h"
#include "lab/gwsinstrument.h"
#include "lab/gwsmechanicssolver.h"
#include "lab/gwscircuitsolver.h"
#include "lab/gwsopticssolver.h"
#include "lab/gwsacousticsolver.h"

namespace
{
	/** 12.6.3: 读数一律由自研求解器给出；Actor 只做薄壳，不让物理层反向改状态。 */
	double GwsBenchTrueValue(const FString& ExperimentId, double A, double B)
	{
		if (ExperimentId == TEXT("EXP-phy-mech-pendulum"))
		{
			// A=摆长 L(m), B=重力 g -> 周期 T
			return GwsMechanicsSolver::PendulumPeriodSeconds(A, B);
		}
		if (ExperimentId == TEXT("EXP-phy-circuit-ohm"))
		{
			// A=电动势 E, B=负载 R（内阻取 1Ω）
			return GwsCircuitSolver::ComputeCurrent(A, 1.0, B);
		}
		if (ExperimentId == TEXT("EXP-phy-optics-double-slit"))
		{
			// A=波长 λ(m), B=缝距 d -> 条纹间距（屏距 1m）
			return GwsOpticsSolver::DoubleSlitFringeSpacing(A, 1.0, B);
		}
		if (ExperimentId == TEXT("EXP-phy-sound-standing-wave"))
		{
			// A=管长 L, B=介质音速 v -> 基频
			return GwsAcousticsSolver::FundamentalFrequencyHz(A, B, true);
		}
		// 未知实验：返回 A（便于扩展时先跑通交互闭环）
		return A;
	}
}

AGwsExperimentBench::AGwsExperimentBench()
{
	PrimaryActorTick.bCanEverTick = false;   // 求解器事件驱动，不依赖帧率（7.A.9 / 12.6.1）
}

void AGwsExperimentBench::InitializeExperiment(const FString& InExperimentId, double InValueA, double InValueB)
{
	ExperimentId = InExperimentId;
	InitialValueA = InValueA;
	InitialValueB = InValueB;
	ValueA = InValueA;
	ValueB = InValueB;
	MeasuredX.Reset();
	MeasuredY.Reset();
}

void AGwsExperimentBench::SetParameterA(double Value)
{
	ValueA = Value;
}

void AGwsExperimentBench::SetParameterB(double Value)
{
	ValueB = Value;
}

FGwsMeasurement AGwsExperimentBench::RunStep()
{
	const double TrueValue = GwsBenchTrueValue(ExperimentId, ValueA, ValueB);
	return GwsInstrument::Quantize(TrueValue, InstrumentSpec);
}

void AGwsExperimentBench::RecordMeasurement(double X, double Y)
{
	MeasuredX.Add(X);
	MeasuredY.Add(Y);
}

void AGwsExperimentBench::GetMeasurements(TArray<double>& OutX, TArray<double>& OutY) const
{
	OutX = MeasuredX;
	OutY = MeasuredY;
}

GwsFit::FGwsFitResult AGwsExperimentBench::AnalyzeFit(GwsFit::EGwsFitType Type) const
{
	return GwsFit::Fit(MeasuredX, MeasuredY, Type);
}

double AGwsExperimentBench::GetFitRSquared(int32 FitTypeIndex) const
{
	const GwsFit::EGwsFitType Type = static_cast<GwsFit::EGwsFitType>(
		FMath::Clamp(FitTypeIndex, 0, 3));
	return AnalyzeFit(Type).RSquared;
}

void AGwsExperimentBench::ResetExperiment()
{
	ValueA = InitialValueA;
	ValueB = InitialValueB;
	MeasuredX.Reset();
	MeasuredY.Reset();
}
