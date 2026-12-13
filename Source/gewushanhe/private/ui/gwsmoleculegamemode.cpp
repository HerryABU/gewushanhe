// Copyright HerryABU. All Rights Reserved. SPDX-License-Identifier: AGPL-3.0-or-later
#include "ui/gwsmoleculegamemode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"

AGwsMoleculeGameMode::AGwsMoleculeGameMode()
{
	bStartPlayersAsSpectators = true;
}

void AGwsMoleculeGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (GEngine && GEngine->GameViewport)
	{
		Page = SNew(SMoleculePage);
		GEngine->GameViewport->AddViewportWidgetContent(Page.ToSharedRef(), 10);
	}
}

void AGwsMoleculeGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Page.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Page.ToSharedRef());
	}
	Page.Reset();
	Super::EndPlay(EndPlayReason);
}
