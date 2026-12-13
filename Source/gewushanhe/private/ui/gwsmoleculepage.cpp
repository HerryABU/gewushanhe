// Copyright HerryABU. All Rights Reserved. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ui/gwsmoleculepage.h"
#include "lab/gwsperiodictable.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Styling/CoreStyle.h"

void SMoleculePage::Construct(const FArguments& InArgs)
{
	const TArray<SMoleculeViewer::FMoleculeExample> Cases = SMoleculeViewer::BuiltinExamples();

	TSharedRef<SHorizontalBox> ViewRow = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnViewClicked, 0)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("键线式"))) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnViewClicked, 1)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("球棍"))) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnViewClicked, 2)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("空间填充"))) ]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnViewClicked, 3)
			[ SNew(STextBlock).Text(FText::FromString(TEXT("电子云·红蓝"))) ]
		];
	(void)ViewRow;

	TSharedRef<SVerticalBox> Root = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(8)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("有机分子 · 电子云与空间填充（红=富电子 δ− / 蓝=缺电子 δ+）")))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
		];

	// 案例按钮行（两列网格）
	TSharedRef<SGridPanel> CaseGrid = SNew(SGridPanel);
	for (int32 i = 0; i < Cases.Num(); ++i)
	{
		const int32 Col = i % 3, Row = i / 3;
		const FString Label = Cases[i].Title;
		CaseGrid->AddSlot(Col, Row).Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnCaseClicked, i)
			[ SNew(STextBlock).Text(FText::FromString(Label)) ]
		];
	}

	Root->AddSlot().AutoHeight().Padding(6)[CaseGrid];
	Root->AddSlot().AutoHeight().Padding(6)[ViewRow];

	// 编辑栏：选中原子 -> 改元素 / 加原子 / 删除（元素来自完整118元素周期表）
	TSharedRef<SHorizontalBox> EditRow = SNew(SHorizontalBox);
	const FString EditSymbols[] = { TEXT("C"), TEXT("H"), TEXT("O"), TEXT("N"), TEXT("Cl"), TEXT("S"), TEXT("F"), TEXT("Br") };
	for (const FString& Sym : EditSymbols)
	{
		EditRow->AddSlot().AutoWidth().Padding(2)
		[
			SNew(SButton).OnClicked(this, &SMoleculePage::OnEditElement, Sym)
			[ SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("选中→%s"), *Sym))) ]
		];
	}
	EditRow->AddSlot().AutoWidth().Padding(2)
	[
		SNew(SButton).OnClicked(this, &SMoleculePage::OnAddAtom)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("+C 加原子"))) ]
	];
	EditRow->AddSlot().AutoWidth().Padding(2)
	[
		SNew(SButton).OnClicked(this, &SMoleculePage::OnDeleteAtom)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("- 删除选中"))) ]
	];
	EditRow->AddSlot().AutoWidth().Padding(2)
	[
		SNew(SButton).OnClicked(this, &SMoleculePage::OnSelectNext)
		[ SNew(STextBlock).Text(FText::FromString(TEXT("选中下一个原子"))) ]
	];
	Root->AddSlot().AutoHeight().Padding(6)[EditRow];

	Root->AddSlot().FillHeight(1.0f).Padding(4)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SAssignNew(Viewer, SMoleculeViewer).Title(Cases[0].Title)
		]
	];

	ChildSlot
	[
		SNew(SBorder).Padding(8)
		[
			Root
		]
	];

	SelectCase(0);
	SelectView(3);   // 默认电子云视图，红蓝标注直接可见
}

void SMoleculePage::SelectCase(int32 Index)
{
	const TArray<SMoleculeViewer::FMoleculeExample> Cases = SMoleculeViewer::BuiltinExamples();
	if (!Cases.IsValidIndex(Index) || !Viewer.IsValid()) return;
	ActiveCase = Index;
	Viewer->SetMolecule(Cases[Index].Title, Cases[Index].Atoms, Cases[Index].Bonds, Cases[Index].Labels);
}

void SMoleculePage::SelectView(int32 Mode)
{
	if (Viewer.IsValid()) Viewer->SetViewMode(Mode);
}

FReply SMoleculePage::OnCaseClicked(int32 Index) { SelectCase(Index); return FReply::Handled(); }
FReply SMoleculePage::OnViewClicked(int32 Mode)  { SelectView(Mode);  return FReply::Handled(); }

FReply SMoleculePage::OnEditElement(FString Symbol)
{
	if (Viewer.IsValid()) Viewer->ChangeSelectedElement(Symbol);
	return FReply::Handled();
}
FReply SMoleculePage::OnAddAtom()
{
	if (Viewer.IsValid()) Viewer->AddAtomToSelected(TEXT("C"));
	return FReply::Handled();
}
FReply SMoleculePage::OnDeleteAtom()
{
	if (Viewer.IsValid()) Viewer->DeleteSelectedAtom();
	return FReply::Handled();
}
FReply SMoleculePage::OnSelectNext()
{
	if (Viewer.IsValid())
	{
		const int32 Next = Viewer->GetSelectedAtom() + 1;
		Viewer->SetSelectedAtom(Next < 12 ? Next : 0);
	}
	return FReply::Handled();
}
