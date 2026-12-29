#include "PlayerHUDProvider.h"

#include "Engine/World.h"
#include "PlayerHUDSubsystem.h"

bool UPlayerHUDProvider::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

UPlayerHUDSubsystem* UPlayerHUDProvider::GetHUD() const
{
	return UPlayerHUDSubsystem::Get(this);
}

void UPlayerHUDProvider::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPlayerHUDSubsystem* HUD = GetHUD())
	{
		HUD->OnGather.AddUObject(this, &UPlayerHUDProvider::GatherHUD);
	}
}

void UPlayerHUDProvider::Deinitialize()
{
	if (UPlayerHUDSubsystem* HUD = GetHUD())
	{
		HUD->OnGather.RemoveAll(this);
	}
	Super::Deinitialize();
}
