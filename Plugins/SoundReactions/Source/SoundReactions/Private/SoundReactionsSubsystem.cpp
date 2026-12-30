#include "SoundReactionsSubsystem.h"

#include "SoundReactionSet.h"
#include "SoundReactionsLog.h"
#include "SoundReactionsSettings.h"

#include "Components/AudioComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GameplayEventContext.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/Level.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

bool USoundReactionsSubsystem::bDebugDraw = false;

namespace SoundReactionsPrivate
{
	/** Loops, intervals and the choice of the nearest voices do not need every frame. */
	constexpr float SlowInterval = 0.1f;
	constexpr float AreaInterval = 0.5f;
	/** A loop quieter than this is as good as silent. */
	constexpr float HeardLoopVolume = 0.05f;
	constexpr float LoopFadeSeconds = 0.35f;
	/** A jump faster than this between two updates is a teleport, not a speed (cm/s). */
	constexpr float TeleportSpeed = 10000.f;
	constexpr float SilentLandingSpeed = 200.f;
	constexpr float LoudLandingSpeed = 900.f;
	constexpr int32 MaxDebugLines = 14;
	const FName ReverbTag(TEXT("SoundReactionsArea"));

	/** A native class is always in memory: not found = its plugin is disabled, nothing to load. */
	UClass* ResolveClass(const TSoftClassPtr<UObject>& Soft)
	{
		if (Soft.IsNull())
		{
			return nullptr;
		}
		if (UClass* Loaded = Soft.Get())
		{
			return Loaded;
		}
		return Soft.ToString().StartsWith(TEXT("/Script/")) ? nullptr : Soft.LoadSynchronous();
	}

	/** Actor is a Class, or carries a component of that class. */
	bool IsOrHas(const AActor* Actor, const UClass* Class)
	{
		if (!Actor || !Class)
		{
			return false;
		}
		return Actor->IsA(Class) || (Class->IsChildOf(UActorComponent::StaticClass())
			&& Actor->FindComponentByClass(const_cast<UClass*>(Class)) != nullptr);
	}

	/** Result of a function without parameter returning a number, a bool or an enum. */
	float CallNumberFunction(UObject* Object, FName Name)
	{
		UFunction* Function = Object && !Name.IsNone() ? Object->FindFunction(Name) : nullptr;
		FProperty* Return = Function ? Function->GetReturnProperty() : nullptr;
		if (!Return || Function->NumParms != 1)
		{
			return 0.f;
		}
		FStructOnScope Params(Function);
		Object->ProcessEvent(Function, Params.GetStructMemory());
		const void* Value = Return->ContainerPtrToValuePtr<void>(Params.GetStructMemory());
		if (const FBoolProperty* Bool = CastField<FBoolProperty>(Return))
		{
			return Bool->GetPropertyValue(Value) ? 1.f : 0.f;
		}
		if (const FEnumProperty* Enum = CastField<FEnumProperty>(Return))
		{
			return static_cast<float>(Enum->GetUnderlyingProperty()->GetSignedIntPropertyValue(Value));
		}
		if (const FNumericProperty* Number = CastField<FNumericProperty>(Return))
		{
			return Number->IsFloatingPoint()
				? static_cast<float>(Number->GetFloatingPointPropertyValue(Value))
				: static_cast<float>(Number->GetSignedIntPropertyValue(Value));
		}
		return 0.f;
	}

	float RandomIn(const FVector2D& Range)
	{
		return static_cast<float>(FMath::FRandRange(FMath::Min(Range.X, Range.Y), FMath::Max(Range.X, Range.Y)));
	}

	float LerpRange(const FVector2D& Range, float Alpha)
	{
		return static_cast<float>(FMath::Lerp(Range.X, Range.Y, static_cast<double>(Alpha)));
	}

	USceneComponent* GetAttachPoint(UObject* Object, AActor* Actor)
	{
		if (USceneComponent* Scene = Cast<USceneComponent>(Object))
		{
			return Scene;
		}
		return Actor ? Actor->GetRootComponent() : nullptr;
	}

	FAutoConsoleCommandWithWorldAndArgs GDebugCommand(
		TEXT("sounds.debug"),
		TEXT("Shows the names of the sounds being started and the voices around: sounds.debug [0/1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			USoundReactionsSubsystem::bDebugDraw = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !USoundReactionsSubsystem::bDebugDraw;
		}));

	FAutoConsoleCommandWithWorldAndArgs GListCommand(
		TEXT("sounds.list"),
		TEXT("Lists every event reaction, voice and slot default in the log."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>&, UWorld* World)
		{
			if (const USoundReactionsSubsystem* Sounds = USoundReactionsSubsystem::Get(World))
			{
				Sounds->LogContents();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GPlayCommand(
		TEXT("sounds.play"),
		TEXT("Plays an event reaction or a voice 3 m in front of the player: sounds.play Id"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			USoundReactionsSubsystem* Sounds = USoundReactionsSubsystem::Get(World);
			const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
			if (!Sounds || !Player || Args.Num() == 0)
			{
				return;
			}
			FVector Eyes;
			FRotator Look;
			Player->GetPlayerViewPoint(Eyes, Look);
			const bool bPlayed = Sounds->PlayById(FName(*Args[0]), Eyes + Look.Vector() * 300.f);
			UE_LOG(LogSoundReactions, Display, TEXT("sounds.play %s: %s"), *Args[0], bPlayed ? TEXT("played") : TEXT("unknown or without sound"));
		}));

	FAutoConsoleCommandWithWorldAndArgs GMuteCommand(
		TEXT("sounds.mute"),
		TEXT("Silences a reaction or a voice until the level changes: sounds.mute Id [0/1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			USoundReactionsSubsystem* Sounds = USoundReactionsSubsystem::Get(World);
			if (Sounds && Args.Num() > 0)
			{
				Sounds->SetMuted(FName(*Args[0]), Args.Num() < 2 || FCString::Atoi(*Args[1]) != 0);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GDistanceCommand(
		TEXT("sounds.distance"),
		TEXT("How far a voice is heard, until the level changes: sounds.distance Id Centimetres (0 = off)"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			USoundReactionsSubsystem* Sounds = USoundReactionsSubsystem::Get(World);
			if (Sounds && Args.Num() > 1)
			{
				Sounds->SetVoiceDistance(FName(*Args[0]), FCString::Atof(*Args[1]));
			}
		}));
}

// ---- Lifetime ---------------------------------------------------------------------------------

bool USoundReactionsSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool USoundReactionsSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

USoundReactionsSubsystem* USoundReactionsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<USoundReactionsSubsystem>() : nullptr;
}

TStatId USoundReactionsSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USoundReactionsSubsystem, STATGROUP_Tickables);
}

void USoundReactionsSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	StartTime = InWorld.GetTimeSeconds();
	LoadSets();
	if (Events.Num() + Voices.Num() + Slots.Num() + Areas.Num() == 0)
	{
		return;
	}
	SubscribeToEvents();

	// World subsystems begin play before the actors: slots read in BeginPlay are already filled.
	if (Voices.Num() + Slots.Num() > 0)
	{
		for (TActorIterator<AActor> It(&InWorld); It; ++It)
		{
			ScanActor(*It);
		}
		ActorSpawnedHandle = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &USoundReactionsSubsystem::HandleActorSpawned));
		LevelAddedHandle = FWorldDelegates::LevelAddedToWorld.AddUObject(this, &USoundReactionsSubsystem::HandleLevelAdded);
	}
}

void USoundReactionsSubsystem::Deinitialize()
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
	}
	FWorldDelegates::LevelAddedToWorld.Remove(LevelAddedHandle);

	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();

	for (FSpeaker& Speaker : Speakers)
	{
		if (UAudioComponent* Loop = Speaker.Loop.Get())
		{
			Loop->Stop();
		}
	}
	Speakers.Reset();
	AreaResolver = nullptr;
	Super::Deinitialize();
}

void USoundReactionsSubsystem::LoadSets()
{
	const USoundReactionsSettings* Settings = GetDefault<USoundReactionsSettings>();
	VoiceDistances = Settings->VoiceDistances;
	for (const TSoftObjectPtr<USoundReactionSet>& Soft : Settings->Sets)
	{
		const USoundReactionSet* Set = Soft.LoadSynchronous();
		if (!Set)
		{
			if (!Soft.IsNull())
			{
				UE_LOG(LogSoundReactions, Warning, TEXT("Sound set %s not found: its sounds are silent."), *Soft.ToString());
			}
			continue;
		}
		Events.Append(Set->Events);
		Voices.Append(Set->Voices);
		Areas.Append(Set->Areas);
		if (Settings->bFillEmptySlots)
		{
			Slots.Append(Set->SlotDefaults);
		}
	}
	for (const FSoundActorVoice& Voice : Voices)
	{
		VoiceClasses.Add(SoundReactionsPrivate::ResolveClass(Voice.TargetClass));
		VoiceExceptClasses.Add(SoundReactionsPrivate::ResolveClass(Voice.ExceptClass));
	}
	for (const FSoundEventReaction& Reaction : Events)
	{
		EventExceptClasses.Add(SoundReactionsPrivate::ResolveClass(Reaction.ExceptClass));
	}
	for (const FSoundSlotDefault& Slot : Slots)
	{
		SlotClasses.Add(SoundReactionsPrivate::ResolveClass(Slot.TargetClass));
	}
	PlayingByEvent.SetNum(Events.Num());
	LastPlayedByEvent.Init(-1.0e9, Events.Num());
}

void USoundReactionsSubsystem::SubscribeToEvents()
{
	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	// One subscription per tag, however many reactions listen to it.
	TMap<FGameplayTag, TArray<int32>> Exact;
	TMap<FGameplayTag, TArray<int32>> WithChildren;
	for (int32 Index = 0; Index < Events.Num(); ++Index)
	{
		// Invalid when the plugin that owns the tag is disabled.
		if (Events[Index].EventTag.IsValid() && !Events[Index].Sound.IsEmpty())
		{
			(Events[Index].bIncludeChildTags ? WithChildren : Exact).FindOrAdd(Events[Index].EventTag).Add(Index);
		}
	}
	const auto Subscribe = [this, Bus](const TMap<FGameplayTag, TArray<int32>>& ByTag, bool bChildren)
	{
		for (const TPair<FGameplayTag, TArray<int32>>& Pair : ByTag)
		{
			TArray<int32> Indices = Pair.Value;
			BusHandles.Emplace(Pair.Key, Bus->SubscribeNative(Pair.Key, this, [this, Indices](const FEventContext& Context)
			{
				HandleEvent(Indices, Context);
			}, bChildren));
		}
	};
	Subscribe(Exact, false);
	Subscribe(WithChildren, true);
}

// ---- Actors -----------------------------------------------------------------------------------

void USoundReactionsSubsystem::HandleActorSpawned(AActor* Actor)
{
	ScanActor(Actor);
}

void USoundReactionsSubsystem::HandleLevelAdded(ULevel* Level, UWorld* World)
{
	if (!Level || World != GetWorld())
	{
		return;
	}
	for (AActor* Actor : Level->Actors)
	{
		ScanActor(Actor);
	}
}

void USoundReactionsSubsystem::RefreshActor(AActor* Actor)
{
	ScanActor(Actor);
}

