/*
 * GeoGebra - Dynamic Mathematics for Everyone
 * Copyright (c) GeoGebra GmbH, Altenbergerstr. 69, 4040 Linz, Austria
 * https://www.geogebra.org
 *
 * This file is licensed by GeoGebra GmbH under the EUPL 1.2 licence and
 * may be used under the EUPL 1.2 in compatible projects (see Article 5
 * and the Appendix of EUPL 1.2 for details).
 * You may obtain a copy of the licence at:
 * https://interoperable-europe.ec.europa.eu/collection/eupl/eupl-text-eupl-12
 *
 * Note: The overall GeoGebra software package is free to use for
 * non-commercial purposes only.
 * See https://www.geogebra.org/license for full licensing details
 *
 * ---------------------------------------------------------------------------
 * C++ 移植说明（格物山禾）：
 *   - 上游来源：org/geogebra/common/kernel/parser/GParser.java + FunctionParser.java
 *     (commit 1c327959)
 *   - 移植范围：GGB 表达式的最小教学子集——数字/变量/加、减、乘、除、幂、一元符号、括号、常见函数；
 *     不含 GGB 的命令语法、单位、复数、分段、列表、CAS 符号运算。
 *   - 语义对齐：Parse() 产出可求值表达式；Evaluate() 用变量符号表（如滑块 a、b）求值；
 *     π 以 double 常量注入（GGB 表达式求值为 double，精确常数由 GwsSym 另路处理）。
 *   - 确定性：纯函数、无随机、无帧率依赖；错误给出位置与原因。
 */
// SPDX-License-Identifier: AGPL-3.0-or-later
// Ported-from: EUPL-1.2 GeoGebra GParser.java / FunctionParser.java

#pragma once

#include "CoreMinimal.h"

namespace GgbPort
{
	/** 表达式中的节点类型（教学子集）。 */
	enum class EGgbExprNode : uint8
	{
		Number,      // 数值常量
		Variable,    // 符号变量（查符号表）
		Unary,       // 一元 +/- 
		Binary,      // 二元 + - * / ^
		Function     // sin/cos/tan/sqrt/abs/log/exp
	};

	/** 解析后的表达式节点。 */
	struct FGgbExpr
	{
		EGgbExprNode Kind = EGgbExprNode::Number;
		double Number = 0.0;                 // Number 节点的值
		FString Name;                        // Variable 名 / Function 名 / 运算符字符
		TArray<FGgbExpr> Children;           // Unary:1 / Binary:2 / Function:1
	};

	/** 解析结果：成功时 Expr 有效；失败时 Error 含位置与原因。 */
	struct FGgbParseResult
	{
		FGgbExpr Expr;
		FString Error;
		bool bValid = false;
	};

	/**
	 * 解析 GGB 表达式字符串（子集）：数字、标识符、+ - * / ^、一元正负、括号、
	 * sin/cos/tan/sqrt/abs/log/exp 函数（可带括号）、pi/π 常量。
	 * 不支持隐式乘法（GGB 有时支持 2x，本子集需显式 2*x）。
	 */
	GEWUSHANHE_API FGgbParseResult ParseExpression(const FString& Text);

	/**
	 * 求值：Variables 为变量名->数值（滑块值等）；未定义变量按 0 处理并计入 bHadUndefined。
	 * 除零/定义域错误返回 false 并置 Error。
	 */
	GEWUSHANHE_API bool EvaluateExpression(const FGgbExpr& Expr,
		const TMap<FString, double>& Variables, double& OutValue, bool& bHadUndefined, FString& OutError);

	GEWUSHANHE_API FString SolverVersion();
}
