#include "PacingShipLifeBridge.h"

#include "Engine/World.h"
#include "PacingDirectorSubsystem.h"
#include "ShipLifeDirectorSubsystem.h"

bool UPacingShipLifeBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UPacingShipLifeBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPacingDirectorSubsystem* Pacing = Collection.InitializeDependency<UPacingDirectorSubsystem>();
	Super::Initialize(Collection);
	if (Pacing)
	{
		Director = Pacing;
		NudgeHandle = Pacing->OnNudge.AddUObject(this, &UPacingShipLifeBridge::HandleNudge);
	}
}

void UPacingShipLifeBridge::Deinitialize()
{
	if (UPacingDirectorSubsystem* Pacing = Director.Get())
	{
		Pacing->OnNudge.Remove(NudgeHandle);
	}
	Director.Reset();
	Super::Deinitialize();
}

void UPacingShipLifeBridge::HandleNudge(int32 Level, bool& bHandled)
{
	UShipLifeDirectorSubsystem* ShipLife = UShipLifeDirectorSubsystem::Get(GetWorld());
	if (!bHandled && ShipLife)
	{
		bHandled = ShipLife->TriggerRandomEvent();
	}
}