void USoundReactionsSubsystem::ScanActor(AActor* Actor)
{
	const FName Ignore = GetDefault<USoundReactionsSettings>()->IgnoreActorTag;
	if (!IsValid(Actor) || (!Ignore.IsNone() && Actor->ActorHasTag(Ignore)))
	{
		return;
	}
	ConsiderObject(Actor, Actor);
	TInlineComponentArray<UActorComponent*> Components(Actor);
	for (UActorComponent* Component : Components)
	{
		if (IsValid(Component))
		{
			ConsiderObject(Component, Actor);
		}
	}
}

const USoundReactionsSubsystem::FClassMatch& USoundReactionsSubsystem::GetClassMatch(UClass* Class)
{
	if (const FClassMatch* Known = ClassMatches.Find(Class))
	{
		return *Known;
	}
	FClassMatch Match;
	for (int32 Index = 0; Index < SlotClasses.Num(); ++Index)
	{
		const UClass* Wanted = SlotClasses[Index].Get();
		if (Wanted && Class->IsChildOf(Wanted) && Slots[Index].Sounds.Num() > 0)
		{
			Match.Slots.Add(Index);
		}
	}
	for (int32 Index = 0; Index < VoiceClasses.Num(); ++Index)
	{
		const UClass* Wanted = VoiceClasses[Index].Get();
		if (Wanted && Class->IsChildOf(Wanted))
		{
			Match.Voices.Add(Index);
		}
	}
	return ClassMatches.Add(Class, MoveTemp(Match));
}

void USoundReactionsSubsystem::ConsiderObject(UObject* Object, AActor* Actor)
{
	const FClassMatch& Match = GetClassMatch(Object->GetClass());
	for (const int32 SlotIndex : Match.Slots)
	{
		FillSlot(Object, Slots[SlotIndex]);
	}
	for (const int32 VoiceIndex : Match.Voices)
	{
		if (SoundReactionsPrivate::IsOrHas(Actor, VoiceExceptClasses[VoiceIndex].Get()))
		{
			continue;
		}
		const bool bKnown = Speakers.ContainsByPredicate([Object, VoiceIndex](const FSpeaker& Speaker)
		{
			return Speaker.VoiceIndex == VoiceIndex && Speaker.Object.Get() == Object;
		});
		if (!bKnown)
		{
			FSpeaker& Speaker = Speakers.AddDefaulted_GetRef();
			Speaker.VoiceIndex = VoiceIndex;
			Speaker.Object = Object;
			Speaker.Actor = Actor;
		}
	}
}

void USoundReactionsSubsystem::FillSlot(UObject* Object, const FSoundSlotDefault& Slot) const
{
	FProperty* Property = Object->GetClass()->FindPropertyByName(Slot.Property);
	if (!Property)
	{
		UE_LOG(LogSoundReactions, Verbose, TEXT("%s has no property %s."), *Object->GetClass()->GetName(), *Slot.Property.ToString());
		return;
	}
	const auto HoldsSounds = [](const FObjectProperty* Candidate)
	{
		return Candidate && Candidate->PropertyClass && Candidate->PropertyClass->IsChildOf(USoundBase::StaticClass());
	};
	if (const FObjectProperty* Single = CastField<FObjectProperty>(Property))
	{
		if (HoldsSounds(Single) && !Single->GetObjectPropertyValue_InContainer(Object))
		{
			USoundBase* Sound = Slot.Sounds[FMath::RandHelper(Slot.Sounds.Num())];
			if (Sound && Sound->IsA(Single->PropertyClass))
			{
				Single->SetObjectPropertyValue_InContainer(Object, Sound);
			}
		}
		return;
	}
	if (const FArrayProperty* Array = CastField<FArrayProperty>(Property))
	{
		const FObjectProperty* Inner = CastField<FObjectProperty>(Array->Inner);
		FScriptArrayHelper_InContainer Helper(Array, Object);
		if (HoldsSounds(Inner) && Helper.Num() == 0)
		{
			for (USoundBase* Sound : Slot.Sounds)
			{
				if (Sound && Sound->IsA(Inner->PropertyClass))
				{
					Inner->SetObjectPropertyValue(Helper.GetRawPtr(Helper.AddValue()), Sound);
				}
			}
		}
	}
}

// ---- Events -----------------------------------------------------------------------------------

