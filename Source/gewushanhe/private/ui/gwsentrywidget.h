// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STextBlock;

/** Action ids are ASCII slugs: enter, site.home-study, site.library, site.museum, codex. */
DECLARE_DELEGATE_OneParam(FOnGwsEntryAction, FName /*ActionId*/);

/**
 * Outer-world entry page. Pure Slate so the framework can boot before any UMG
 * designer assets exist; the widget only reports actions, never navigates.
 */
class SGwsEntryWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGwsEntryWidget) {}
		SLATE_EVENT(FOnGwsEntryAction, OnAction)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetStatus(const FString& Message);

private:
	FOnGwsEntryAction OnAction;
	TSharedPtr<STextBlock> StatusText;
};
