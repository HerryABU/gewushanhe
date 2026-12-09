// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "lab/gwsexperimentbench.h"

class STextBlock;
class SGwsChartWidget;

/**
 * 实验交互面板（需求 7.A.1 / 7.A.8）：把「参数 → 现象 → 测量」三阶段做成可玩闭环。
 * 薄壳：参数滑块写入 AGwsExperimentBench，按钮触发自研求解器与测量记录，
 * 图表用 SGwsChartWidget 显示散点/拟合/R²。不直接改核心状态，不读 DeltaTime。
 */
class SGwsExperimentPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsExperimentPanel)
		: _Title(FString(TEXT("实验台")))
		, _Bench(nullptr)
	{}
	SLATE_ARGUMENT(FString, Title)
	SLATE_ARGUMENT(AGwsExperimentBench*, Bench)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** 由 GameMode 设置当前面板绑定的实验台。 */
	void BindBench(AGwsExperimentBench* InBench);

private:
	void OnParamAChanged(float Value);
	void OnParamBChanged(float Value);
	FReply OnRunStep();
	FReply OnReset();
	void RefreshReadout();

	TWeakObjectPtr<AGwsExperimentBench> Bench;
	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> ReadoutText;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SGwsChartWidget> Chart;
	double ParamA = 1.0;
	double ParamB = 1.0;
};
