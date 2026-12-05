// Copyright HerryABU. All Rights Reserved.

#include "card/gwscardstatemachine.h"
#include "card/gwscardcodec.h"

bool UGwsCardStateMachine::TryTransform(FName CardId, EGwsCardCode Code)
{
	if (CardId.IsNone())
	{
		return false;
	}

	// Touching the same card again reverts to the base form.
	if (State.bTransformed && State.ActiveCardId == CardId)
	{
		return Revert();
	}

	State.bTransformed = true;
	State.ActiveCardId = CardId;
	State.ActiveCode = Code;
	State.Visibility = GwsCardCodec::GetVisibility(Code);
	OnStateChanged.Broadcast(CardId, Code);
	return true;
}

bool UGwsCardStateMachine::Revert()
{
	if (!State.bTransformed)
	{
		return false;
	}

	const FName PreviousCardId = State.ActiveCardId;
	State.bTransformed = false;
	State.ActiveCardId = NAME_None;
	State.Visibility = EGwsTransformVisibility::InvisibleToOthers;
	OnStateChanged.Broadcast(PreviousCardId, State.ActiveCode);
	return true;
}

void UGwsCardStateMachine::Reset()
{
	State = FGwsCardRuntimeState();
}
