// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsorganicstructure.h"
#include "lab/gwselectroneffect.h"

using namespace GwsOrganicStructure;

namespace
{
	/* ------------------------------------------------------------------ 价键与半径表 */
	/**
	 * 典型共价价（碳恒为 4）。芳香碳两条芳香键各 1.5 = 3，余 1 价补氢（苯环每碳 1 H）。
	 * 早期误把芳香碳当 3 价导致苯 H=0，已修正为 4。
	 */
	int32 GwsOsValence(const FString& Symbol, bool bAromatic)
	{
		if (Symbol == TEXT("C")) return 4;
		if (Symbol == TEXT("N")) return bAromatic ? 3 : 3;
		if (Symbol == TEXT("O")) return 2;
		if (Symbol == TEXT("S")) return 2;
		if (Symbol == TEXT("P")) return 3;
		if (Symbol == TEXT("B")) return 3;
		if (Symbol == TEXT("H")) return 1;
		if (Symbol == TEXT("F") || Symbol == TEXT("Cl") || Symbol == TEXT("Br") || Symbol == TEXT("I")) return 1;
		return 4;   // 未知按四价
	}

	/** 共价半径（相对值，用于空间填充球缩放）。 */
	double GwsOsCovalentRadius(const FString& Symbol)
	{
		if (Symbol == TEXT("H")) return 0.31;
		if (Symbol == TEXT("C")) return 0.76;
		if (Symbol == TEXT("N")) return 0.71;
		if (Symbol == TEXT("O")) return 0.66;
		if (Symbol == TEXT("F")) return 0.57;
		if (Symbol == TEXT("P")) return 1.07;
		if (Symbol == TEXT("S")) return 1.05;
		if (Symbol == TEXT("Cl")) return 1.02;
		if (Symbol == TEXT("Br")) return 1.20;
		if (Symbol == TEXT("I")) return 1.39;
		return 0.76;
	}

	int32 GwsOsBondOrderValue(EGwsBondOrder Order)
	{
		switch (Order)
		{
		case EGwsBondOrder::Single: return 1;
		case EGwsBondOrder::Double: return 2;
		case EGwsBondOrder::Triple: return 3;
		case EGwsBondOrder::Aromatic: return 3;   // 1.5+1.5 取 3/2，见下方补氢
		default: return 1;
		}
	}

	/** 键对价键的贡献（芳香键算 1.5，用两倍累加再除 2 避免浮点）。 */
	int32 GwsOsBondContributionTwice(EGwsBondOrder Order)
	{
		return Order == EGwsBondOrder::Aromatic ? 3 : 2 * GwsOsBondOrderValue(Order);
	}
}

