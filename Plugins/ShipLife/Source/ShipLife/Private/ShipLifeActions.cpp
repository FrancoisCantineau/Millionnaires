#include "ShipLifeActions.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "ShipLifeDirectorSubsystem.h"
#include "ShipLifeEventDefinition.h"
#include "ShipLifeMarker.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

void UShipLifeAction::Run(UWorld* World, const FShipLifeContext& Context)
{
	RunWorld = World;
	Execute(Context);
}

UWorld* UShipLifeAction::GetWorld() const
{
	return RunWorld.Get();
}

// --- Play sound -------------------------------------------------------------------------------

void UShipLifeAction_PlaySound::Execute_Implementation(const FShipLifeContext& Context)
{
	UWorld* World = GetWorld();
	if (!World || !Sound)
	{
		return;
	}
	const float Volume = FMath::FRandRange(FMath::Min(VolumeRange.X, VolumeRange.Y), FMath::Max(VolumeRange.X, VolumeRange.Y));
	const float Pitch = FMath::FRandRange(FMath::Min(PitchRange.X, PitchRange.Y), FMath::Max(PitchRange.X, PitchRange.Y));
	if (!bAtLocation)
	{
		UGameplayStatics::PlaySound2D(World, Sound, Volume, Pitch);
		return;
	}
	const FVector WorldOffset = Context.Marker ? Context.Marker->GetActorTransform().TransformVector(Offset) : Offset;
	UGameplayStatics::PlaySoundAtLocation(World, Sound, Context.Location + WorldOffset, FRotator::ZeroRotator, Volume, Pitch, 0.f, Attenuation);
}

// --- Broadcast --------------------------------------------------------------------------------

void UShipLifeAction_BroadcastEvent::Execute_Implementation(const FShipLifeContext& Context)
{
	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !EventTag.IsValid())
	{
		return;
	}
	FEventContext Event = FEventContext::Make(EventTag, Context.Marker.Get(), Context.Listener.Get());
	Event.Location = Context.Location;
	Event.WorldTimeSeconds = World->GetTimeSeconds();
	Event.AdditionalTags = AdditionalTags;
	Event.Payload = Payload;
	Bus->Broadcast(EventTag, Event);
}

// --- Marker cue -------------------------------------------------------------------------------

void UShipLifeAction_MarkerCue::Execute_Implementation(const FShipLifeContext& Context)
{
	if (Context.Marker)
	{
		Context.Marker->PlayCue(Cue);
	}
}

// --- Spawn ------------------------------------------------------------------------------------

void UShipLifeAction_SpawnActor::Execute_Implementation(const FShipLifeContext& Context)
{
	UWorld* World = GetWorld();
	UClass* Class = ActorClass.LoadSynchronous();
	if (!World || !Class)
	{
		return;
	}
	const FTransform Base = Context.Marker ? Context.Marker->GetActorTransform() : FTransform(Context.Location);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Spawned = World->SpawnActor<AActor>(Class, RelativeTransform * Base, Params);
	if (Spawned && LifeSpan > 0.f)
	{
		Spawned->SetLifeSpan(LifeSpan);
	}
}

// --- State tag --------------------------------------------------------------------------------

void UShipLifeAction_StateTag::Execute_Implementation(const FShipLifeContext& Context)
{
	UWorld* World = GetWorld();
	UShipLifeDirectorSubsystem* Director = World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
	if (!Director || !Tag.IsValid())
	{
		return;
	}
	if (!bAdd)
	{
		Director->RemoveStateTag(Tag);
		return;
	}
	Director->AddStateTag(Tag);
	if (Duration > 0.f)
	{
		TWeakObjectPtr<UShipLifeDirectorSubsystem> WeakDirector(Director);
		const FGameplayTag ToRemove = Tag;
		FTimerHandle Handle;
		World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateLambda([WeakDirector, ToRemove]()
		{
			if (UShipLifeDirectorSubsystem* Self = WeakDirector.Get())
			{
				Self->RemoveStateTag(ToRemove);
			}
		}), Duration, false);
	}
}

// --- Chain ------------------------------------------------------------------------------------

void UShipLifeAction_TriggerEvent::Execute_Implementation(const FShipLifeContext& Context)
{
	UWorld* World = GetWorld();
	UShipLifeDirectorSubsystem* Director = World ? World->GetSubsystem<UShipLifeDirectorSubsystem>() : nullptr;
	if (!Director || !Event || Event.Get() == Context.Definition.Get())
	{
		return;
	}
	AShipLifeMarker* Marker = (bSameMarker && Context.Marker && (Event->MarkerTags.IsEmpty() || Context.Marker->MarkerTags.HasAny(Event->MarkerTags)))
		? Context.Marker.Get() : nullptr;
	Director->TriggerEvent(Event, Marker, /*bForce*/ true);
}
