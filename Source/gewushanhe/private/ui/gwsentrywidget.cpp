// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsentrywidget.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "GwsEntry"

namespace
{
	const FLinearColor PaperColor(0.93f, 0.90f, 0.82f, 1.0f);
	const FLinearColor DimColor(0.72f, 0.68f, 0.59f, 1.0f);
	const FLinearColor CinnabarColor(0.77f, 0.28f, 0.23f, 1.0f);
	const FLinearColor GoldColor(0.79f, 0.63f, 0.35f, 1.0f);

	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
	}

	TSharedRef<SWidget> Title(const FText& Text, int32 Size, const FLinearColor& Color)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(Font(Size, Size >= 18))
			.ColorAndOpacity(FSlateColor(Color));
	}

	TSharedRef<SWidget> ActionButton(const FText& Label, const FOnGwsEntryAction& OnAction, FName ActionId)
	{
		return SNew(SButton)
			.OnClicked_Lambda([OnAction, ActionId]() -> FReply
			{
				OnAction.ExecuteIfBound(ActionId);
				return FReply::Handled();
			})
			.ContentPadding(FMargin(14, 8))
			[
				SNew(STextBlock)
					.Text(Label)
					.Font(Font(14))
					.ColorAndOpacity(FSlateColor(PaperColor))
			];
	}
}

void SGwsEntryWidget::Construct(const FArguments& InArgs)
{
	OnAction = InArgs._OnAction;

	TSharedRef<SVerticalBox> WorldColumn = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Title(LOCTEXT("WorldHeading", "世界层级"), 18, GoldColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
			[ Title(LOCTEXT("WorldOuter", "外世界 · 现实世界外壳（入口/站点）"), 14, PaperColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(18, 2, 0, 0)
			[ Title(LOCTEXT("WorldInner", "内世界 · 由世界路由器统一切换"), 13, DimColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(34, 2, 0, 0)
			[ Title(LOCTEXT("WorldLower", "下世界 · 核心探索 / 动物卡 / 49 传送门"), 13, PaperColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(34, 2, 0, 0)
			[ Title(LOCTEXT("WorldMiddle", "中世界 · 城 + 物理/化学实验室"), 13, PaperColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(34, 2, 0, 0)
			[ Title(LOCTEXT("WorldUpper", "上世界 · 意象城市，城际门互通"), 13, PaperColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(34, 2, 0, 0)
			[ Title(LOCTEXT("WorldMeta", "超世界 · 预留槽位（本期不实现）"), 13, DimColor) ];

	TSharedRef<SVerticalBox> SiteColumn = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Title(LOCTEXT("SiteHeading", "外世界站点"), 18, GoldColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
			[ ActionButton(LOCTEXT("SiteStudy", "书房 · 山河卷悬挂处"), OnAction, FName("site.home-study")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
			[ ActionButton(LOCTEXT("SiteLibrary", "藏书阁 · 图鉴与科普"), OnAction, FName("site.library")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0)
			[ ActionButton(LOCTEXT("SiteMuseum", "博物馆 · 收藏与叙事"), OnAction, FName("site.museum")) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 18, 0, 0)
			[ Title(LOCTEXT("GateHint", "门系统：entry / shanhe-scroll / gate / city-gate / portal / anchor"), 12, DimColor) ]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 0)
			[ ActionButton(LOCTEXT("Enter", "进入山河（默认落下世界）"), OnAction, FName("enter")) ];

	StatusText = SNew(STextBlock)
		.Text(LOCTEXT("Ready", "项目入口：外世界 entry。山河卷只是下世界的入口道具，不是项目入口。"))
		.Font(Font(12))
		.ColorAndOpacity(FSlateColor(DimColor))
		.AutoWrapText(true);

	ChildSlot
	[
		SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.Padding(28)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
					[ Title(LOCTEXT("Title", "格物山河"), 30, PaperColor) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0)
					[ Title(LOCTEXT("Subtitle", "REALM OF OBSERVATION · 外世界入口"), 13, CinnabarColor) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 16, 0, 8)
					[ SNew(SSeparator) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(0, 0, 20, 0) [ WorldColumn ]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(20, 0, 0, 0) [ SiteColumn ]
					]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 20, 0, 0)
					[ SNew(SBorder).Padding(10).BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.DarkGroupBorder"))
						[ StatusText.ToSharedRef() ] ]
			]
	];
}

void SGwsEntryWidget::SetStatus(const FString& Message)
{
	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(Message));
	}
}

#undef LOCTEXT_NAMESPACE
