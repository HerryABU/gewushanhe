// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "geo/gwsdynamicgeometry.h"
#include "environment/gwsastronomy.h"   // GwsFrame：手性转换唯一出口

using namespace GwsDynamicGeometry;

namespace
{
	constexpr int32 GwsDgMaxConstraintIterations = 64;
	constexpr double GwsDgConstraintEpsilon = 1.0e-9;

	/** 依赖边：Dependencies[i] 存 i 依赖的对象；反向邻接为"谁依赖 i"。 */
	void GwsDgBuildDependents(const FGwsConstruction& C, TArray<TArray<int32>>& OutDependents)
	{
		OutDependents.SetNum(C.Objects.Num());
		for (int32 i = 0; i < C.Objects.Num(); ++i)
		{
			for (int32 Dep : C.Objects[i].Dependencies)
			{
				if (Dep >= 0 && Dep < C.Objects.Num())
				{
					OutDependents[Dep].Add(i);
				}
			}
		}
	}

	/** 点到直线（ParamA + t*(ParamB-ParamA)）的正交投影，端点外夹到线段。 */
	FVector GwsDgProjectPointOnLine(const FVector& P, const FVector& A, const FVector& B)
	{
		const FVector Direction = B - A;
		const double LenSq = Direction.SizeSquared();
		if (LenSq <= GwsDgConstraintEpsilon) return A;
		const double T = FMath::Clamp(FVector::DotProduct(P - A, Direction) / LenSq, 0.0, 1.0);
		return A + Direction * T;
	}

	/** 沿路径在参数 t 处的点（Line/Segment 线性，Circle 参数角）。 */
	FVector GwsDgPointOnPath(const FGwsConstruction& C, int32 PathIndex, double T)
	{
		if (PathIndex < 0 || PathIndex >= C.Objects.Num())
		{
			return FVector::ZeroVector;
		}
		const FGwsGeoObject& Path = C.Objects[PathIndex];
		switch (Path.Type)
		{
		case EGwsGeoObjectType::Line:
		case EGwsGeoObjectType::Segment:
		{
			const double U = (Path.Type == EGwsGeoObjectType::Segment)
				? FMath::Clamp(T, 0.0, 1.0) : T;
			return FMath::Lerp(Path.ParamA, Path.ParamB, U);
		}
		case EGwsGeoObjectType::Circle:
		{
			const double Radius = (Path.ParamB - Path.ParamA).Size();
			if (Radius <= GwsDgConstraintEpsilon)
			{
				return Path.ParamA;
			}
			const FVector Radial = (Path.ParamB - Path.ParamA).GetSafeNormal();
			// 圆平面法向取 +Z（右手系）；径向与法向叉乘得第二正交轴。
			const FVector Normal(0.0, 0.0, 1.0);
			const FVector Ortho = FVector::CrossProduct(Normal, Radial).GetSafeNormal();
			return Path.ParamA + Radius * (Radial * FMath::Cos(T) + Ortho * FMath::Sin(T));
		}
		default:
			return Path.Position;
		}
	}

	/** 重算单个对象（仅结构依赖，不含约束投影）。 */
	void GwsDgRecomputeObject(FGwsConstruction& C, int32 Index)
	{
		if (Index < 0 || Index >= C.Objects.Num())
		{
			return;
		}
		FGwsGeoObject& O = C.Objects[Index];
		switch (O.Type)
		{
		case EGwsGeoObjectType::Line:
		case EGwsGeoObjectType::Segment:
		case EGwsGeoObjectType::Circle:
		{
			// 若依赖的是点对象，从点的最新位置刷新参数。
			if (O.Dependencies.Num() >= 1 && O.Dependencies[0] >= 0 && O.Dependencies[0] < C.Objects.Num())
			{
				O.ParamA = C.Objects[O.Dependencies[0]].Position;
			}
			if (O.Dependencies.Num() >= 2 && O.Dependencies[1] >= 0 && O.Dependencies[1] < C.Objects.Num())
			{
				O.ParamB = C.Objects[O.Dependencies[1]].Position;
			}
			if (O.Type == EGwsGeoObjectType::Circle)
			{
				O.Value = (O.ParamB - O.ParamA).Size();
			}
			break;
		}
		case EGwsGeoObjectType::DynamicPoint:
			O.Position = GwsDgPointOnPath(C, O.PathIndex, O.T);
			break;
		default:
			break;
		}
	}