void USoundReactionsSubsystem::HandleEvent(const TArray<int32>& Indices, const FEventContext& Context)
{
	const UWorld* World = GetWorld();
	if (!World || World->GetTimeSeconds() - StartTime < GetDefault<USoundReactionsSettings>()->QuietStartSeconds)
	{
		return;
	}
	UpdateListener();
	const double Now = World->GetTimeSeconds();
	for (const int32 Index : Indices)
	{
		const FSoundEventReaction& Reaction = Events[Index];
		if (Muted.Contains(Reaction.Id)
			|| Now - LastPlayedByEvent[Index] < Reaction.Cooldown
			|| !Context.AdditionalTags.HasAll(Reaction.RequiredTags)
			|| (!Reaction.RequiredName.IsNone() && Reaction.RequiredName != Context.Name)
			|| SoundReactionsPrivate::IsOrHas(Context.Sender.Get(), EventExceptClasses[Index].Get()))
		{
			continue;
		}
		if (!Reaction.RequiredMagnitude.IsZero()
			&& (Context.Magnitude < Reaction.RequiredMagnitude.X || Context.Magnitude > Reaction.RequiredMagnitude.Y))
		{
			continue;
		}

		AActor* Sender = Context.Sender.Get();
		FVector Location = Context.Location;
		bool bHasPlace = !Location.IsZero();
		if (!bHasPlace && Sender)
		{
			Location = Sender->GetActorLocation();
			bHasPlace = true;
		}
		const bool bNeedsPlace = Reaction.Placement == ESoundReactionPlacement::AtEvent || Reaction.Placement == ESoundReactionPlacement::OnSender;
		if (bNeedsPlace)
		{
			if (!bHasPlace && !Reaction.bListenerWhenNoPlace)
			{
				continue;
			}
			if (bHasPlace && Reaction.MaxDistance > 0.f && bHasListener
				&& FVector::DistSquared(Location, ListenerLocation) > FMath::Square(Reaction.MaxDistance))
			{
				continue;
			}
		}
		if (Reaction.Chance < 1.f && FMath::FRand() > Reaction.Chance)
		{
			continue;
		}

		float VolumeScale = 1.f;
		if (Reaction.MagnitudeToVolume.X != Reaction.MagnitudeToVolume.Y)
		{
			const double Alpha = (Context.Magnitude - Reaction.MagnitudeToVolume.X) / (Reaction.MagnitudeToVolume.Y - Reaction.MagnitudeToVolume.X);
			VolumeScale = FMath::Lerp(0.25f, 1.f, static_cast<float>(FMath::Clamp(Alpha, 0.0, 1.0)));
		}
		LastPlayedByEvent[Index] = Now;

		TWeakObjectPtr<AActor> WeakSender = Sender;
		if (Reaction.Delay > 0.f)
		{
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this,
				[this, Index, WeakSender, Location, bHasPlace, VolumeScale]()
				{
					PlayEvent(Index, WeakSender, Location, bHasPlace, VolumeScale);
				}), Reaction.Delay, false);
		}
		else
		{
			PlayEvent(Index, WeakSender, Location, bHasPlace, VolumeScale);
		}
	}
}

void USoundReactionsSubsystem::PlayEvent(int32 Index, TWeakObjectPtr<AActor> Sender, FVector Location, bool bHasPlace, float VolumeScale)
{
	const FSoundEventReaction& Reaction = Events[Index];
	TArray<TWeakObjectPtr<UAudioComponent>>& Playing = PlayingByEvent[Index];
	Playing.RemoveAllSwap([](const TWeakObjectPtr<UAudioComponent>& Audio) { return !Audio.IsValid() || !Audio->IsPlaying(); });
	if (Playing.Num() >= Reaction.MaxAtOnce)
	{
		return;
	}

	UAudioComponent* Audio = nullptr;
	AActor* SenderActor = Sender.Get();
	const bool bIn2D = Reaction.Placement == ESoundReactionPlacement::Listener
		|| (Reaction.Placement != ESoundReactionPlacement::Distant && !bHasPlace);
	if (Reaction.Placement == ESoundReactionPlacement::OnSender && SenderActor && SenderActor->GetRootComponent())
	{
		Audio = PlayAttached(Reaction.Sound, SenderActor->GetRootComponent(), VolumeScale, 1.f, 0.f, false, Reaction.Id);
	}
	else if (USoundBase* Sound = PickSound(Reaction.Sound))
	{
		const float Volume = SoundReactionsPrivate::RandomIn(Reaction.Sound.Volume) * VolumeScale * GetDefault<USoundReactionsSettings>()->MasterVolume;
		const float Pitch = SoundReactionsPrivate::RandomIn(Reaction.Sound.Pitch);
		if (bIn2D)
		{
			Audio = UGameplayStatics::SpawnSound2D(this, Sound, Volume, Pitch);
		}
		else
		{
			if (Reaction.Placement == ESoundReactionPlacement::Distant)
			{
				UpdateListener();
				const FVector Direction = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
				Location = ListenerLocation + Direction * SoundReactionsPrivate::RandomIn(Reaction.DistantRange);
			}
			Audio = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, Reaction.Sound.Attenuation);
		}
		AddDebugLine(FString::Printf(TEXT("%s  %s"), *Reaction.Id.ToString(), *Sound->GetName()));
	}
	if (Audio)
	{
		Playing.Add(Audio);
		const bool bFollows = Reaction.Placement == ESoundReactionPlacement::OnSender && SenderActor;
		OnSoundHeard.Broadcast(Reaction.Id, SenderActor, bFollows ? SenderActor->GetActorLocation() : Location, !bIn2D);
	}
}

bool USoundReactionsSubsystem::PlayById(FName Id, FVector Location)
{
	const int32 EventIndex = Events.IndexOfByPredicate([Id](const FSoundEventReaction& Reaction) { return Reaction.Id == Id; });
	if (EventIndex != INDEX_NONE && !Events[EventIndex].Sound.IsEmpty())
	{
		PlayEvent(EventIndex, nullptr, Location, true, 1.f);
		return true;
	}
	const FSoundActorVoice* Voice = Voices.FindByPredicate([Id](const FSoundActorVoice& Candidate) { return Candidate.Id == Id; });
	USoundBase* Sound = Voice ? PickSound(Voice->Sound) : nullptr;
	if (!Sound)
	{
		return false;
	}
	UAudioComponent* Audio = UGameplayStatics::SpawnSoundAtLocation(this, Sound, Location, FRotator::ZeroRotator,
		SoundReactionsPrivate::RandomIn(Voice->Sound.Volume) * GetDefault<USoundReactionsSettings>()->MasterVolume,
		SoundReactionsPrivate::RandomIn(Voice->Sound.Pitch), 0.f, Voice->Sound.Attenuation);
	if (Audio && Voice->Mode == ESoundVoiceMode::Loop)
	{
		Audio->FadeOut(5.f, 0.f); // a sample: a loop would never stop
	}
	return Audio != nullptr;
}

// ---- Tick -------------------------------------------------------------------------------------

void USoundReactionsSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AreaTimer -= DeltaTime;
	if (AreaTimer <= 0.f)
	{
		AreaTimer = SoundReactionsPrivate::AreaInterval;
		UpdateListener();
		UpdateArea();
	}

	SlowTimer += DeltaTime;
	const bool bSlow = SlowTimer >= SoundReactionsPrivate::SlowInterval;
	if (bSlow && Speakers.Num() > 0)
	{
		UpdateListener();
		ChooseAudible();
	}
	for (FSpeaker& Speaker : Speakers)
	{
		// Footsteps follow every frame, or their rhythm would stutter.
		const bool bStride = Voices[Speaker.VoiceIndex].Mode == ESoundVoiceMode::Stride;
		if (bStride || bSlow)
		{
			UpdateSpeaker(Speaker, bStride ? DeltaTime : SlowTimer);
		}
	}
	if (bSlow)
	{
		SlowTimer = 0.f;
	}
	if (bDebugDraw)
	{
		DrawDebug();
	}
}

void USoundReactionsSubsystem::UpdateListener()
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	bHasListener = Player != nullptr;
	if (Player)
	{
		FRotator Look;
		Player->GetPlayerViewPoint(ListenerLocation, Look);
	}
}

void USoundReactionsSubsystem::SetAreaResolver(TFunction<FGameplayTag(const FVector&)> Resolver)
{
	AreaResolver = MoveTemp(Resolver);
	AreaTimer = 0.f;
}

void USoundReactionsSubsystem::UpdateArea()
{
	if (!AreaResolver || !bHasListener || Areas.Num() == 0)
	{
		return;
	}
	const FGameplayTag Now = AreaResolver(ListenerLocation);
	if (Now == ListenerArea)
	{
		return;
	}
	ListenerArea = Now;

	const FSoundArea* Best = nullptr;
	for (const FSoundArea& Area : Areas)
	{
		// The most precise tag is the longest of those that contain the listener's area.
		if (Area.Area.IsValid() && Now.IsValid() && Now.MatchesTag(Area.Area)
			&& (!Best || Area.Area.MatchesTag(Best->Area)))
		{
			Best = &Area;
		}
	}
	AreaFloor = Best ? Best->FloorSurface : NAME_None;
	if (Best && Best->Reverb)
	{
		UGameplayStatics::ActivateReverbEffect(this, Best->Reverb, SoundReactionsPrivate::ReverbTag, 0.f, Best->ReverbVolume, 1.5f);
		bReverbActive = true;
	}
	else if (bReverbActive)
	{
		UGameplayStatics::DeactivateReverbEffect(this, SoundReactionsPrivate::ReverbTag);
		bReverbActive = false;
	}
}

void USoundReactionsSubsystem::ChooseAudible()
{
	Speakers.RemoveAllSwap([](const FSpeaker& Speaker) { return !Speaker.Object.IsValid() || !Speaker.Actor.IsValid(); });

	const APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* LocalPawn = Player ? Player->GetPawn() : nullptr;

	TArray<TArray<int32, TInlineAllocator<16>>> Candidates;
	Candidates.SetNum(Voices.Num());
	for (int32 Index = 0; Index < Speakers.Num(); ++Index)
	{
		FSpeaker& Speaker = Speakers[Index];
		Speaker.bAudible = false;
		const FSoundActorVoice& Voice = Voices[Speaker.VoiceIndex];
		if (!bHasListener || Muted.Contains(Voice.Id) || (Voice.bLocalPlayerOnly && Speaker.Actor.Get() != LocalPawn))
		{
			continue;
		}
		const USceneComponent* Place = SoundReactionsPrivate::GetAttachPoint(Speaker.Object.Get(), Speaker.Actor.Get());
		if (!Place)
		{
			continue;
		}
		Speaker.Distance = static_cast<float>(FVector::Dist(Place->GetComponentLocation(), ListenerLocation));
		if (Voice.bLocalPlayerOnly || Speaker.Distance <= GetAudibleDistance(Voice))
		{
			Candidates[Speaker.VoiceIndex].Add(Index);
		}
	}
	for (int32 VoiceIndex = 0; VoiceIndex < Candidates.Num(); ++VoiceIndex)
	{
		TArray<int32, TInlineAllocator<16>>& List = Candidates[VoiceIndex];
		List.Sort([this](int32 A, int32 B) { return Speakers[A].Distance < Speakers[B].Distance; });
		const int32 Count = FMath::Min(List.Num(), Voices[VoiceIndex].MaxAtOnce);
		for (int32 Rank = 0; Rank < Count; ++Rank)
		{
			Speakers[List[Rank]].bAudible = true;
		}
	}
}

float USoundReactionsSubsystem::GetForcedDistance(const FSoundActorVoice& Voice) const
{
	const float* Override = VoiceDistances.Find(Voice.Id);
	return Override ? *Override : Voice.AudibleDistance;
}

float USoundReactionsSubsystem::GetAudibleDistance(const FSoundActorVoice& Voice) const
{
	if (const float* Override = VoiceDistances.Find(Voice.Id))
	{
		return *Override > 0.f ? *Override : -1.f;
	}
	if (Voice.AudibleDistance > 0.f)
	{
		return Voice.AudibleDistance;
	}
	if (Voice.Sound.Attenuation)
	{
		return Voice.Sound.Attenuation->Attenuation.GetMaxDimension();
	}
	const USoundBase* First = Voice.Sound.Sounds.Num() > 0 ? Voice.Sound.Sounds[0].Get() : nullptr;
	return First ? First->GetMaxDistance() : -1.f;
}

