// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "gwssymbolicmath.h"

/**
 * GwsExpressionTranslator —— 外部公式字符串 ↔ 格物山禾的顶层入口。
 *
 * 精确路线（EvaluateExact）：把 LaTeX 风格的数字表达式解析成 GwsSym::FGwsSymNumber，
 * 全程整数运算，分数与根号保持精确形式；π、i、符号变量会明确报错，绝不退化成 double。
 *
 * 浮点互操作路线（ToFMath）：把 LaTeX/ MATLAB / Excel 常见写法翻译成 UE 的 FMath 代码字符串，
 * 供已有浮点管线使用（例如交给 MathVM 批量求值）。这条路线**不用于判号或精确比较**。
 *
 * 支持的精确语法子集：
 *   数字（含小数，按十进制展开为精确分数）、+ - * /、括号、
 *   \frac{a}{b}、\sqrt{N}（N 为非负整数）、^{整数}（整数次幂）、一元正负号。
 */
namespace GwsExpressionTranslator
{
	/** 把表达式解析为精确符号数。失败时 OutError 给出位置与原因，OutValue 为 Invalid。 */
	GEWUSHANHE_API bool EvaluateExact(const FString& Expression, GwsSym::FGwsSymNumber& OutValue, FString& OutError);

	/** 只做语法翻译，输出 FMath 代码字符串（不执行），便于交给 MathVM 或粘贴到 C++。 */
	GEWUSHANHE_API FString ToFMath(const FString& Expression, FString& OutError);

	/** 精确符号数的可读字符串（GwsSym::ToString 的薄封装）。 */
	GEWUSHANHE_API FString ToString(const GwsSym::FGwsSymNumber& Value);
}