	/** 应用一条约束的迭代投影（把 ObjectA 投影到满足约束的位置）。 */
	void GwsDgApplyConstraint(FGwsConstruction& C, const FGwsConstraint& K)
	{
		if (K.ObjectA < 0 || K.ObjectA >= C.Objects.Num())
		{
			return;
		}
		FGwsGeoObject& A = C.Objects[K.ObjectA];
		const FGwsGeoObject* B = (K.ObjectB >= 0 && K.ObjectB < C.Objects.Num())
			? &C.Objects[K.ObjectB] : nullptr;

		switch (K.Type)
		{
		case EGwsConstraintType::PointOnObject:
			if (B && (B->Type == EGwsGeoObjectType::Line || B->Type == EGwsGeoObjectType::Segment))
			{
				A.Position = GwsDgProjectPointOnLine(A.Position, B->ParamA, B->ParamB);
			}
			else if (B && B->Type == EGwsGeoObjectType::Circle)
			{
				const FVector Delta = A.Position - B->ParamA;
				const double R = B->Value;
				if (Delta.SizeSquared() > GwsDgConstraintEpsilon && R > GwsDgConstraintEpsilon)
				{
					A.Position = B->ParamA + Delta.GetSafeNormal() * R;
				}
			}
			break;
		case EGwsConstraintType::Distance:
		case EGwsConstraintType::FixedDistance:
			if (B)
			{
				const FVector Delta = A.Position - B->Position;
				const double D = Delta.Size();
				if (D > GwsDgConstraintEpsilon)
				{
					A.Position = B->Position + Delta * (K.Value / D);
				}
			}
			break;
		case EGwsConstraintType::Midpoint:
			if (B && K.ObjectC >= 0 && K.ObjectC < C.Objects.Num())
			{
				const FGwsGeoObject& Other = C.Objects[K.ObjectC];
				A.Position = (B->Position + Other.Position) * 0.5;
			}
			break;
		case EGwsConstraintType::Parallel:
		case EGwsConstraintType::Perpendicular:
			// 方向约束作用于线的 ParamB：保持 ParamA 不动，把 ParamB 旋到目标方向。
			if (B && (A.Type == EGwsGeoObjectType::Line || A.Type == EGwsGeoObjectType::Segment)
				&& (B->Type == EGwsGeoObjectType::Line || B->Type == EGwsGeoObjectType::Segment))
			{
				const FVector DirB = (B->ParamB - B->ParamA).GetSafeNormal();
				const FVector DirA = (A.ParamB - A.ParamA).GetSafeNormal();
				const FVector Target = (K.Type == EGwsConstraintType::Parallel)
					? DirB : FVector::CrossProduct(DirB, FVector(0.0, 0.0, 1.0)).GetSafeNormal();
				if (!FMath::IsNearlyZero(Target.SizeSquared()))
				{
					const double Signed = FVector::DotProduct(DirA, Target) >= 0.0 ? 1.0 : -1.0;
					A.ParamB = A.ParamA + Target * Signed * (A.ParamB - A.ParamA).Size();
				}
			}
			break;
		default:
			break;
		}
	}
}

int32 GwsDynamicGeometry::AddPoint(FGwsConstruction& C, const FString& Label, const FVector& Position)
{
	FGwsGeoObject O;
	O.Label = Label;
	O.Type = EGwsGeoObjectType::Point;
	O.Position = Position;
	return C.Objects.Add(O);
}

int32 GwsDynamicGeometry::AddLine(FGwsConstruction& C, const FString& Label, int32 PointA, int32 PointB, bool bSegment)
{
	FGwsGeoObject O;
	O.Label = Label;
	O.Type = bSegment ? EGwsGeoObjectType::Segment : EGwsGeoObjectType::Line;
	if (PointA >= 0 && PointA < C.Objects.Num()) O.Dependencies.Add(PointA);
	if (PointB >= 0 && PointB < C.Objects.Num()) O.Dependencies.Add(PointB);
	const int32 Index = C.Objects.Add(O);
	GwsDgRecomputeObject(C, Index);
	return Index;
}

int32 GwsDynamicGeometry::AddCircle(FGwsConstruction& C, const FString& Label, int32 CenterPoint, int32 RadiusPoint)
{
	FGwsGeoObject O;
	O.Label = Label;
	O.Type = EGwsGeoObjectType::Circle;
	if (CenterPoint >= 0 && CenterPoint < C.Objects.Num()) O.Dependencies.Add(CenterPoint);
	if (RadiusPoint >= 0 && RadiusPoint < C.Objects.Num()) O.Dependencies.Add(RadiusPoint);
	const int32 Index = C.Objects.Add(O);
	GwsDgRecomputeObject(C, Index);
	return Index;
}

int32 GwsDynamicGeometry::AddSlider(FGwsConstruction& C, const FString& Label, double Value)
{
	FGwsGeoObject O;
	O.Label = Label;
	O.Type = EGwsGeoObjectType::Slider;
	O.Value = Value;
	return C.Objects.Add(O);
}