float USoundReactionsSubsystem::ReadValue(const FSpeaker& Speaker, const FSoundActorVoice& Voice) const
{
	float Raw = 1.f;
	switch (Voice.Value.Kind)
	{
	case ESoundValueKind::Speed:
		Raw = Speaker.Speed;
		break;
	case ESoundValueKind::Function:
		Raw = SoundReactionsPrivate::CallNumberFunction(Speaker.Object.Get(), Voice.Value.Function);
		break;
	default:
		return 1.f;
	}
	const double Span = Voice.Value.Range.Y - Voice.Value.Range.X;
	if (FMath::IsNearlyZero(Span))
	{
		return Raw > Voice.Value.Range.X ? 1.f : 0.f;
	}
	return static_cast<float>(FMath::Clamp((Raw - Voice.Value.Range.X) / Span, 0.0, 1.0));
}

void USoundReactionsSubsystem::UpdateSpeaker(FSpeaker& Speaker, float DeltaTime)
{
	AActor* Actor = Speaker.Actor.Get();
	UObject* Object = Speaker.Object.Get();
	if (!Actor || !Object || DeltaTime <= 0.f)
	{
		return;
	}
	const FSoundActorVoice& Voice = Voices[Speaker.VoiceIndex];
	if (!Speaker.bAudible)
	{
		if (UAudioComponent* Loop = Speaker.Loop.Get())
		{
			Loop->FadeOut(SoundReactionsPrivate::LoopFadeSeconds, 0.f);
			Speaker.Loop.Reset();
		}
		Speaker.Volume = 0.f;
		Speaker.bMoved = false;
		Speaker.bFalling = false;
		Speaker.FallSpeed = 0.f;
		return;
	}

	// Speed: pawns know theirs; trains and doors are moved by hand and report none.
	const FVector Location = Actor->GetActorLocation();
	if (Actor->IsA<APawn>())
	{
		Speaker.Speed = static_cast<float>(Actor->GetVelocity().Size());
	}
	else if (Speaker.bMoved)
	{
		const float Measured = static_cast<float>(FVector::Dist(Location, Speaker.LastLocation)) / DeltaTime;
		if (Measured < SoundReactionsPrivate::TeleportSpeed)
		{
			Speaker.Speed = FMath::FInterpTo(Speaker.Speed, Measured, DeltaTime, 6.f);
		}
	}
	Speaker.LastLocation = Location;
	Speaker.bMoved = true;

	const float Value = ReadValue(Speaker, Voice);
	switch (Voice.Mode)
	{
	case ESoundVoiceMode::Loop:
		UpdateLoop(Speaker, Voice, Value, DeltaTime);
		break;
	case ESoundVoiceMode::Stride:
		UpdateStride(Speaker, Voice, Value, DeltaTime);
		break;
	case ESoundVoiceMode::Interval:
	{
		if (Value <= Voice.SilentBelow)
		{
			return;
		}
		if (Speaker.TimeLeft < 0.f)
		{
			// First time: anywhere in the interval, or all the nests of a room breathe together.
			Speaker.TimeLeft = FMath::FRandRange(0.f, static_cast<float>(FMath::Max(Voice.Interval.X, Voice.Interval.Y)));
		}
		Speaker.TimeLeft -= DeltaTime;
		if (Speaker.TimeLeft <= 0.f)
		{
			Speaker.TimeLeft = FMath::Max(0.05f, SoundReactionsPrivate::RandomIn(Voice.Interval) * FMath::Lerp(1.f, Voice.IntervalAtFullValue, Value));
			if (PlayAttached(Voice.Sound, SoundReactionsPrivate::GetAttachPoint(Object, Actor),
				SoundReactionsPrivate::LerpRange(Voice.VolumeByValue, Value), SoundReactionsPrivate::LerpRange(Voice.PitchByValue, Value),
				GetForcedDistance(Voice), Voice.bLocalPlayerOnly, Voice.Id))
			{
				ReportVoice(Speaker, Voice);
			}
		}
		break;
	}
	default:
		break;
	}
}

void USoundReactionsSubsystem::UpdateLoop(FSpeaker& Speaker, const FSoundActorVoice& Voice, float Value, float DeltaTime)
{
	const float Wanted = Value > Voice.SilentBelow ? SoundReactionsPrivate::LerpRange(Voice.VolumeByValue, Value) : 0.f;
	Speaker.Volume = FMath::FInterpConstantTo(Speaker.Volume, Wanted, DeltaTime, 1.f / SoundReactionsPrivate::LoopFadeSeconds);

	UAudioComponent* Loop = Speaker.Loop.Get();
	if (Speaker.Volume <= 0.01f)
	{
		if (Loop && Wanted <= 0.f)
		{
			Loop->Stop();
			Speaker.Loop.Reset();
		}
		return;
	}
	const float Pitch = SoundReactionsPrivate::LerpRange(Voice.PitchByValue, Value);
	if (!Loop)
	{
		Loop = PlayAttached(Voice.Sound, SoundReactionsPrivate::GetAttachPoint(Speaker.Object.Get(), Speaker.Actor.Get()),
			Speaker.Volume, Pitch, GetForcedDistance(Voice), Voice.bLocalPlayerOnly, Voice.Id);
		Speaker.Loop = Loop;
		return;
	}
	if (Speaker.Volume > SoundReactionsPrivate::HeardLoopVolume)
	{
		ReportVoice(Speaker, Voice);
	}
	Loop->SetVolumeMultiplier(FMath::Max(0.001f, Speaker.Volume * static_cast<float>(Voice.Sound.Volume.Y) * GetDefault<USoundReactionsSettings>()->MasterVolume));
	Loop->SetPitchMultiplier(FMath::Max(0.05f, Pitch));
}