FGwsMolecule GwsOrganicStructure::Parse(const FString& Smiles)
{
	FGwsMolecule M;
	const int32 Len = Smiles.Len();
	int32 Pos = 0;

	/** 上一个原子（分支时回退）。 */
	int32 LastAtom = INDEX_NONE;
	/** 待处理的键级（读到 '-' '=' '#' ':' 时设置，遇到下一个原子时用掉）。 */
	EGwsBondOrder PendingOrder = EGwsBondOrder::Single;
	/** 分支栈：保存分支开始时的 LastAtom。 */
	TArray<int32> BranchStack;
	/** 环闭合表：环号 -> 已打开原子索引 + 键级。 */
	struct FRingOpen { int32 Atom = INDEX_NONE; EGwsBondOrder Order = EGwsBondOrder::Single; };
	TMap<int32, FRingOpen> RingOpen;

	auto AddBond = [&](int32 A, int32 B, EGwsBondOrder Order)
	{
		FGwsBond Bond;
		Bond.AtomA = A;
		Bond.AtomB = B;
		Bond.Order = Order;
		M.Bonds.Add(Bond);
	};

	while (Pos < Len)
	{
		const TCHAR C = Smiles[Pos];

		if (C == TCHAR('('))
		{
			BranchStack.Add(LastAtom);
			++Pos;
			continue;
		}
		if (C == TCHAR(')'))
		{
			if (BranchStack.IsEmpty())
			{
				M.Error = FString::Printf(TEXT("位置 %d：多余的 ')' "), Pos);
				return M;
			}
			LastAtom = BranchStack.Pop(EAllowShrinking::No);
			++Pos;
			continue;
		}
		if (C == TCHAR('-') || C == TCHAR('=') || C == TCHAR('#') || C == TCHAR(':'))
		{
			PendingOrder = (C == TCHAR('=')) ? EGwsBondOrder::Double
				: (C == TCHAR('#')) ? EGwsBondOrder::Triple
				: (C == TCHAR(':')) ? EGwsBondOrder::Aromatic
				: EGwsBondOrder::Single;
			++Pos;
			continue;
		}
		if (C >= TCHAR('0') && C <= TCHAR('9'))
		{
			const int32 Ring = C - TCHAR('0');
			FRingOpen* Open = RingOpen.Find(Ring);
			if (Open)
			{
				// 闭合环：连接当前原子与打开原子
				if (LastAtom != INDEX_NONE && Open->Atom != INDEX_NONE)
				{
					EGwsBondOrder CloseOrder = Open->Order;
					// 芳香环闭合键：若两端都是芳香碳且未显式指定键级，按芳香键处理。
					// 否则苯 c1ccccc1 的闭合键会是单键，导致闭合处碳多补 1 氢（H=7）。
					if (CloseOrder == EGwsBondOrder::Single
						&& M.Atoms[LastAtom].bAromatic && M.Atoms[Open->Atom].bAromatic)
					{
						CloseOrder = EGwsBondOrder::Aromatic;
					}
					AddBond(LastAtom, Open->Atom, CloseOrder);
					// 同步把环内其余芳香碳之间的键也标为芳香（打开端若后续未设键级）。
				}
				RingOpen.Remove(Ring);
			}
			else
			{
				FRingOpen R;
				R.Atom = LastAtom;
				R.Order = PendingOrder;
				RingOpen.Add(Ring, R);
			}
			PendingOrder = EGwsBondOrder::Single;
			++Pos;
			continue;
		}

		// 元素符号：双字符（Cl/Br/Si/...）优先，其次单字符；芳香小写 c/n/o/s/p。
		FString Symbol;
		bool bAromatic = false;
		const TCHAR Lower = FChar::ToLower(C);
		if (Lower == TCHAR('c') || Lower == TCHAR('n') || Lower == TCHAR('o')
			|| Lower == TCHAR('s') || Lower == TCHAR('p'))
		{
			bAromatic = FChar::IsLower(C);
			Symbol = FString::Chr(FChar::ToUpper(C));
			++Pos;
			// 检查双字符元素
			if (Pos < Len)
			{
				const FString Two = Symbol + FString::Chr(FChar::ToLower(Smiles[Pos]));
				if (Two == TEXT("Cl") || Two == TEXT("Br") || Two == TEXT("Si")
					|| Two == TEXT("Na") || Two == TEXT("Mg") || Two == TEXT("Al"))
				{
					Symbol = Two;
					++Pos;
				}
			}
		}
		else
		{
			M.Error = FString::Printf(TEXT("位置 %d：无法识别的字符 '%c'"), Pos, C);
			return M;
		}

		FGwsAtom Atom;
		Atom.Symbol = Symbol;
		Atom.bAromatic = bAromatic;
		const int32 Index = M.Atoms.Add(Atom);

		if (LastAtom != INDEX_NONE)
		{
			EGwsBondOrder Order = PendingOrder;
			if (Order == EGwsBondOrder::Single && bAromatic && M.Atoms[LastAtom].bAromatic)
			{
				Order = EGwsBondOrder::Aromatic;   // 芳香碳之间默认芳香键
			}
			AddBond(LastAtom, Index, Order);
		}
		LastAtom = Index;
		PendingOrder = EGwsBondOrder::Single;
	}

	if (!RingOpen.IsEmpty())
	{
		M.Error = TEXT("存在未闭合的环编号");
		return M;
	}

	// 尖端补氢：implicit_H = valence*2 - sum(bond contributions twice) all /2
	for (int32 i = 0; i < M.Atoms.Num(); ++i)
	{
		int32 UsedTwice = 0;
		for (const FGwsBond& B : M.Bonds)
		{
			if (B.AtomA == i || B.AtomB == i)
			{
				UsedTwice += GwsOsBondContributionTwice(B.Order);
			}
		}
		const int32 Valence = GwsOsValence(M.Atoms[i].Symbol, M.Atoms[i].bAromatic);
		const int32 H = FMath::Max(0, Valence - UsedTwice / 2);
		M.Atoms[i].ImplicitHydrogens = H;
	}

	M.Formula = HillNotation(M.Atoms);
	M.bValid = true;
	return M;
}