int32 GwsDynamicGeometry::AddDynamicPoint(FGwsConstruction& C, const FString& Label, int32 PathIndex, double T)
{
	FGwsGeoObject O;
	O.Label = Label;
	O.Type = EGwsGeoObjectType::DynamicPoint;
	O.PathIndex = PathIndex;
	O.T = T;
	if (PathIndex >= 0 && PathIndex < C.Objects.Num()) O.Dependencies.Add(PathIndex);
	const int32 Index = C.Objects.Add(O);
	GwsDgRecomputeObject(C, Index);
	return Index;
}

void GwsDynamicGeometry::AddConstraint(FGwsConstruction& C, EGwsConstraintType Type,
	int32 A, int32 B, int32 CIndex, double Value)
{
	FGwsConstraint K;
	K.Type = Type;
	K.ObjectA = A;
	K.ObjectB = B;
	K.ObjectC = CIndex;
	K.Value = Value;
	C.Constraints.Add(K);
	// 约束让 A 依赖 B/C（被约束对象随目标变化）。
	if (A >= 0 && A < C.Objects.Num())
	{
		if (B >= 0 && B < C.Objects.Num() && B != A) C.Objects[A].Dependencies.AddUnique(B);
		if (CIndex >= 0 && CIndex < C.Objects.Num() && CIndex != A) C.Objects[A].Dependencies.AddUnique(CIndex);
	}
}

bool GwsDynamicGeometry::ValidateGraph(const FGwsConstruction& C, TArray<int32>& OutTopoOrder, FString& OutError)
{
	OutTopoOrder.Reset();
	const int32 N = C.Objects.Num();
	TArray<int32> InDegree;
	InDegree.SetNumZeroed(N);
	TArray<TArray<int32>> Dependents;
	GwsDgBuildDependents(C, Dependents);
	for (int32 i = 0; i < N; ++i)
	{
		InDegree[i] = C.Objects[i].Dependencies.Num();
	}

	TArray<int32> Queue;
	for (int32 i = 0; i < N; ++i)
	{
		if (InDegree[i] == 0) Queue.Add(i);
	}
	int32 Head = 0;
	while (Head < Queue.Num())
	{
		const int32 Cur = Queue[Head++];
		OutTopoOrder.Add(Cur);
		for (int32 Next : Dependents[Cur])
		{
			if (--InDegree[Next] == 0) Queue.Add(Next);
		}
	}
	if (OutTopoOrder.Num() != N)
	{
		OutError = TEXT("依赖图存在循环依赖：约束互相锁定，无法确定求解顺序");
		return false;
	}
	return true;
}

void GwsDynamicGeometry::RecomputeAll(FGwsConstruction& C)
{
	TArray<int32> Topo;
	FString Error;
	if (!ValidateGraph(C, Topo, Error))
	{
		C.Error = Error;
		C.bValid = false;
		return;
	}
	for (int32 Index : Topo)
	{
		GwsDgRecomputeObject(C, Index);
	}
	// 约束投影迭代（高斯-赛德尔风格，逐条应用到收敛）。
	for (int32 Iter = 0; Iter < GwsDgMaxConstraintIterations; ++Iter)
	{
		bool bChanged = false;
		for (const FGwsConstraint& K : C.Constraints)
		{
			const FVector Before = (K.ObjectA >= 0 && K.ObjectA < C.Objects.Num())
				? C.Objects[K.ObjectA].Position : FVector::ZeroVector;
			GwsDgApplyConstraint(C, K);
			const FVector After = (K.ObjectA >= 0 && K.ObjectA < C.Objects.Num())
				? C.Objects[K.ObjectA].Position : FVector::ZeroVector;
			if (FVector::Distance(Before, After) > GwsDgConstraintEpsilon) bChanged = true;
		}
		if (!bChanged) break;
	}
	// 约束改了点位置后，再刷一次下游的线/圆/动点。
	for (int32 Index : Topo)
	{
		GwsDgRecomputeObject(C, Index);
	}
	C.Error.Empty();
	C.bValid = true;
}

