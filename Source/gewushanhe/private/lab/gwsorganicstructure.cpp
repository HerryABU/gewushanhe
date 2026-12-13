// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "lab/gwsorganicstructure.h"
#include "lab/gwselectroneffect.h"
#include "lab/gwsperiodictable.h"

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
		const GwsPeriodicTable::FElement* E = GwsPeriodicTable::Find(Symbol);
		return E ? E->CovalentRadiusA : 0.76;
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

double GwsOrganicStructure::PredictBondAngleDeg(const FString& Center, int32 Coordination,
	int32 LonePairs, const TArray<FString>& Ligands)
{
	// ---- VSEPR 键角预测：由电子对几何 + 孤对压缩 + 配体电负性/半径推导 ----
	// 1) 价电子数（主族）：C4 N5 O6 F7 S6 P5
	auto ValenceElectrons = [](const FString& Sym) -> int32
	{
		const GwsPeriodicTable::FElement* E = GwsPeriodicTable::Find(Sym);
		return E ? E->ValenceElectrons : 4;
	};
	// 主量子数（周期）：第三周期起杂化减弱、键角趋近 90°（P/S 的 p 轨道成键）。
	auto Period = [](const FString& Sym) -> int32
	{
		const GwsPeriodicTable::FElement* E = GwsPeriodicTable::Find(Sym);
		return E ? E->Period : 2;
	};

	// 2) 孤对数：显式给出则用；否则 (价电子 - 配位键数) / 2（中性简单分子近似）
	int32 LP = LonePairs;
	if (LP < 0)
	{
		const int32 V = ValenceElectrons(Center);
		LP = FMath::Max(0, (V - Coordination) / 2);
	}
	const int32 SN = Coordination + LP;   // steric number

	// 3) 理想电子几何角（VSEPR）：SN=2 直线 / 3 平面三角 / 4 四面体 / 5 三角双锥 / 6 八面体
	double Angle;
	switch (SN)
	{
	case 2: Angle = 180.0; break;
	case 3: Angle = 120.0; break;
	case 4: Angle = 109.4712206; break;      // arccos(-1/3)
	case 5: Angle = 120.0; break;            // 赤道面
	case 6: Angle = 90.0; break;
	default: Angle = SN <= 1 ? 180.0 : 109.4712206; break;
	}

	// 4) 孤对压缩：孤对-键对排斥 > 键对-键对，每对孤对按比例压缩
	//    标定：NH3(1孤对) 109.47→107.0 压缩2.47°；H2O(2孤对) →104.5 压缩4.97°
	//    用非线性：压缩量随孤对数递增但边际递减。
	if (LP > 0 && SN >= 4)
	{
		const double CompressPerPair = 2.2;
		Angle -= CompressPerPair * LP * (1.0 - 0.10 * (LP - 1));
	}

	// 5) 周期效应：第三周期起 s-p 杂化减弱，角度向 90°（纯 p）收拢。
	//    标定 PH3 93.5°/H2S 92.1°，exp 衰减系数 1.4。
	const int32 P = Period(Center);
	if (P >= 3) Angle = 90.0 + (Angle - 90.0) * FMath::Exp(-1.4 * (P - 2));

	// 6) 配体电负性：配体越强，键对电子云远离中心 → 互斥减弱 → 角压缩（NF3 < NH3）。
	if (Ligands.Num() > 0)
	{
		const double EnCenter = GwsElectronicEffect::PaulingElectronegativity(Center);
		double EnSum = 0.0;
		for (const FString& L : Ligands) EnSum += GwsElectronicEffect::PaulingElectronegativity(L);
		const double Delta = EnSum / Ligands.Num() - EnCenter;
		if (Delta > 0.0) Angle -= 3.5 * Delta * FMath::Exp(-0.3 * (P - 2));
	}

	// 7) 配体半径/位阻：大配体互推张开角度（只取正向，H 小不误伤）。
	if (Ligands.Num() >= 2)
	{
		double RadiusSum = 0.0;
		for (const FString& L : Ligands) RadiusSum += GwsOsCovalentRadius(L);
		const double RadiusAvg = RadiusSum / Ligands.Num();
		Angle += FMath::Clamp(2.0 * FMath::Log2(RadiusAvg / 0.76), 0.0, 2.5);
	}

	return FMath::Clamp(Angle, 60.0, 180.0);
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
	if (N == 0) return;

	// 邻接表（键级）
	TArray<TArray<int32>> Adj;
	TArray<TArray<int32>> BondOrder;
	Adj.SetNum(N); BondOrder.SetNum(N);
	for (const FGwsBond& B : Molecule.Bonds)
	{
		if (B.AtomA < 0 || B.AtomA >= N || B.AtomB < 0 || B.AtomB >= N) continue;
		const int32 O = (B.Order == EGwsBondOrder::Double) ? 2 : (B.Order == EGwsBondOrder::Triple) ? 3 : 1;
		Adj[B.AtomA].Add(B.AtomB);     BondOrder[B.AtomA].Add(O);
		Adj[B.AtomB].Add(B.AtomA);     BondOrder[B.AtomB].Add(O);
	}

	// 纯单环：正多边形 + 六元椅式（环张力优先于理想角，教学近似）。
	bool bSimpleRing = (Molecule.Bonds.Num() == N);
	for (int32 i = 0; i < N && bSimpleRing; ++i) if (Adj[i].Num() != 2) bSimpleRing = false;
	constexpr double BondLen = 1.5;
	if (bSimpleRing)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const double A = 2.0 * PI * i / N;
			const double Z = (N == 6) ? ((i % 2 == 0) ? 0.35 : -0.35) : 0.0;
			Molecule.Atoms[i].Position = FVector(BondLen * FMath::Cos(A), BondLen * FMath::Sin(A), Z);
		}
		return;
	}

	/** 由 VSEPR + 孤对 + 配体电负性 + 原子半径预测键角（不再是硬编码常数）。 */
	auto EffectiveAngle = [&](int32 Center) -> double
	{
		TArray<FString> Ligands;
		for (int32 Nb : Adj[Center]) Ligands.Add(Molecule.Atoms[Nb].Symbol);
		// 隐式氢计入配位数（α碳显式邻接2但还有2个H → 配位4 → sp3 109.47）。
		const int32 ImplicitH = Molecule.Atoms[Center].ImplicitHydrogens;
		for (int32 k = 0; k < ImplicitH; ++k) Ligands.Add(TEXT("H"));
		const int32 Coord = Adj[Center].Num() + ImplicitH;
		if (Coord <= 1) return 180.0;
		return GwsOrganicStructure::PredictBondAngleDeg(Molecule.Atoms[Center].Symbol, Coord, -1, Ligands);
	};

	constexpr double TetrahedralDeg = 109.4712206;

	// 链/分支构象：对已 placed 的父节点，用"局部基 + VSEPR 键角 + 交错二面角"放置子节点。
	// 关键：子方向与"指向父节点的反方向"夹角 = θ（不是与父方向的夹角），
	// 这样 A-B-C 的键角 = θ。二面角按 120° 交错，避免多个子原子共面重叠。
	TArray<bool> Visited; Visited.SetNum(N);
	for (bool& V : Visited) V = false;
	Molecule.Atoms[0].Position = FVector::ZeroVector;
	Visited[0] = true;
	TArray<int32> Queue; Queue.Add(0);
	int32 Head = 0;
	while (Head < Queue.Num())
	{
		const int32 Cur = Queue[Head++];
		const FVector Origin = Molecule.Atoms[Cur].Position;

		// 父方向：已放置邻居中第一个（BFS 的父节点）。Axis = 从父指向中心的反方向。
		FVector ParentDir(1, 0, 0);   // 默认：无父节点时沿 +X
		bool bHasParent = false;
		for (int32 Nb : Adj[Cur]) if (Visited[Nb])
		{
			const FVector D = Origin - Molecule.Atoms[Nb].Position;
			if (D.SizeSquared() > KINDA_SMALL_NUMBER) { ParentDir = D.GetSafeNormal(); bHasParent = true; break; }
		}
		const double Ang = EffectiveAngle(Cur);
		const double Theta = FMath::DegreesToRadians(Ang);

		// 正交基：X=ParentDir，Y/Z 为垂直平面。
		FVector Ref = FMath::Abs(ParentDir.Z) < 0.9 ? FVector(0,0,1) : FVector(0,1,0);
		FVector AxisY = FVector::CrossProduct(Ref, ParentDir).GetSafeNormal();
		FVector AxisZ = FVector::CrossProduct(ParentDir, AxisY).GetSafeNormal();

		int32 Child = 0;
		const int32 TotalChildren = [&](){ int32 C=0; for (int32 Nb:Adj[Cur]) if(!Visited[Nb]) ++C; return C; }();
		for (int32 Next : Adj[Cur])
		{
			if (Visited[Next]) continue;
			Visited[Next] = true;
			FVector Dir;
			if (!bHasParent)
			{
				// 根节点的第一个子原子沿 ParentDir（此时是默认 +X）
				Dir = ParentDir;
			}
			else
			{
				// 与 ParentDir（中心->父）成 Theta 角：dir = cos θ * ParentDir + sin θ * (cosφ*Y + sinφ*Z)
				// 这样 子->中心 与 中心->父 夹角 = 180-θ？否：dir 与 ParentDir 夹角 θ，
				// 而父->中心方向 = -ParentDir，故 父-中心-子 夹角 = 180-θ。
				// 要得到 A-B-C = θ，需 dir 与 (中心->父=ParentDir) 夹角 = 180-θ，
				// 即 dir = -cos θ * ParentDir + sin θ * perp。
				const double Phi = 2.0 * PI * Child / FMath::Max(1, TotalChildren);
				Dir = (ParentDir * (-FMath::Cos(Theta))
					+ AxisY * (FMath::Cos(Phi) * FMath::Sin(Theta))
					+ AxisZ * (FMath::Sin(Phi) * FMath::Sin(Theta))).GetSafeNormal();
			}
			Molecule.Atoms[Next].Position = Origin + Dir * BondLen;
			++Child;
			Queue.Add(Next);
		}
	}

	// 孤立原子分散
	int32 Isolated = 0;
	for (int32 i = 0; i < N; ++i)
	{
		if (!Visited[i])
		{
			Molecule.Atoms[i].Position = FVector(0, Isolated * BondLen, 0);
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
