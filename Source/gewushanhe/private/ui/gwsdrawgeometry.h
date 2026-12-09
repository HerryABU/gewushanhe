// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"

/**
 * GwsDraw —— Slate 二维绘图几何库（数学驱动，不做手工分段）
 *
 * Slate 没有 MakeCircles，历史写法是"手写固定段数的多边形"（20 段 / 72 段）。
 * 固定段数在半径变大时会明显看出折角，半径变小时又浪费顶点。本库用三条真正的数学路径：
 *
 *  1. 描边圆 —— 三次贝塞尔圆弧（解析曲线）
 *     整圆拆成 4 段 90° 三次贝塞尔弧，控制点长度 = R·(4/3)·tan(Δ/4)。
 *     Δ=90° 时系数 4/3·tan(π/8) = 0.5522847498…，即经典 kappa 值；
 *     径向最大误差 ≈ 0.00027·R（半径 100px 时约 0.027px，肉眼与抗锯齿都不可分辨）。
 *     Slate 的 FSlateElementBatcher::AddSplineElement 会按平坦度（DeviationBased）
 *     自适应细分这条曲线，因此缩放/高 DPI 下同样平滑，不需要调用方调段数。
 *
 *  2. 填充圆 —— 圆角盒 SDF（着色器解析求距）
 *     圆 == 圆角半径正好等于半宽的圆角矩形。Slate 的 RoundedBox 着色器
 *     （GetRoundedBoxDistance：|p-c| - r 的解析符号距离）逐像素求边界，
 *     所以任意尺寸都是数学意义上的正圆，且自带 1px 抗锯齿带，无多边形边界。
 *
 *  3. 需要顶点数组时（自绘路径、miter 拐角、磁盘扇形填充等）—— 弦高误差反解段数
 *     弦高 s = R·(1 - cos(π/n))  ⇒  n = π / acos(1 - s/R)
 *     这是"给容差、让数学决定段数"，而不是猜一个 20。
 *
 * 用法与普通 UE/Slate 代码完全一致，坐标一律是 PaintGeometry 的局部单位（局部像素）：
 *
 *     GwsDraw::DrawDisc(OutDrawElements, LayerId, AllottedGeometry, Center, R, Color);
 *     GwsDraw::DrawCircleStroke(OutDrawElements, LayerId, Paint, Center, R, Color, 2.0f);
 */
namespace GwsDraw
{
	/** 默认弦高容差（局部单位/pixel）：比一个像素的 1/4 还小，折角不可见。 */
	inline constexpr float DefaultSagittaPx = 0.25f;

	/**
	 * 双精度圆周率。注意 UE 的 PI 宏是 float 常量（…932f），
	 * 用它会把手性/曲率类推导限制在 1e-7 量级；几何计算一律用这个。
	 */
	inline constexpr double Pi = 3.14159265358979323846;

	/** 计算精度上限，防止容差给得太小而爆炸（4096 段足够任何屏幕尺寸）。 */
	inline constexpr int32 MaxCircleSegments = 4096;

	/** 圆弧切分上限：90°，超过这个角度贝塞尔误差开始变得可辨。 */
	inline constexpr double MaxBezierArcDeg = 90.0;

	// ------------------------------------------------------------------ 几何原语

	/**
	 * 由弦高（sagitta）容差反解多边形逼近圆的段数：
	 *     相邻两端点连成的弦与圆之间的最大间隙  s = R·(1 - cos(π/n))
	 *     反解                                  n = π / acos(1 - s/R)
	 * @param Radius        圆半径（局部单位）
	 * @param MaxSagittaPx  允许的最大弦高误差
	 * @return 段数，Clamp 到 [3, MaxCircleSegments]
	 */
	inline int32 CircleSegmentCount(float Radius, float MaxSagittaPx = DefaultSagittaPx)
	{
		if (!(Radius > 0.0f) || !(MaxSagittaPx > 0.0f))
		{
			return 3;
		}
		// 容差不可能大于半径（那等价于退化成一个三角形），夹住避免 acos 越界。
		const double R = static_cast<double>(Radius);
		const double Error = FMath::Min(static_cast<double>(MaxSagittaPx), R * 0.5);
		const double CosHalf = FMath::Clamp(1.0 - Error / R, -1.0, 1.0);
		const double Half = FMath::Acos(CosHalf);
		if (Half <= KINDA_SMALL_NUMBER)
		{
			return MaxCircleSegments;
		}
		return FMath::Clamp(FMath::CeilToInt(Pi / Half), 3, MaxCircleSegments);
	}

