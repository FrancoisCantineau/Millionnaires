#include "PassageBase.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Core/GameplayEventContext.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PassageSubsystem.h"
#include "Perception/AISense_Hearing.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "Passages"

APassageBase::APassageBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void APassageBase::BeginPlay()
{
	Super::BeginPlay();
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->RegisterPassage(this);
	}
}

void APassageBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->UnregisterPassage(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

void APassageBase::SetPowered(bool bNewPowered)
{
	const bool bWasPowered = IsPowered();
	bPowered = bNewPowered;
	NotifyIfPowerChanged(bWasPowered);
}

void APassageBase::SetOutOfService(FName Source, bool bOutOfService)
{
	const bool bWasPowered = IsPowered();
	if (bOutOfService)
	{
		OutOfServiceSources.Add(Source);
	}
	else
	{
		OutOfServiceSources.Remove(Source);
	}
	NotifyIfPowerChanged(bWasPowered);
}

void APassageBase::NotifyIfPowerChanged(bool bWasPowered)
{
	const bool bIsPowered = IsPowered();
	if (bIsPowered == bWasPowered)
	{
		return;
	}
	OnPowerChanged(bIsPowered);
	BP_OnPowerChanged(bIsPowered);
	NotifyChanged();
}

FName APassageBase::GetPersistentId() const
{
	if (!PassageId.IsNone())
	{
		return PassageId;
	}
	return FName(*UWorld::RemovePIEPrefix(GetPathName()));
}

FText APassageBase::GetPassageName() const
{
	return PassageName.IsEmpty() ? GetDefaultPassageName() : PassageName;
}

FText APassageBase::GetDefaultPassageName() const
{
	return GameText::Get(TEXT("Passages.DefaultName"), LOCTEXT("DefaultName", "Passage"));
}

UPassageSubsystem* APassageBase::GetPassageSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UPassageSubsystem>() : nullptr;
}

const AActor* APassageBase::GetLocalViewer() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

void APassageBase::ReportNoise(const FVector& Location, float Loudness, float Range, AActor* NoiseInstigator, FName Tag) const
{
	if (Loudness <= 0.f || !GetWorld())
	{
		return;
	}
	// The hearing sense wants an instigator; the passage itself stands in when nobody is known.
	AActor* Source = NoiseInstigator ? NoiseInstigator : const_cast<APassageBase*>(this);
	UAISense_Hearing::ReportNoiseEvent(GetWorld(), Location, Loudness, Source, Range, Tag);
}

void APassageBase::PlaySoundAt(USoundBase* Sound, const FVector& Location) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location);
	}
}

void APassageBase::Publish(const FGameplayTag& EventTag, AActor* EventInstigator, float Magnitude) const
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(this);
	if (!Bus)
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, const_cast<APassageBase*>(this), EventInstigator);
	Context.Location = GetActorLocation();
	Context.Name = GetPersistentId();
	Context.Magnitude = Magnitude;
	if (LinkTag.IsValid())
	{
		Context.AdditionalTags.AddTag(LinkTag);
	}
	if (Zone.IsValid())
	{
		Context.AdditionalTags.AddTag(Zone);
	}
	Bus->Broadcast(EventTag, Context);
}

void APassageBase::NotifyChanged()
{
	OnPassageChanged.Broadcast(this);
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->NotifyPassageChanged(this);
	}
}

#undef LOCTEXT_NAMESPACE