void USoundReactionsSubsystem::UpdateStride(FSpeaker& Speaker, const FSoundActorVoice& Voice, float Value, float DeltaTime)
{
	AActor* Actor = Speaker.Actor.Get();
	const ACharacter* Character = Cast<ACharacter>(Actor);
	const UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	USceneComponent* Place = SoundReactionsPrivate::GetAttachPoint(Speaker.Object.Get(), Actor);
	const float Stride = FMath::Max(10.f, SoundReactionsPrivate::LerpRange(Voice.StrideLength, Value));

	if (Movement)
	{
		if (Movement->IsFalling())
		{
			Speaker.bFalling = true;
			Speaker.FallSpeed = FMath::Max(Speaker.FallSpeed, static_cast<float>(-Movement->Velocity.Z));
			return;
		}
		if (Speaker.bFalling)
		{
			if (Movement->IsMovingOnGround() && Speaker.FallSpeed > SoundReactionsPrivate::SilentLandingSpeed && !Voice.Landing.IsEmpty())
			{
				const float Loud = FMath::GetMappedRangeValueClamped(
					FVector2f(SoundReactionsPrivate::SilentLandingSpeed, SoundReactionsPrivate::LoudLandingSpeed), FVector2f(0.3f, 1.f), Speaker.FallSpeed);
				PlayAttached(Voice.Landing, Place, Loud, 1.f, GetForcedDistance(Voice), Voice.bLocalPlayerOnly, Voice.Id);
			}
			Speaker.bFalling = false;
			Speaker.FallSpeed = 0.f;
			Speaker.StrideLeft = Stride;
		}
		// No steps on a ladder, floating, or sliding (crouched and too fast to be walking).
		const bool bSliding = Character->IsCrouched() && Speaker.Speed > Movement->MaxWalkSpeedCrouched * 1.3f;
		if (!Movement->IsMovingOnGround() || bSliding)
		{
			return;
		}
	}
	if (Value <= Voice.SilentBelow)
	{
		Speaker.StrideLeft = Stride * 0.5f; // the first step comes early
		return;
	}
	Speaker.StrideLeft -= Speaker.Speed * DeltaTime;
	if (Speaker.StrideLeft > 0.f)
	{
		return;
	}
	Speaker.StrideLeft = Stride;

	const FSoundVariations* Steps = &Voice.Sound;
	if (Voice.Surfaces.Num() > 0)
	{
		const FName Surface = FindFloorSurface(*Actor);
		const FSoundSurfaceVariations* Match = Voice.Surfaces.FindByPredicate([Surface](const FSoundSurfaceVariations& Candidate) { return Candidate.Surface == Surface; });
		if (Match && !Match->Sound.IsEmpty())
		{
			Steps = &Match->Sound;
		}
	}
	if (PlayAttached(*Steps, Place, SoundReactionsPrivate::LerpRange(Voice.VolumeByValue, Value),
		SoundReactionsPrivate::LerpRange(Voice.PitchByValue, Value), GetForcedDistance(Voice), Voice.bLocalPlayerOnly, Voice.Id))
	{
		ReportVoice(Speaker, Voice);
	}
}

void USoundReactionsSubsystem::ReportVoice(const FSpeaker& Speaker, const FSoundActorVoice& Voice) const
{
	const AActor* Actor = Speaker.Actor.Get();
	const USceneComponent* Place = SoundReactionsPrivate::GetAttachPoint(Speaker.Object.Get(), Speaker.Actor.Get());
	if (Actor && Place)
	{
		OnSoundHeard.Broadcast(Voice.Id, Actor, Place->GetComponentLocation(), !Voice.bLocalPlayerOnly);
	}
}

FName USoundReactionsSubsystem::FindFloorSurface(const AActor& Actor) const
{
	const UWorld* World = GetWorld();
	const USoundReactionsSettings* Settings = GetDefault<USoundReactionsSettings>();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SoundReactionsFloor), /*bTraceComplex*/ false, &Actor);
	Params.bReturnPhysicalMaterial = true;
	const FVector Start = Actor.GetActorLocation();
	const FVector End = Start - FVector(0.f, 0.f, Actor.GetSimpleCollisionHalfHeight() + 60.f);
	FHitResult Hit;
	if (World && World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		if (const FName* Named = Settings->SurfaceNames.Find(UGameplayStatics::GetSurfaceType(Hit)))
		{
			return *Named;
		}
		if (const UPrimitiveComponent* Floor = Hit.GetComponent())
		{
			FString Names;
			if (const UMaterialInterface* Material = Floor->GetMaterial(0))
			{
				Names = Material->GetName();
			}
			const UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Floor);
			if (const UStaticMesh* Mesh = MeshComponent ? MeshComponent->GetStaticMesh() : nullptr)
			{
				Names += TEXT(" ") + Mesh->GetName();
			}
			for (const TPair<FString, FName>& Pair : Settings->SurfaceKeywords)
			{
				if (!Pair.Key.IsEmpty() && Names.Contains(Pair.Key))
				{
					return Pair.Value;
				}
			}
		}
	}
	return AreaFloor;
}

// ---- Playing ----------------------------------------------------------------------------------

USoundBase* USoundReactionsSubsystem::PickSound(const FSoundVariations& Variations)
{
	const int32 Count = Variations.Sounds.Num();
	if (Count == 0)
	{
		return nullptr;
	}
	int32 Index = 0;
	if (Count > 1)
	{
		int32& Last = LastVariation.FindOrAdd(Variations.Sounds[0].Get(), INDEX_NONE);
		Index = FMath::RandHelper(Count);
		if (Index == Last)
		{
			Index = (Index + 1) % Count;
		}
		Last = Index;
	}
	return Variations.Sounds[Index];
}

