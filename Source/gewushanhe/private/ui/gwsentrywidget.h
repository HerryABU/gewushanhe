// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "ui/gwsentrypage.h"

class STextBlock;
class SVerticalBox;

/** Action ids are ASCII slugs from entry-pages.json. */
DECLARE_DELEGATE_OneParam(FOnGwsEntryAction, FName /*ActionId*/);

/**
 * Game entry page renderer. Pure Slate so it boots before any UMG assets exist.
 * The widget only reports actions; the game mode owns navigation.
 */
class SGwsEntryWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsEntryWidget) {}
		SLATE_EVENT(FOnGwsEntryAction, OnAction)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetPage(const FGwsEntryPage& Page);
	void SetStatus(const FString& Message);

private:
	TSharedRef<SWidget> BuildNavRow(const FGwsEntryPage& Page);
	TSharedRef<SWidget> BuildCardGrid(const FGwsEntryPage& Page);

	FOnGwsEntryAction OnAction;
	TSharedPtr<STextBlock> TitleText;
	TSharedPtr<STextBlock> SubtitleText;
	TSharedPtr<STextBlock> FooterText;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SVerticalBox> NavBox;
	TSharedPtr<SVerticalBox> CardBox;
};
