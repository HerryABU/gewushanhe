// Copyright HerryABU. All Rights Reserved.

#include "ui/gwsentrywidget.h"

#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "GwsEntry"

namespace
{
	const FLinearColor PaperColor(0.93f, 0.90f, 0.82f, 1.0f);
	const FLinearColor DimColor(0.72f, 0.68f, 0.59f, 1.0f);
	const FLinearColor CinnabarColor(0.77f, 0.28f, 0.23f, 1.0f);
	const FLinearColor GoldColor(0.79f, 0.63f, 0.35f, 1.0f);
	const FLinearColor CardColor(0.13f, 0.15f, 0.17f, 1.0f);

	FSlateFontInfo Font(int32 Size, bool bBold = false)
	{
		return FCoreStyle::GetDefaultFontStyle(bBold ? TEXT("Bold") : TEXT("Regular"), Size);
	}

	TSharedRef<SWidget> Label(const FText& Text, int32 Size, const FLinearColor& Color, bool bBold = false)
	{
		return SNew(STextBlock)
			.Text(Text)
			.Font(Font(Size, bBold || Size >= 18))
			.ColorAndOpacity(FSlateColor(Color))
			.AutoWrapText(true);
	}

	TSharedRef<SWidget> CardButton(const FGwsEntryCard& Card, const FOnGwsEntryAction& OnAction, bool bCompact)
	{
		const FName ActionId = Card.ActionId;
		const FString Detail = Card.Detail;
		const bool bIsWorld = Card.Kind == TEXT("world");

		return SNew(SButton)
			.OnClicked_Lambda([OnAction, ActionId]() -> FReply
			{
				OnAction.ExecuteIfBound(ActionId);
				return FReply::Handled();
			})
			.ButtonColorAndOpacity(FSlateColor(bIsWorld ? CinnabarColor : CardColor))
			.ContentPadding(bCompact ? FMargin(10, 6) : FMargin(14, 10))
			.ToolTipText(FText::FromString(Detail))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
					[ Label(FText::FromString(Card.Label), bCompact ? 13 : 15, PaperColor, !bCompact) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 3, 0, 0)
					[ Label(FText::FromString(Detail), 11, bCompact ? DimColor : GoldColor) ]
			];
	}
}

void SGwsEntryWidget::Construct(const FArguments& InArgs)
{
	OnAction = InArgs._OnAction;

	TitleText = SNew(STextBlock).Text(LOCTEXT("Untitled", "格物山河")).Font(Font(30, true)).ColorAndOpacity(FSlateColor(PaperColor));
	SubtitleText = SNew(STextBlock).Text(LOCTEXT("NoSubtitle", "外世界入口")).Font(Font(13)).ColorAndOpacity(FSlateColor(CinnabarColor));
	FooterText = SNew(STextBlock).Text(FText::GetEmpty()).Font(Font(12)).ColorAndOpacity(FSlateColor(DimColor)).AutoWrapText(true);
	StatusText = SNew(STextBlock).Text(LOCTEXT("Ready", "选择世界或入口卡片。")).Font(Font(12)).ColorAndOpacity(FSlateColor(DimColor)).AutoWrapText(true);

	NavBox = SNew(SVerticalBox);
	CardBox = SNew(SVerticalBox);

	ChildSlot
	[
		SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
			.Padding(26)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight() [ TitleText.ToSharedRef() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2, 0, 0) [ SubtitleText.ToSharedRef() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 8) [ SNew(SSeparator) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 0) [ NavBox.ToSharedRef() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 14, 0, 6) [ SNew(SSeparator) ]
				+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0, 4, 0, 0)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot() [ CardBox.ToSharedRef() ]
					]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)
					[ Label(LOCTEXT("CardHint", "卡片说明来自 entry-pages.json；红灯卡片走世界路由器。"), 11, DimColor) ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 0) [ FooterText.ToSharedRef() ]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 0)
					[ SNew(SBorder).Padding(10).BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.DarkGroupBorder"))
						[ StatusText.ToSharedRef() ] ]
			]
	];
}

TSharedRef<SWidget> SGwsEntryWidget::BuildNavRow(const FGwsEntryPage& Page)
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	if (Page.NavCards.IsEmpty())
	{
		return Box;
	}

	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (const FGwsEntryCard& Card : Page.NavCards)
	{
		Row->AddSlot().AutoWidth().Padding(0, 0, 8, 0)
		[
			CardButton(Card, OnAction, true)
		];
	}
	Box->AddSlot().AutoHeight() [ Label(LOCTEXT("NavHeading", "世界导航（门系统）"), 14, GoldColor, true) ];
	Box->AddSlot().AutoHeight().Padding(0, 6, 0, 0) [ Row ];
	return Box;
}

TSharedRef<SWidget> SGwsEntryWidget::BuildCardGrid(const FGwsEntryPage& Page)
{
	TSharedRef<SVerticalBox> Box = SNew(SVerticalBox);
	for (const FGwsEntryCard& Card : Page.Cards)
	{
		Box->AddSlot().AutoHeight().Padding(0, 0, 0, 8)
		[
			CardButton(Card, OnAction, false)
		];
	}
	return Box;
}

void SGwsEntryWidget::SetPage(const FGwsEntryPage& Page)
{
	TitleText->SetText(FText::FromString(Page.Title));
	SubtitleText->SetText(FText::FromString(Page.Subtitle));
	FooterText->SetText(FText::FromString(Page.Footer));
	StatusText->SetText(FText::FromString(FString::Printf(TEXT("当前入口页：%s · %s / %s"),
		*Page.PageId.ToString(), *Page.WorldId.ToString(), *Page.EntryPointId.ToString())));

	NavBox->ClearChildren();
	CardBox->ClearChildren();
	NavBox->AddSlot().AutoHeight() [ BuildNavRow(Page) ];
	CardBox->AddSlot().AutoHeight() [ BuildCardGrid(Page) ];
}

void SGwsEntryWidget::SetStatus(const FString& Message)
{
	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::FromString(Message));
	}
}

#undef LOCTEXT_NAMESPACE