FString GwsOrganicStructure::HillNotation(const TArray<FGwsAtom>& Atoms)
{
	TMap<FString, int32> Counts;
	int32 HCount = 0;
	for (const FGwsAtom& A : Atoms)
	{
		if (A.Symbol == TEXT("H")) { ++HCount; continue; }
		int32& N = Counts.FindOrAdd(A.Symbol);
		++N;
		HCount += A.ImplicitHydrogens;
	}
	TArray<FString> Keys;
	Counts.GetKeys(Keys);
	Keys.Sort();

	FString Out;
	const bool bHasCarbon = Counts.Contains(TEXT("C"));
	auto Append = [&](const FString& Sym, int32 N)
	{
		Out += Sym;
		if (N > 1) Out += FString::FromInt(N);
	};
	if (bHasCarbon)
	{
		Append(TEXT("C"), Counts[TEXT("C")]);
		if (HCount > 0) Append(TEXT("H"), HCount);
		for (const FString& K : Keys)
		{
			if (K == TEXT("C")) continue;
			Append(K, Counts[K]);
		}
	}
	else
	{
		if (HCount > 0) Append(TEXT("H"), HCount);
		for (const FString& K : Keys) Append(K, Counts[K]);
	}
	return Out;
}

void GwsOrganicStructure::GenerateConformer3D(FGwsMolecule& Molecule)
{
	const int32 N = Molecule.Atoms.Num();
	if (N == 0)
	{
		return;
	}

	// 邻接表
	TArray<TArray<int32>> Adj;
	Adj.SetNum(N);
	for (const FGwsBond& B : Molecule.Bonds)
	{
		if (B.AtomA >= 0 && B.AtomA < N && B.AtomB >= 0 && B.AtomB < N)
		{
			Adj[B.AtomA].Add(B.AtomB);
			Adj[B.AtomB].Add(B.AtomA);
		}
	}

	// 是否为纯单环（每个原子度=2 且键数=原子数）——用正多边形 + 轻微椅式起伏
	bool bSimpleRing = (Molecule.Bonds.Num() == N);
	for (int32 i = 0; i < N && bSimpleRing; ++i)
	{
		if (Adj[i].Num() != 2) bSimpleRing = false;
	}

	constexpr double BondLen = 1.5;   // 归一化键长（约 C-C 的 1.5 Å 视觉比例）

	if (bSimpleRing)
	{
		// 正 N 边形环，平面内；六元环加交替 z 形成椅式起伏。
		for (int32 i = 0; i < N; ++i)
		{
			const double A = 2.0 * PI * i / N;
			double Z = 0.0;
			if (N == 6)
			{
				Z = (i % 2 == 0) ? 0.35 : -0.35;   // 椅式
			}
			Molecule.Atoms[i].Position = FVector(BondLen * FMath::Cos(A), BondLen * FMath::Sin(A), Z);
		}
		return;
	}

	// 链/分支：BFS 从 0 号原子展开，沿 ±x 锯齿 + z 交替，确定性（无随机）。
	TArray<bool> Visited;
	Visited.SetNum(N);
	for (bool& V : Visited) V = false;
	Molecule.Atoms[0].Position = FVector::ZeroVector;
	Visited[0] = true;

	TArray<int32> Queue;
	Queue.Add(0);
	int32 Head = 0;
	int32 Step = 0;
	while (Head < Queue.Num())
	{
		const int32 Cur = Queue[Head++];
		int32 BranchIndex = 0;
		for (int32 Next : Adj[Cur])
		{
			if (Visited[Next]) continue;
			Visited[Next] = true;
			const double Angle = (BranchIndex % 2 == 0) ? 1.0 : -1.0;  // 锯齿
			const double X = Molecule.Atoms[Cur].Position.X + BondLen;
			const double Y = Angle * BondLen * 0.55;
			const double Z = (Step % 2 == 0) ? 0.35 : -0.35;
			Molecule.Atoms[Next].Position = FVector(X, Y, Z);
			++BranchIndex;
			++Step;
			Queue.Add(Next);
		}
	}

	// 孤立原子（无键）放到原点分散开
	int32 Isolated = 0;
	for (int32 i = 0; i < N; ++i)
	{
		if (!Visited[i])
		{
			Molecule.Atoms[i].Position = FVector(0.0, Isolated * BondLen, 0.0);
			++Isolated;
		}
	}
}

