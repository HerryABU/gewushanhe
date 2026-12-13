// Copyright HerryABU. All Rights Reserved. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "ui/gwsmoleculeviewer.h"

/**
 * 分子科普页：案例切换（苯/乙醇/... + 丙酸卤代系列）+ 四种视图切换。
 * 纯 Slate，UE 内可见；红蓝电子云/空间填充由 SMoleculeViewer 绘制。
 */
class SMoleculePage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMoleculePage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedPtr<SMoleculeViewer> Viewer;
	TSharedPtr<class SVerticalBox> CaseButtons;
	int32 ActiveCase = 0;

	void SelectCase(int32 Index);
	void SelectView(int32 Mode);
	FReply OnCaseClicked(int32 Index);
	FReply OnViewClicked(int32 Mode);
	FReply OnEditElement(FString Symbol);
	FReply OnAddAtom();
	FReply OnDeleteAtom();
	FReply OnSelectNext();
};
