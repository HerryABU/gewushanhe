// Copyright HerryABU. All Rights Reserved. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ui/gwsmoleculepage.h"
#include "GwsMoleculeGameMode.generated.h"

/** 分子科普关卡的 GameMode：把分子页面挂到 viewport（含丙酸卤代案例）。 */
UCLASS()
class GEWUSHANHE_API AGwsMoleculeGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AGwsMoleculeGameMode();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
private:
	TSharedPtr<SMoleculePage> Page;
};
