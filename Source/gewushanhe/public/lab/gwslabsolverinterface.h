// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "gwslabtypes.h"
#include "gwslabsolverinterface.generated.h"

UINTERFACE(MinimalAPI)
class UGwsLabSolverInterface : public UInterface
{
	GENERATED_BODY()
};

/** Registration contract for deterministic lab solvers. */
class GEWUSHANHE_API IGwsLabSolverInterface
{
	GENERATED_BODY()

public:
	virtual FGwsLabResult Solve(const FGwsLabParameters& Parameters) const = 0;
	virtual FString GetSolverVersion() const = 0;
	virtual EGwsSimMode GetSupportedMode() const = 0;
};