	/**
	 * 生成圆弧折线顶点（含首尾两点，扫掠 360° 时首尾重合，可直接当闭合环使用）。
	 * @param Center        圆心（PaintGeometry 局部单位）
	 * @param Radius        半径
	 * @param StartAngleDeg 起始角，0° 指向 +X，顺时针为正（Slate 的 Y 轴向下）
	 * @param SweepDeg      扫掠角度，360 为整圆
	 */
	inline void BuildArcPoints(const FVector2D& Center, float Radius, float StartAngleDeg, float SweepDeg,
		TArray<FVector2D>& OutPoints, float MaxSagittaPx = DefaultSagittaPx)
	{
		OutPoints.Reset();
		if (!(Radius > 0.0f) || FMath::IsNearlyZero(SweepDeg))
		{
			return;
		}
		// 整圆段数按容差算出后，按扫掠比例分配，保证小弧不浪费、大弧不缺料。
		const int32 FullSegments = CircleSegmentCount(Radius, MaxSagittaPx);
		const int32 Steps = FMath::Max(1, FMath::RoundToInt(FullSegments * FMath::Abs(SweepDeg) / 360.0f));

		OutPoints.Reserve(Steps + 1);
		const double StartRad = FMath::DegreesToRadians(static_cast<double>(StartAngleDeg));
		const double StepRad = FMath::DegreesToRadians(static_cast<double>(SweepDeg)) / static_cast<double>(Steps);
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const double Angle = StartRad + StepRad * Step;
			OutPoints.Add(FVector2D(Center.X + FMath::Cos(Angle) * Radius,
				Center.Y + FMath::Sin(Angle) * Radius));
		}
	}

	/** 整圆折线顶点（自适应段数的闭合环）。 */
	inline void BuildCirclePoints(const FVector2D& Center, float Radius, TArray<FVector2D>& OutPoints,
		float MaxSagittaPx = DefaultSagittaPx)
	{
		BuildArcPoints(Center, Radius, 0.0f, 360.0f, OutPoints, MaxSagittaPx);
	}

	/**
	 * 三次贝塞尔逼近圆弧时的控制点臂长：d = R·(4/3)·tan(Δ/4)。
	 * Δ = 90° 时 d = 0.5522847498·R —— 这就是矢量绘图软件里的 kappa 常数，
	 * 与 4/3·(√2 − 1) 完全等价（本函数按 tan 公式计算，测试里用 √2 公式交叉验证）。
	 */
	inline double ArcControlArm(double Radius, double SweepRad)
	{
		return Radius * (4.0 / 3.0) * FMath::Tan(SweepRad * 0.25);
	}

	/**
	 * 把圆弧拆成若干段（每段 ≤ 90°）三次贝塞尔，输出首尾相接的控制点：
	 * 每 4 个点为一组 P0,P1,P2,P3，第 i 段的 P3 等于第 i+1 段的 P0。
	 */
	inline void BuildCircleBezierArcs(const FVector2D& Center, float Radius, float StartAngleDeg, float SweepDeg,
		TArray<FVector2D>& OutControlPoints)
	{
		OutControlPoints.Reset();
		if (!(Radius > 0.0f) || FMath::IsNearlyZero(SweepDeg))
		{
			return;
		}
		const double SweepRad = FMath::Abs(FMath::DegreesToRadians(static_cast<double>(SweepDeg)));
		const int32 ArcCount = FMath::Max(1, FMath::CeilToInt(SweepRad / FMath::DegreesToRadians(MaxBezierArcDeg)));
		const double SignedStep = FMath::DegreesToRadians(static_cast<double>(SweepDeg)) / ArcCount;
		const double Arm = ArcControlArm(Radius, FMath::Abs(SignedStep));

		OutControlPoints.Reserve(ArcCount * 4);
		double Angle = FMath::DegreesToRadians(static_cast<double>(StartAngleDeg));
		for (int32 I = 0; I < ArcCount; ++I)
		{
			const double NextAngle = Angle + SignedStep;
			const double CosA = FMath::Cos(Angle), SinA = FMath::Sin(Angle);
			const double CosB = FMath::Cos(NextAngle), SinB = FMath::Sin(NextAngle);

			// 圆上一点 + 该点的单位切向 (-sin, cos) 乘以臂长 = 控制点。
			OutControlPoints.Add(FVector2D(Center.X + CosA * Radius, Center.Y + SinA * Radius));
			OutControlPoints.Add(FVector2D(Center.X + CosA * Radius - SinA * Arm, Center.Y + SinA * Radius + CosA * Arm));
			OutControlPoints.Add(FVector2D(Center.X + CosB * Radius + SinB * Arm, Center.Y + SinB * Radius - CosB * Arm));
			OutControlPoints.Add(FVector2D(Center.X + CosB * Radius, Center.Y + SinB * Radius));
			Angle = NextAngle;
		}
	}

	/** 三次贝塞尔求值（de Casteljau 展开式），供误差校验与命中测试使用。 */
	inline FVector2D EvalCubicBezier(const FVector2D& P0, const FVector2D& P1, const FVector2D& P2,
		const FVector2D& P3, double T)
	{
		const double U = 1.0 - T;
		const double W0 = U * U * U;
		const double W1 = 3.0 * U * U * T;
		const double W2 = 3.0 * U * T * T;
		const double W3 = T * T * T;
		return FVector2D(P0.X * W0 + P1.X * W1 + P2.X * W2 + P3.X * W3,
			P0.Y * W0 + P1.Y * W1 + P2.Y * W2 + P3.Y * W3);
	}

	// ------------------------------------------------------------------ Slate 绘制

	/**
	 * 描边圆/圆弧：四段（或按扫掠角切分）三次贝塞尔，解析曲线，无多边形折角。
	 * @param PaintGeometry 目标 PaintGeometry，点的坐标系为其局部单位
	 * @param ThicknessPx   线宽，Slate 样条的厚度单位是屏幕像素（与 MakeLines 一致）
	 */
	inline void DrawCircleStroke(FSlateWindowElementList& ElementList, int32 Layer,
		const FPaintGeometry& PaintGeometry, const FVector2D& Center, float Radius,
		const FLinearColor& Tint, float ThicknessPx = 1.5f,
		ESlateDrawEffect DrawEffects = ESlateDrawEffect::None,
		float StartAngleDeg = 0.0f, float SweepDeg = 360.0f)
	{
		TArray<FVector2D> ControlPoints;
		BuildCircleBezierArcs(Center, Radius, StartAngleDeg, SweepDeg, ControlPoints);
		for (int32 I = 0; I + 3 < ControlPoints.Num(); I += 4)
		{
			FSlateDrawElement::MakeCubicBezierSpline(ElementList, Layer, PaintGeometry,
				ControlPoints[I], ControlPoints[I + 1], ControlPoints[I + 2], ControlPoints[I + 3],
				ThicknessPx, DrawEffects, Tint);
		}
	}

	/**
	 * 填充圆：圆角盒 SDF（圆角半径 = 半宽），着色器逐像素解析求边界，
	 * 数量级上比多边形填充更省顶点，且边缘自带抗锯齿。
	 * @param ParentGeometry 父几何（用于构造圆的外接盒 PaintGeometry，含布局缩放）
	 */
	inline void DrawDisc(FSlateWindowElementList& ElementList, int32 Layer,
		const FGeometry& ParentGeometry, const FVector2D& Center, float Radius,
		const FLinearColor& Tint, ESlateDrawEffect DrawEffects = ESlateDrawEffect::None)
	{
		if (!(Radius > 0.0f))
		{
			return;
		}
		const float Diameter = Radius * 2.0f;
		const FPaintGeometry PaintGeometry = ParentGeometry.ToPaintGeometry(
			FVector2f(Diameter, Diameter),
			FSlateLayoutTransform(FVector2f(Center.X - Radius, Center.Y - Radius)));

		TArray<FSlateGradientStop> Stops;
		Stops.Reserve(2);
		Stops.Add(FSlateGradientStop(FVector2f(0.0f, 0.0f), Tint));
		Stops.Add(FSlateGradientStop(FVector2f(Diameter, Diameter), Tint));

		// 四角半径都给半宽 = 正圆；CornerRadius 的单位与局部尺寸一致。
		FSlateDrawElement::MakeGradient(ElementList, Layer, PaintGeometry, MoveTemp(Stops),
			Orient_Horizontal, DrawEffects, FVector4f(Radius));
	}

	/**
	 * 实心圆盘 + 描边（球棍模型的原子就是"填充球 + 一道亮边"）。
	 * 比单纯描边多边形更像物理球体：内部不透明，边缘有一圈高光。
	 */
	inline void DrawBall(FSlateWindowElementList& ElementList, int32 Layer,
		const FGeometry& ParentGeometry, const FPaintGeometry& PaintGeometry, const FVector2D& Center,
		float Radius, const FLinearColor& FillTint, const FLinearColor& StrokeTint,
		float ThicknessPx = 1.5f, ESlateDrawEffect DrawEffects = ESlateDrawEffect::None)
	{
		DrawDisc(ElementList, Layer, ParentGeometry, Center, Radius, FillTint, DrawEffects);
		DrawCircleStroke(ElementList, Layer + 1, PaintGeometry, Center, Radius, StrokeTint, ThicknessPx, DrawEffects);
	}
}
