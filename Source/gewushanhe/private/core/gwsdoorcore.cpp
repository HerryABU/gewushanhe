// Copyright HerryABU. All Rights Reserved.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "core/gwsdoorcore.h"

bool GwsDoorCore::Register(FCore& Core, const FGwsDoorSpec& Spec)
{
	if (Spec.DoorId.IsNone() || Spec.SourceWorldId.IsNone() || Spec.TargetWorldId.IsNone())
	{
		return false;
	}
	if (Spec.Kind == EGwsDoorKind::ShanheScroll && Spec.TargetWorldId != TEXT("lower-world"))
	{
		return false;   // 山河卷只能进下世界
	}
	if (Spec.Kind == EGwsDoorKind::Portal && Spec.Continent.IsEmpty())
	{
		return false;   // 传送门必须声明大洲
	}
	if (Core.Doors.Contains(Spec.DoorId))
	{
		return false;   // 重复 id
	}
	Core.Doors.Add(Spec.DoorId, Spec);
	return true;
}

bool GwsDoorCore::TryGet(const FCore& Core, FName DoorId, FGwsDoorSpec& OutSpec)
{
	if (const FGwsDoorSpec* Found = Core.Doors.Find(DoorId))
	{
		OutSpec = *Found;
		return true;
	}
	return false;
}

bool GwsDoorCore::CanTraverse(const FCore& Core, FName DoorId, FName CurrentWorldId)
{
	const FGwsDoorSpec* Found = Core.Doors.Find(DoorId);
	if (!Found || CurrentWorldId.IsNone())
	{
		return false;
	}
	if (Found->SourceWorldId == CurrentWorldId)
	{
		return true;
	}
	return Found->bBidirectional && Found->TargetWorldId == CurrentWorldId;
}

int32 GwsDoorCore::GetPortalCount(const FCore& Core)
{
	int32 Count = 0;
	for (const TPair<FName, FGwsDoorSpec>& Pair : Core.Doors)
	{
		if (Pair.Value.Kind == EGwsDoorKind::Portal)
		{
			++Count;
		}
	}
	return Count;
}

int32 GwsDoorCore::GetDoorCount(const FCore& Core)
{
	return Core.Doors.Num();
}