TArray<FGwsStick> GwsOrganicStructure::BuildStickModel(const FGwsMolecule& Molecule)
{
	TArray<FGwsStick> Out;
	Out.Reserve(Molecule.Bonds.Num());
	for (const FGwsBond& B : Molecule.Bonds)
	{
		FGwsStick S;
		S.AtomA = B.AtomA;
		S.AtomB = B.AtomB;
		S.Order = B.Order;
		Out.Add(S);
	}
	return Out;
}

TArray<FGwsSphere> GwsOrganicStructure::BuildSpaceFillingModel(const FGwsMolecule& Molecule)
{
	TArray<FGwsSphere> Out;
	Out.Reserve(Molecule.Atoms.Num());
	for (int32 i = 0; i < Molecule.Atoms.Num(); ++i)
	{
		const FGwsAtom& A = Molecule.Atoms[i];
		FGwsSphere S;
		S.AtomIndex = i;
		S.Radius = GwsOsCovalentRadius(A.Symbol);
		// 按该原子相连键的最大电负性差定 δ± 配色强度（异核键才着色，同核为中性灰）
		double MaxStrength = 0.0;
		for (const FGwsBond& B : Molecule.Bonds)
		{
			int32 Other = INDEX_NONE;
			if (B.AtomA == i) Other = B.AtomB;
			else if (B.AtomB == i) Other = B.AtomA;
			if (Other == INDEX_NONE) continue;
			const GwsElectronicEffect::FGwsBondPolarity P = GwsElectronicEffect::BondPolarity(A.Symbol, Molecule.Atoms[Other].Symbol);
			const double Strength = GwsElectronicEffect::BondColorStrength(P, true);
			if (FMath::Abs(Strength) > FMath::Abs(MaxStrength)) MaxStrength = Strength;
		}
		S.Color = GwsElectronicEffect::ChargeColor(MaxStrength);
		Out.Add(S);
	}
	return Out;
}

TArray<double> GwsOrganicStructure::BondChargeStrengths(const FGwsMolecule& Molecule)
{
	TArray<double> Out;
	Out.Reserve(Molecule.Bonds.Num() * 2);
	for (const FGwsBond& B : Molecule.Bonds)
	{
		if (B.AtomA < 0 || B.AtomB < 0 || B.AtomA >= Molecule.Atoms.Num() || B.AtomB >= Molecule.Atoms.Num())
		{
			Out.Add(0.0); Out.Add(0.0);
			continue;
		}
		const GwsElectronicEffect::FGwsBondPolarity P = GwsElectronicEffect::BondPolarity(
			Molecule.Atoms[B.AtomA].Symbol, Molecule.Atoms[B.AtomB].Symbol);
		Out.Add(GwsElectronicEffect::BondColorStrength(P, true));   // A 端
		Out.Add(GwsElectronicEffect::BondColorStrength(P, false));  // B 端
	}
	return Out;
}

FString GwsOrganicStructure::SolverVersion()
{
	return TEXT("GwsOrganicStructure 1.0 (SMILES-subset skeletal parser + implicit-H + 3D conformer + sticks/space-filling + delta colors)");
}
