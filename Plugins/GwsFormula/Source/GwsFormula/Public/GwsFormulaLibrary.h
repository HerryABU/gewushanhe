// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GwsFormulaLibrary.generated.h"

/** 一个字形（MicroTeX 完成排版，Slate 负责绘制）。 */
USTRUCT(BlueprintType)
struct FGwsFormulaGlyph
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FString Character;
	UPROPERTY(BlueprintReadOnly) FVector2D Position = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) float Size = 12.0f;
	UPROPERTY(BlueprintReadOnly) FLinearColor Color = FLinearColor::White;
	UPROPERTY(BlueprintReadOnly) int32 Style = 0;	// 0=plain 1=bold 2=italic 3=bold-italic
};

/** 一条线段（分数线、根号、上划线等）。 */
USTRUCT(BlueprintType)
struct FGwsFormulaStroke
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FVector2D Start = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector2D End = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) float Width = 1.0f;
	UPROPERTY(BlueprintReadOnly) FLinearColor Color = FLinearColor::White;
};

/** 一个矩形/圆角矩形（MicroTeX 的 fill/drawRect 操作）。 */
USTRUCT(BlueprintType)
struct FGwsFormulaRect
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) FVector2D Position = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) FVector2D Size = FVector2D::ZeroVector;
	UPROPERTY(BlueprintReadOnly) bool bFilled = false;
	UPROPERTY(BlueprintReadOnly) float Radius = 0.0f;
	UPROPERTY(BlueprintReadOnly) FLinearColor Color = FLinearColor::White;
};

/** 供 Slate/UMG 消费的绘制清单。 */
USTRUCT(BlueprintType)
struct FGwsFormulaDrawList
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly) TArray<FGwsFormulaGlyph> Glyphs;
	UPROPERTY(BlueprintReadOnly) TArray<FGwsFormulaStroke> Strokes;
	UPROPERTY(BlueprintReadOnly) TArray<FGwsFormulaRect> Rects;
	UPROPERTY(BlueprintReadOnly) float Width = 0.0f;
	UPROPERTY(BlueprintReadOnly) float Height = 0.0f;
	UPROPERTY(BlueprintReadOnly) float Baseline = 0.0f;
	UPROPERTY(BlueprintReadOnly) bool bValid = false;
};

/**
 * GwsFormula —— LaTeX 公式排版的顶层入口。
 * 排版由 MicroTeX（MIT）完成；本项目只实现 Slate 后端，把结果转成绘制清单。
 * MicroTeX 源码随插件由 MSVC 编译，不链接任何 GCC 产物。
 */
UCLASS()
class GWSFORMULA_API UGwsFormulaLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** 把 LaTeX 字符串排成绘制清单。失败时 Error 给出原因，OutList.bValid=false。 */
	UFUNCTION(BlueprintCallable, Category = "格物山禾|公式")
	static void Build(const FString& Latex, float TextSize, FGwsFormulaDrawList& OutList, FString& Error);
};
