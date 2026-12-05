// Copyright HerryABU. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "gwstypes.h"
#include "gwscardstatemachine.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnGwsCardStateChanged, FName /*CardId*/, EGwsCardCode /*Code*/);

USTRUCT(BlueprintType)
struct FGwsCardRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gws|Card")
	bool bTransformed = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gws|Card")
	FName ActiveCardId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gws|Card")
	EGwsCardCode ActiveCode = EGwsCardCode::NI;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gws|Card")
	EGwsTransformVisibility Visibility = EGwsTransformVisibility::InvisibleToOthers;
};

/**
 * Core transform state machine. Pure UObject: no Actor / World dependency,
 * so it survives the UE6 migration boundary described in requirements 12.9.
 */
UCLASS(BlueprintType)
class GEWUSHANHE_API UGwsCardStateMachine : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Gws|Card")
	bool TryTransform(FName CardId, EGwsCardCode Code);

	UFUNCTION(BlueprintCallable, Category = "Gws|Card")
	bool Revert();

	UFUNCTION(BlueprintCallable, Category = "Gws|Card")
	void Reset();

	UFUNCTION(BlueprintPure, Category = "Gws|Card")
	FGwsCardRuntimeState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Gws|Card")
	bool IsTransformed() const { return State.bTransformed; }

	FOnGwsCardStateChanged OnStateChanged;

private:
	UPROPERTY(VisibleAnywhere, Category = "Gws|Card")
	FGwsCardRuntimeState State;
};
