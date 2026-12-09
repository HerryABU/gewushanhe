// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "ui/gwsexperimentpanel.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "ui/gwschartwidget.h"

void SGwsExperimentPanel::Construct(const FArguments& InArgs)
{
	BindBench(InArgs._Bench);

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.Padding(10.0f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 0.0f, 0.0f, 6.0f)
			[
				SAssignNew(TitleText, STextBlock)
				.Text(FText::FromString(InArgs._Title))
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 15))
			]
			// 参数 A 滑块
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("参数 A：")))
						.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12))
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(6.0f, 0.0f)
				[
					SNew(SSlider)
					.MinValue(0.1f).MaxValue(10.0f)
					.Value(0.5f)
					.OnValueChanged(this, &SGwsExperimentPanel::OnParamAChanged)
				]
			]
			// 参数 B 滑块
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 3.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("参数 B：")))
						.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12))
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(6.0f, 0.0f)
				[
					SNew(SSlider)
					.MinValue(0.1f).MaxValue(20.0f)
					.Value(1.0f)
					.OnValueChanged(this, &SGwsExperimentPanel::OnParamBChanged)
				]
			]
			// 读数与状态
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 6.0f)
			[
				SAssignNew(ReadoutText, STextBlock)
				.Text(FText::FromString(TEXT("显示值 -- / 真值 --")))
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 12))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 2.0f)
			[
				SAssignNew(StatusText, STextBlock)
				.Text(FText::FromString(TEXT("就绪")))
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 11))
				.ColorAndOpacity(FLinearColor(0.6f, 0.7f, 0.85f, 1.0f))
			]
			// 按钮行
			+ SVerticalBox::Slot().AutoHeight().Padding(0.0f, 8.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 6.0f, 0.0f)
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("执行并记录")))
					.OnClicked(this, &SGwsExperimentPanel::OnRunStep)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.Text(FText::FromString(TEXT("重置")))
					.OnClicked(this, &SGwsExperimentPanel::OnReset)
				]
			]
			// 坐标图
			+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0.0f, 8.0f, 0.0f, 0.0f)
			[
				SAssignNew(Chart, SGwsChartWidget)
				.Title(FString(TEXT("测量数据 / 拟合")))
				.Size(FVector2D(460.0f, 300.0f))
				.ShowResiduals(true)
			]
		]
	];
}

void SGwsExperimentPanel::BindBench(AGwsExperimentBench* InBench)
{
	Bench = InBench;
	ParamA = InBench ? 1.0 : 1.0;
	ParamB = InBench ? 1.0 : 1.0;
}

void SGwsExperimentPanel::OnParamAChanged(float Value)
{
	ParamA = static_cast<double>(Value);
	if (Bench.IsValid()) Bench->SetParameterA(ParamA);
}

void SGwsExperimentPanel::OnParamBChanged(float Value)
{
	ParamB = static_cast<double>(Value);
	if (Bench.IsValid()) Bench->SetParameterB(ParamB);
}

FReply SGwsExperimentPanel::OnRunStep()
{
	if (!Bench.IsValid())
	{
		if (StatusText.IsValid()) StatusText->SetText(FText::FromString(TEXT("未绑定实验台")));
		return FReply::Handled();
	}
	const FGwsMeasurement M = Bench->RunStep();
	// 记录：X=参数A（自变量），Y=显示值
	Bench->RecordMeasurement(ParamA, M.DisplayValue);
	if (ReadoutText.IsValid())
	{
		ReadoutText->SetText(FText::FromString(FString::Printf(
			TEXT("显示值 %.4f %s / 真值 %.4f / 量化误差 %.4f"),
			M.DisplayValue, *M.Unit, M.TrueValue, M.QuantizationError)));
	}
	if (Chart.IsValid())
	{
		TArray<double> Xs, Ys;
		Bench->GetMeasurements(Xs, Ys);
		Chart->SetData(Xs, Ys, GwsFit::EGwsFitType::Linear);
	}
	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(FString::Printf(TEXT("已记录 %d 点"), Bench->GetMeasurementsCount())));
	}
	return FReply::Handled();
}

FReply SGwsExperimentPanel::OnReset()
{
	if (Bench.IsValid())
	{
		Bench->ResetExperiment();
	}
	if (Chart.IsValid()) Chart->Clear();
	if (ReadoutText.IsValid()) ReadoutText->SetText(FText::FromString(TEXT("显示值 -- / 真值 --")));
	if (StatusText.IsValid()) StatusText->SetText(FText::FromString(TEXT("已重置")));
	return FReply::Handled();
}

void SGwsExperimentPanel::RefreshReadout()
{
	// 预留：外部参数变更时刷新（当前由 OnRunStep 直接刷新）
}
