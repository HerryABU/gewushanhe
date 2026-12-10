// Copyright HerryABU. All Rights Reserved.

#include "world/gwsworldroutersubsystem.h"
#include "world/gwsworldregistry.h"

void UGwsWorldRouterSubsystem::SetRegistry(const UGwsWorldRegistry* InRegistry)
{
	Registry = const_cast<UGwsWorldRegistry*>(InRegistry);
}

// 薄壳：路由判定转发到纯 C++ 核心；本类只保留 Registry(UObject) 引用、
// 委托广播与蓝图可见。核心不持有 UObject，UE6 迁移可直接复用。
bool UGwsWorldRouterSubsystem::OpenWorld(FName WorldId, FName EntryPointId, const FGwsTransitionData& TransitionData)
{
	if (!Registry)
	{
		return false;
	}
	const FName PreviousWorldId = RouterCore.CurrentWorldId;
	if (!GwsWorldRouterCore::OpenWorld(RouterCore, Registry->Worlds, WorldId, EntryPointId, TransitionData))
	{
		return false;
	}
	OnWorldLoadRequested.Broadcast(WorldId, EntryPointId);
	OnWorldChanged.Broadcast(PreviousWorldId, RouterCore.CurrentWorldId);
	return true;
}