UAudioComponent* USoundReactionsSubsystem::PlayAttached(const FSoundVariations& Variations, USceneComponent* Parent, float Volume, float Pitch, float ForcedDistance, bool b2D, FName Id)
{
	UWorld* World = GetWorld();
	USoundBase* Sound = Parent && World ? PickSound(Variations) : nullptr;
	AActor* Owner = Parent ? Parent->GetOwner() : nullptr;
	if (!Sound || !Owner)
	{
		return nullptr;
	}
	// Built by hand rather than with SpawnSoundAttached: the falloff must be set before it starts.
	UAudioComponent* Audio = NewObject<UAudioComponent>(Owner);
	Audio->bAutoActivate = false;
	Audio->bAutoDestroy = true;
	Audio->bStopWhenOwnerDestroyed = true;
	Audio->bAllowSpatialization = !b2D;
	Audio->SetSound(Sound);
	Audio->AttenuationSettings = Variations.Attenuation;
	Audio->SetVolumeMultiplier(FMath::Max(0.001f, SoundReactionsPrivate::RandomIn(Variations.Volume) * Volume * GetDefault<USoundReactionsSettings>()->MasterVolume));
	Audio->SetPitchMultiplier(FMath::Max(0.05f, SoundReactionsPrivate::RandomIn(Variations.Pitch) * Pitch));
	Audio->SetupAttachment(Parent);
	if (ForcedDistance > 0.f && !b2D)
	{
		const FSoundAttenuationSettings* Base = Audio->GetAttenuationSettingsToApply();
		FSoundAttenuationSettings Settings = Base ? *Base : FSoundAttenuationSettings();
		const float Inner = FMath::Min(static_cast<float>(Settings.AttenuationShapeExtents.X), ForcedDistance * 0.5f);
		Settings.AttenuationShapeExtents.X = Inner;
		Settings.FalloffDistance = ForcedDistance - Inner;
		Settings.LPFRadiusMin = Inner; // air muffles it over the same distance
		Settings.LPFRadiusMax = ForcedDistance;
		Audio->AdjustAttenuation(Settings);
	}
	Audio->RegisterComponentWithWorld(World);
	Audio->Play();
	AddDebugLine(FString::Printf(TEXT("%s  %s"), *Id.ToString(), *Sound->GetName()));
	return Audio;
}

// ---- Control and debug --------------------------------------------------------------------------

void USoundReactionsSubsystem::SetMuted(FName Id, bool bMuted)
{
	if (bMuted)
	{
		Muted.Add(Id);
	}
	else
	{
		Muted.Remove(Id);
	}
}

void USoundReactionsSubsystem::SetVoiceDistance(FName Id, float Distance)
{
	VoiceDistances.Add(Id, FMath::Max(0.f, Distance));
	// The falloff is given when a loop starts: start the running ones again.
	for (FSpeaker& Speaker : Speakers)
	{
		if (Voices[Speaker.VoiceIndex].Id == Id)
		{
			if (UAudioComponent* Loop = Speaker.Loop.Get())
			{
				Loop->Stop();
			}
			Speaker.Loop.Reset();
			Speaker.Volume = 0.f;
		}
	}
}

void USoundReactionsSubsystem::LogContents() const
{
	for (const FSoundEventReaction& Reaction : Events)
	{
		UE_LOG(LogSoundReactions, Display, TEXT("event  %s  <- %s (%d sound(s))%s"), *Reaction.Id.ToString(), *Reaction.EventTag.ToString(),
			Reaction.Sound.Sounds.Num(), Muted.Contains(Reaction.Id) ? TEXT(" muted") : TEXT(""));
	}
	for (int32 Index = 0; Index < Voices.Num(); ++Index)
	{
		const int32 Count = Speakers.FilterByPredicate([Index](const FSpeaker& Speaker) { return Speaker.VoiceIndex == Index; }).Num();
		UE_LOG(LogSoundReactions, Display, TEXT("voice  %s  <- %s, %d in the level, heard up to %.0f cm%s"), *Voices[Index].Id.ToString(),
			*Voices[Index].TargetClass.ToString(), Count, GetAudibleDistance(Voices[Index]), Muted.Contains(Voices[Index].Id) ? TEXT(" muted") : TEXT(""));
	}
	for (const FSoundSlotDefault& Slot : Slots)
	{
		UE_LOG(LogSoundReactions, Display, TEXT("slot   %s.%s (%d sound(s))"), *Slot.TargetClass.ToString(), *Slot.Property.ToString(), Slot.Sounds.Num());
	}
	UE_LOG(LogSoundReactions, Display, TEXT("%d event(s), %d voice(s), %d slot(s), %d area(s). Listener in %s."), Events.Num(), Voices.Num(), Slots.Num(), Areas.Num(), *ListenerArea.ToString());
}

void USoundReactionsSubsystem::AddDebugLine(const FString& Line)
{
	if (!bDebugDraw)
	{
		return;
	}
	if (DebugLines.Num() >= SoundReactionsPrivate::MaxDebugLines)
	{
		DebugLines.RemoveAt(0);
	}
	const UWorld* World = GetWorld();
	DebugLines.Add(FString::Printf(TEXT("%.1f  %s"), World ? World->GetTimeSeconds() : 0.0, *Line));
}

void USoundReactionsSubsystem::DrawDebug() const
{
	if (!GEngine)
	{
		return;
	}
	FString Text = FString::Printf(TEXT("Sounds. Area %s, floor %s\n"), *ListenerArea.ToString(), *AreaFloor.ToString());
	for (const FSpeaker& Speaker : Speakers)
	{
		if (Speaker.bAudible)
		{
			Text += FString::Printf(TEXT("  voice %s  %s  %.0f m  value %.2f\n"), *Voices[Speaker.VoiceIndex].Id.ToString(),
				*GetNameSafe(Speaker.Actor.Get()), Speaker.Distance / 100.f, ReadValue(Speaker, Voices[Speaker.VoiceIndex]));
		}
	}
	Text += TEXT("Started:\n");
	for (const FString& Line : DebugLines)
	{
		Text += TEXT("  ") + Line + TEXT("\n");
	}
	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f, FColor::Cyan, Text);
}
