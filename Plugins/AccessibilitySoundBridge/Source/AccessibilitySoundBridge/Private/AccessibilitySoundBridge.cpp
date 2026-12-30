#include "AccessibilitySoundBridge.h"

#include "Engine/World.h"
#include "SoundCueSubsystem.h"
#include "SoundReactionsSubsystem.h"

void UAccessibilitySoundBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	USoundReactionsSubsystem* Sounds = Collection.InitializeDependency<USoundReactionsSubsystem>();
	Super::Initialize(Collection);
	if (Sounds)
	{
		Sounds->OnSoundHeard.AddUObject(this, &UAccessibilitySoundBridge::HandleSound);
	}
}

void UAccessibilitySoundBridge::Deinitialize()
{
	const UWorld* World = GetWorld();
	if (USoundReactionsSubsystem* Sounds = World ? World->GetSubsystem<USoundReactionsSubsystem>() : nullptr)
	{
		Sounds->OnSoundHeard.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UAccessibilitySoundBridge::HandleSound(FName Id, const AActor* Source, const FVector& Location, bool bPlaced)
{
	if (USoundCueSubsystem* Cues = USoundCueSubsystem::Get(this))
	{
		Cues->ReportSound(Id, Source, Location, bPlaced);
	}
}
