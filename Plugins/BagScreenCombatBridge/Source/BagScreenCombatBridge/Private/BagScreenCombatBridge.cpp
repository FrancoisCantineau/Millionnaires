#include "BagScreenCombatBridge.h"

#include "BagScreenSubsystem.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"

bool UBagScreenCombatBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBagScreenCombatBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBagScreenCombatBridge, STATGROUP_Tickables);
}

void UBagScreenCombatBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UBagScreenSubsystem* Bag = UBagScreenSubsystem::Get(this);
	APawn* User = Bag && Bag->IsOpen() ? Bag->GetUser() : nullptr;
	float Health = 0.f;
	float Max = 0.f;
	if (!User || !UHealthLibrary::GetHealth(User, Health, Max) || Max <= 0.f)
	{
		LastShare = -1.f;
		return;
	}
	const float Share = Health / Max;
	const bool bHit = LastShare >= 0.f && Share < LastShare - HitShare;
	LastShare = Share;
	if (bHit)
	{
		LastShare = -1.f;
		Bag->Close();
	}
}