void GwsDynamicGeometry::RecomputeFrom(FGwsConstruction& C, int32 ChangedIndex)
{
	if (ChangedIndex < 0 || ChangedIndex >= C.Objects.Num())
	{
		return;
	}
	TArray<TArray<int32>> Dependents;
	GwsDgBuildDependents(C, Dependents);

	// BFS 收集脏节点（包含 ChangedIndex 自身）。
	TArray<bool> Dirty;
	Dirty.SetNumZeroed(C.Objects.Num());
	TArray<int32> Queue;
	Queue.Add(ChangedIndex);
	Dirty[ChangedIndex] = true;
	TArray<int32> DirtyOrder;
	int32 Head = 0;
	while (Head < Queue.Num())
	{
		const int32 Cur = Queue[Head++];
		DirtyOrder.Add(Cur);
		for (int32 Next : Dependents[Cur])
		{
			if (!Dirty[Next])
			{
				Dirty[Next] = true;
				Queue.Add(Next);
			}
		}
	}

	// 按拓扑序重算脏节点：用全量拓扑序过滤，保证父先于子。
	TArray<int32> Topo;
	FString Error;
	if (!ValidateGraph(C, Topo, Error))
	{
		C.Error = Error;
		C.bValid = false;
		return;
	}
	for (int32 Index : Topo)
	{
		if (Dirty[Index]) GwsDgRecomputeObject(C, Index);
	}
	// 只投影与被脏节点相关的约束。
	for (int32 Iter = 0; Iter < GwsDgMaxConstraintIterations; ++Iter)
	{
		bool bChanged = false;
		for (const FGwsConstraint& K : C.Constraints)
		{
			// 边界防护：脏标记按索引查，越界约束跳过（MSVC 下无越界崩溃）。
			if (K.ObjectA < 0 || K.ObjectA >= C.Objects.Num() || !Dirty[K.ObjectA]) continue;
			const FVector Before = C.Objects[K.ObjectA].Position;
			GwsDgApplyConstraint(C, K);
			if (FVector::Distance(Before, C.Objects[K.ObjectA].Position) > GwsDgConstraintEpsilon)
				bChanged = true;
		}
		if (!bChanged) break;
	}
	C.bValid = true;
}

void GwsDynamicGeometry::SetSliderValue(FGwsConstruction& C, int32 SliderIndex, double Value)
{
	if (SliderIndex < 0 || SliderIndex >= C.Objects.Num()
		|| C.Objects[SliderIndex].Type != EGwsGeoObjectType::Slider)
	{
		return;
	}
	C.Objects[SliderIndex].Value = Value;
	RecomputeFrom(C, SliderIndex);
}

void GwsDynamicGeometry::SetDynamicParameter(FGwsConstruction& C, int32 DynamicPointIndex, double T)
{
	if (DynamicPointIndex < 0 || DynamicPointIndex >= C.Objects.Num()
		|| C.Objects[DynamicPointIndex].Type != EGwsGeoObjectType::DynamicPoint)
	{
		return;
	}
	C.Objects[DynamicPointIndex].T = T;
	RecomputeFrom(C, DynamicPointIndex);
}

TArray<FVector> GwsDynamicGeometry::SampleLocus(const FGwsConstruction& C, const FGwsLocusConfig& Config)
{
	TArray<FVector> Out;
	if (Config.DynamicPointIndex < 0 || Config.DynamicPointIndex >= C.Objects.Num()
		|| C.Objects[Config.DynamicPointIndex].Type != EGwsGeoObjectType::DynamicPoint)
	{
		return Out;
	}
	const int32 PathIndex = C.Objects[Config.DynamicPointIndex].PathIndex;
	if (PathIndex < 0 || PathIndex >= C.Objects.Num())
	{
		return Out;
	}
	const int32 Samples = FMath::Clamp(Config.SampleCount, 4, 4096);
	Out.Reserve(Samples);
	const EGwsGeoObjectType PathType = C.Objects[PathIndex].Type;
	const double TMin = (PathType == EGwsGeoObjectType::Circle) ? 0.0
		: (PathType == EGwsGeoObjectType::Segment) ? 0.0 : -2.0;
	const double TMax = (PathType == EGwsGeoObjectType::Circle) ? 6.283185307179586
		: (PathType == EGwsGeoObjectType::Segment) ? 1.0 : 2.0;

	// 只读求值：不改原构造（轨迹是采样，不是副作用）。
	for (int32 i = 0; i < Samples; ++i)
	{
		const double T = TMin + (TMax - TMin) * i / (Samples - 1);
		Out.Add(GwsDgPointOnPath(C, PathIndex, T));
	}
	return Out;
}

FVector GwsDynamicGeometry::ProjectPointOnLine(const FVector& P, const FVector& A, const FVector& B)
{
	const FVector AB = B - A;
	const double Len2 = AB.SizeSquared();
	if (Len2 <= GwsDgConstraintEpsilon)
	{
		return A;
	}
	const double T = FVector::DotProduct(P - A, AB) / Len2;
	return A + AB * T;
}

FVector GwsDynamicGeometry::UePositionFromRightHanded(const FVector& RightHandedPosition)
{
	// 手性转换只在 GwsFrame；本模块不写任何 sin/cos 或轴取反。
	return GwsFrame::LeftHandedPosition(RightHandedPosition);
}

FString GwsDynamicGeometry::SolverVersion()
{
	return TEXT("GwsDynamicGeometry 1.0 (DAG + dirty propagation + constraint projection + dynamic point/locus; right-handed, GwsFrame handoff)");
}
