#include "AmbienceDirectorSubsystem.h"

#include "AmbienceZoneVolume.h"
#include "AtmosphereLog.h"
#include "AtmosphereSettings.h"
#include "AtmosphereTags.h"
#include "Beat/GameplayBeatSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TensionSubsystem.h"

bool UAmbienceDirectorSubsystem::bDebugDraw = false;

namespace
{
	constexpr float ZoneCheckInterval = 0.25f;
	const FName UnpoweredSourceKey(TEXT("UnpoweredZone"));

	/** In the calm after a peak, only the scares made for it are left: no more than the life of the place. */
	FName ScareBeat(const UObject* WorldContext)
	{
		const UTensionSubsystem* Tension = UTensionSubsystem::Get(WorldContext);
		return Tension && Tension->IsRelaxing() ? FName(TEXT("Life")) : FName(TEXT("Omen"));
	}

	/** 1 inside [Range.X, Range.Y], fading to 0 over Fade outside. */
	float TensionWindow(float Tension, const FVector2D& Range, float Fade)
	{
		const float Low = FMath::Min(Range.X, Range.Y);
		const float High = FMath::Max(Range.X, Range.Y);
		Fade = FMath::Max(0.01f, Fade);
		const float In = Low <= 0.f ? 1.f : FMath::Clamp((Tension - (Low - Fade)) / Fade, 0.f, 1.f);
		const float Out = High >= 1.f ? 1.f : FMath::Clamp(((High + Fade) - Tension) / Fade, 0.f, 1.f);
		return In * Out;
	}

	FAutoConsoleCommandWithWorldAndArgs GScareCommand(
		TEXT("atmo.scare"),
		TEXT("Plays a scare of the current ambience: atmo.scare [Name]. Without a name, a random one."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UAmbienceDirectorSubsystem* Director = UAmbienceDirectorSubsystem::Get(World))
			{
				const bool bPlayed = Args.Num() > 0 ? Director->TriggerScare(FName(*Args[0])) : Director->TriggerRandomScare();
				UE_LOG(LogAtmosphere, Display, TEXT("atmo.scare: %s"), bPlayed ? TEXT("played") : TEXT("nothing to play"));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GAmbienceDebugCommand(
		TEXT("atmo.ambience.debug"),
		TEXT("Shows the current ambience on screen. Usage: atmo.ambience.debug 1"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			UAmbienceDirectorSubsystem::bDebugDraw = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !UAmbienceDirectorSubsystem::bDebugDraw;
		}));
}

// --- Lifetime ---------------------------------------------------------------------------------

bool UAmbienceDirectorSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAmbienceDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Collection.InitializeDependency<UTensionSubsystem>();
	Super::Initialize(Collection);

	const UAtmosphereSettings* Settings = GetDefault<UAtmosphereSettings>();
	bEnabled = !Settings || Settings->bEnableAmbience;
	DefaultProfile = Settings ? Settings->DefaultAmbience.LoadSynchronous() : nullptr;
}

void UAmbienceDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GI = InWorld.GetGameInstance();
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	const UAtmosphereSettings* Settings = GetDefault<UAtmosphereSettings>();
	if (Bus && Settings)
	{
		TWeakObjectPtr<UAmbienceDirectorSubsystem> WeakThis(this);
		FGameplayTagContainer StartedOrUpdated = Settings->GetIncidentUpdatedEvents();
		if (Settings->GetIncidentStartedEvent().IsValid())
		{
			StartedOrUpdated.AddTag(Settings->GetIncidentStartedEvent());
		}
		const FGameplayTag Ended = Settings->GetIncidentEndedEvent();
		for (const FGameplayTag& Started : StartedOrUpdated)
		{
			BusHandles.Emplace(Started, Bus->SubscribeNative(Started, this, [WeakThis](const FEventContext& Context)
			{
				if (UAmbienceDirectorSubsystem* Self = WeakThis.Get()) { Self->HandleIncident(Context, true); }
			}));
		}
		if (Ended.IsValid())
		{
			BusHandles.Emplace(Ended, Bus->SubscribeNative(Ended, this, [WeakThis](const FEventContext& Context)
			{
				if (UAmbienceDirectorSubsystem* Self = WeakThis.Get()) { Self->HandleIncident(Context, false); }
			}));
		}
		// The incidents outlive the level: ask what is already running.
		const FGameplayTag Query = Settings->GetIncidentQueryEvent();
		if (Query.IsValid())
		{
			Bus->Broadcast(Query, FEventContext::Make(Query, nullptr));
		}
	}
	ScheduleNextScare();
}

void UAmbienceDirectorSubsystem::Deinitialize()
{
	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();

	for (UAudioComponent* Audio : BedComponents)
	{
		if (IsValid(Audio))
		{
			Audio->Stop();
			Audio->DestroyComponent();
		}
	}
	BedComponents.Reset();
	Beds.Reset();
	Super::Deinitialize();
}

UAmbienceDirectorSubsystem* UAmbienceDirectorSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UAmbienceDirectorSubsystem>() : nullptr;
}

TStatId UAmbienceDirectorSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAmbienceDirectorSubsystem, STATGROUP_Tickables);
}

void UAmbienceDirectorSubsystem::RegisterVolume(AAmbienceZoneVolume* Volume)
{
	if (Volume)
	{
		Volumes.AddUnique(Volume);
		ZoneCheckTimer = 0.f;
	}
}

void UAmbienceDirectorSubsystem::UnregisterVolume(AAmbienceZoneVolume* Volume)
{
	Volumes.Remove(Volume);
	ZoneCheckTimer = 0.f;
}

// --- Power ------------------------------------------------------------------------------------

void UAmbienceDirectorSubsystem::HandleIncident(const FEventContext& Context, bool bActive)
{
	const UAtmosphereSettings* Settings = GetDefault<UAtmosphereSettings>();
	if (!Settings)
	{
		return;
	}
	const FGameplayTag ZoneRoot = Settings->GetZoneRootTag();
	FGameplayTagContainer Zones;
	for (const FGameplayTag& Tag : Context.AdditionalTags)
	{
		if (ZoneRoot.IsValid() && Tag.MatchesTag(ZoneRoot))
		{
			Zones.AddTag(Tag);
		}
	}
	if (Zones.IsEmpty() && ZoneRoot.IsValid())
	{
		Zones.AddTag(ZoneRoot); // ship-wide incident: the root zone stands for "everywhere"
	}
	// An event without an incident id is known by its zone.
	const FName Id = Context.Name.IsNone() && !Zones.IsEmpty() ? Zones.First().GetTagName() : Context.Name;

	const FGameplayTagContainer Filter = Settings->GetUnpoweringIncidents();
	if (bActive && !Zones.IsEmpty() && (Filter.IsEmpty() || Context.AdditionalTags.HasAny(Filter)))
	{
		UnpoweredZones.Add(Id, Zones);
	}
	else
	{
		UnpoweredZones.Remove(Id);
	}
	ZoneCheckTimer = 0.f;
}

bool UAmbienceDirectorSubsystem::IsZoneUnpowered(FGameplayTag Zone) const
{
	const UAtmosphereSettings* Settings = GetDefault<UAtmosphereSettings>();
	const FGameplayTag Root = Settings ? Settings->GetZoneRootTag() : FGameplayTag();
	for (const TPair<FName, FGameplayTagContainer>& Pair : UnpoweredZones)
	{
		// The root stands for a ship-wide cut; otherwise a cut on Zone.Quarter reaches Zone.Quarter.Deck2.
		if ((Root.IsValid() && Pair.Value.HasTagExact(Root)) || (Zone.IsValid() && Zone.MatchesAny(Pair.Value)))
		{
			return true;
		}
	}
	return false;
}

FGameplayTag UAmbienceDirectorSubsystem::GetCurrentZoneTag() const
{
	const AAmbienceZoneVolume* Volume = CurrentVolume.Get();
	return Volume ? Volume->ZoneTag : FGameplayTag();
}

// --- Tick -------------------------------------------------------------------------------------

void UAmbienceDirectorSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bEnabled)
	{
		return;
	}

	ZoneCheckTimer -= DeltaTime;
	if (ZoneCheckTimer <= 0.f)
	{
		ZoneCheckTimer = ZoneCheckInterval;
		RefreshZone();
	}

	if (SilenceLeft > 0.f)
	{
		SilenceLeft -= DeltaTime;
	}

	UpdateBeds(DeltaTime);
	UpdateScares(DeltaTime);

	if (bDebugDraw)
	{
		DrawDebug();
	}
}

void UAmbienceDirectorSubsystem::RefreshZone()
{
	UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	FVector Location;
	FRotator Rotation;
	if (!Tension || !Tension->GetListenerViewPoint(Location, Rotation))
	{
		return;
	}

	AAmbienceZoneVolume* Best = nullptr;
	for (int32 Index = Volumes.Num() - 1; Index >= 0; --Index)
	{
		AAmbienceZoneVolume* Volume = Volumes[Index].Get();
		if (!Volume)
		{
			Volumes.RemoveAtSwap(Index);
			continue;
		}
		if (!Volume->ContainsLocation(Location))
		{
			continue;
		}
		if (!Best || Volume->Priority > Best->Priority
			|| (Volume->Priority == Best->Priority && Volume->GetBoxVolume() < Best->GetBoxVolume()))
		{
			Best = Volume;
		}
	}

	if (Best != CurrentVolume.Get())
	{
		CurrentVolume = Best;
		OnZoneChanged.Broadcast(Best);
	}

	const bool bUnpowered = Best ? IsZoneUnpowered(Best->ZoneTag) : IsZoneUnpowered(FGameplayTag());
	const UTensionProfile* TensionProfile = Tension->GetProfile();
	Tension->SetSustained(UnpoweredSourceKey, bUnpowered && TensionProfile ? TensionProfile->UnpoweredZoneTension : 0.f);

	UAmbienceProfile* Wanted = DefaultProfile;
	if (OverrideProfile)
	{
		Wanted = OverrideProfile;
	}
	else if (Best)
	{
		Wanted = (bUnpowered && Best->UnpoweredProfile) ? Best->UnpoweredProfile.Get() : Best->Profile.Get();
		if (!Wanted)
		{
			Wanted = DefaultProfile;
		}
	}
	SwitchProfile(Wanted);
}

void UAmbienceDirectorSubsystem::SetOverrideProfile(UAmbienceProfile* Profile)
{
	OverrideProfile = Profile;
	ZoneCheckTimer = 0.f;
}

void UAmbienceDirectorSubsystem::SilenceFor(float Seconds, float FadeSeconds)
{
	SilenceLeft = FMath::Max(SilenceLeft, Seconds);
	SilenceFadeRate = 1.f / FMath::Max(0.05f, FadeSeconds);
}

// --- Beds -------------------------------------------------------------------------------------

void UAmbienceDirectorSubsystem::SwitchProfile(UAmbienceProfile* NewProfile)
{
	if (NewProfile == CurrentProfile)
	{
		return;
	}
	const float Crossfade = NewProfile ? NewProfile->CrossfadeSeconds : (CurrentProfile ? CurrentProfile->CrossfadeSeconds : 2.f);
	BedFadeRate = 1.f / FMath::Max(0.1f, Crossfade);
	CurrentProfile = NewProfile;

	for (FBedVoice& Voice : Beds)
	{
		Voice.bLeaving = true;
	}

	if (!NewProfile)
	{
		return;
	}
	for (const FAmbienceBedLayer& Layer : NewProfile->Beds)
	{
		if (!Layer.Sound)
		{
			continue;
		}
		UAudioComponent* Audio = UGameplayStatics::CreateSound2D(this, Layer.Sound, 1.f, 1.f, 0.f, nullptr, /*bPersistAcrossLevelTransition*/ false, /*bAutoDestroy*/ false);
		if (!Audio)
		{
			continue;
		}
		Audio->SetVolumeMultiplier(0.001f);
		Audio->Play(FMath::FRandRange(0.f, 5.f)); // layers of two zones never start in phase
		BedComponents.Add(Audio);

		FBedVoice& Voice = Beds.AddDefaulted_GetRef();
		Voice.Audio = Audio;
		Voice.Layer = Layer;
		Voice.Volume = 0.f;
	}
}

void UAmbienceDirectorSubsystem::UpdateBeds(float DeltaTime)
{
	const UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	const float Smoothed = Tension ? Tension->GetSmoothedTension() : 0.f;
	const bool bPeak = Tension && Tension->GetPhase() == EAtmospherePacingPhase::Peak;
	const bool bSilenced = SilenceLeft > 0.f;

	for (int32 Index = Beds.Num() - 1; Index >= 0; --Index)
	{
		FBedVoice& Voice = Beds[Index];
		UAudioComponent* Audio = Voice.Audio.Get();
		if (!Audio)
		{
			Beds.RemoveAtSwap(Index);
			continue;
		}

		float Target = 0.f;
		if (!Voice.bLeaving && !bSilenced && !(bPeak && Voice.Layer.bDuckDuringPeak))
		{
			Target = Voice.Layer.Volume * TensionWindow(Smoothed, Voice.Layer.TensionRange, Voice.Layer.TensionFade);
		}
		const float Rate = bSilenced ? SilenceFadeRate : BedFadeRate;
		Voice.Volume = FMath::FInterpConstantTo(Voice.Volume, Target, DeltaTime, Rate * FMath::Max(1.f, Voice.Layer.Volume));
		Audio->SetVolumeMultiplier(FMath::Max(0.001f, Voice.Volume));
		Audio->SetPitchMultiplier(FMath::Lerp(1.f, Voice.Layer.PitchAtMaxTension, Smoothed));

		if (Voice.bLeaving && Voice.Volume <= 0.002f)
		{
			Audio->Stop();
			Audio->DestroyComponent();
			BedComponents.Remove(Audio);
			Beds.RemoveAtSwap(Index);
		}
	}
}

// --- Scares -----------------------------------------------------------------------------------

void UAmbienceDirectorSubsystem::ScheduleNextScare()
{
	const UAmbienceProfile* Profile = CurrentProfile ? CurrentProfile.Get() : DefaultProfile.Get();
	const UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	const float Alpha = Tension ? Tension->GetSmoothedTension() : 0.f;
	const FVector2D Calm = Profile ? Profile->ScareIntervalCalm : FVector2D(45.f, 90.f);
	const FVector2D Tense = Profile ? Profile->ScareIntervalTense : FVector2D(12.f, 25.f);
	const float Min = FMath::Lerp(Calm.X, Tense.X, Alpha);
	const float Max = FMath::Lerp(Calm.Y, Tense.Y, Alpha);
	ScareCountdown = FMath::FRandRange(FMath::Min(Min, Max), FMath::Max(Min, Max));
}

void UAmbienceDirectorSubsystem::UpdateScares(float DeltaTime)
{
	ScareCountdown -= DeltaTime;
	if (ScareCountdown > 0.f)
	{
		return;
	}
	const float Wait = UGameplayBeatSubsystem::GetWait(this, ScareBeat(this), TEXT("Ambience"));
	if (Wait > 0.f)
	{
		ScareCountdown = Wait;
		return;
	}
	TriggerRandomScare();
	ScheduleNextScare();
}

FName UAmbienceDirectorSubsystem::MakeScareKey(const UAmbienceProfile* Profile, int32 Index) const
{
	return FName(*FString::Printf(TEXT("%s_%d"), *GetNameSafe(Profile), Index));
}

bool UAmbienceDirectorSubsystem::PickScare(const UAmbienceProfile* Profile, bool bRespectRules, FName OnlyName, int32& OutIndex) const
{
	OutIndex = INDEX_NONE;
	if (!Profile)
	{
		return false;
	}
	const UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	const float Smoothed = Tension ? Tension->GetSmoothedTension() : 0.f;
	const bool bRelaxing = Tension && Tension->IsRelaxing();
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	TArray<int32> Candidates;
	TArray<float> Weights;
	for (int32 Index = 0; Index < Profile->Scares.Num(); ++Index)
	{
		const FAmbienceScare& Scare = Profile->Scares[Index];
		if (!OnlyName.IsNone() && Scare.Name != OnlyName)
		{
			continue;
		}
		if (bRespectRules)
		{
			if (Scare.Weight <= 0.f)
			{
				continue;
			}
			if (bRelaxing && !Scare.bAllowedWhileRelaxing)
			{
				continue;
			}
			if (Smoothed < FMath::Min(Scare.TensionRange.X, Scare.TensionRange.Y) || Smoothed > FMath::Max(Scare.TensionRange.X, Scare.TensionRange.Y))
			{
				continue;
			}
			if (const double* Last = ScareLastPlayed.Find(MakeScareKey(Profile, Index)))
			{
				if (Now - *Last < Scare.Cooldown)
				{
					continue;
				}
			}
		}
		Candidates.Add(Index);
		Weights.Add(FMath::Max(0.01f, Scare.Weight));
	}
	if (Candidates.Num() == 0)
	{
		return false;
	}

	float Total = 0.f;
	for (const float Weight : Weights)
	{
		Total += Weight;
	}
	float Pick = FMath::FRandRange(0.f, Total);
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		Pick -= Weights[Index];
		if (Pick <= 0.f)
		{
			OutIndex = Candidates[Index];
			return true;
		}
	}
	OutIndex = Candidates.Last();
	return true;
}

bool UAmbienceDirectorSubsystem::TriggerRandomScare()
{
	UAmbienceProfile* Profile = CurrentProfile;
	int32 Index = INDEX_NONE;
	if (!PickScare(Profile, /*bRespectRules*/ true, NAME_None, Index))
	{
		return false;
	}
	ScareLastPlayed.Add(MakeScareKey(Profile, Index), GetWorld()->GetTimeSeconds());
	PlayScare(Profile->Scares[Index]);
	UGameplayBeatSubsystem::Report(this, ScareBeat(this), TEXT("Ambience"));
	return true;
}

bool UAmbienceDirectorSubsystem::TriggerScare(FName Name, UAmbienceProfile* FromProfile)
{
	UAmbienceProfile* Profile = FromProfile ? FromProfile : CurrentProfile.Get();
	int32 Index = INDEX_NONE;
	if (!PickScare(Profile, /*bRespectRules*/ false, Name, Index))
	{
		return false;
	}
	ScareLastPlayed.Add(MakeScareKey(Profile, Index), GetWorld()->GetTimeSeconds());
	PlayScare(Profile->Scares[Index]);
	return true;
}

bool UAmbienceDirectorSubsystem::ComputeScareLocation(const FAmbienceScare& Scare, FVector& OutLocation) const
{
	const UTensionSubsystem* Tension = UTensionSubsystem::Get(this);
	FVector Listener;
	FRotator View;
	if (!Tension || !Tension->GetListenerViewPoint(Listener, View))
	{
		return false;
	}

	const float Distance = FMath::FRandRange(FMath::Min(Scare.Distance.X, Scare.Distance.Y), FMath::Max(Scare.Distance.X, Scare.Distance.Y));
	const float Yaw = View.Yaw;
	auto Ring = [&](float AngleDeg, float Radius, float Height)
	{
		return Listener + FRotator(0.f, AngleDeg, 0.f).Vector() * Radius + FVector(0.f, 0.f, Height);
	};

	switch (Scare.Placement)
	{
	case EAmbienceScarePlacement::Behind:
		OutLocation = Ring(Yaw + 180.f + FMath::FRandRange(-50.f, 50.f), Distance, FMath::FRandRange(-40.f, 60.f));
		break;
	case EAmbienceScarePlacement::Side:
		OutLocation = Ring(Yaw + (FMath::RandBool() ? 90.f : -90.f) + FMath::FRandRange(-25.f, 25.f), Distance, FMath::FRandRange(-20.f, 60.f));
		break;
	case EAmbienceScarePlacement::Above:
		OutLocation = Ring(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(100.f, 500.f), Distance);
		break;
	case EAmbienceScarePlacement::Below:
		OutLocation = Ring(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(100.f, 500.f), -Distance);
		break;
	case EAmbienceScarePlacement::Listener:
		OutLocation = Listener;
		break;
	case EAmbienceScarePlacement::Distant:
	case EAmbienceScarePlacement::Around:
	default:
		OutLocation = Ring(FMath::FRandRange(0.f, 360.f), Distance, FMath::FRandRange(-100.f, 150.f));
		break;
	}
	return true;
}

void UAmbienceDirectorSubsystem::PlayScare(const FAmbienceScare& Scare)
{
	FVector Location;
	if (!ComputeScareLocation(Scare, Location))
	{
		return;
	}

	const float Volume = FMath::FRandRange(FMath::Min(Scare.VolumeRange.X, Scare.VolumeRange.Y), FMath::Max(Scare.VolumeRange.X, Scare.VolumeRange.Y));
	const float Pitch = FMath::FRandRange(FMath::Min(Scare.PitchRange.X, Scare.PitchRange.Y), FMath::Max(Scare.PitchRange.X, Scare.PitchRange.Y));
	if (Scare.Sound)
	{
		if (Scare.Placement == EAmbienceScarePlacement::Listener)
		{
			UGameplayStatics::PlaySound2D(this, Scare.Sound, Volume, Pitch);
		}
		else
		{
			UGameplayStatics::PlaySoundAtLocation(this, Scare.Sound, Location, FRotator::ZeroRotator, Volume, Pitch, 0.f, Scare.Attenuation);
		}
	}

	if (UTensionSubsystem* Tension = UTensionSubsystem::Get(this))
	{
		Tension->AddImpulse(Scare.TensionImpulse);
	}
	PublishScare(Scare, Location);
	OnScarePlayed.Broadcast(Scare.Name, Location);
	UE_LOG(LogAtmosphere, Verbose, TEXT("Scare %s at %s"), *Scare.Name.ToString(), *Location.ToCompactString());
}

void UAmbienceDirectorSubsystem::PublishScare(const FAmbienceScare& Scare, const FVector& Location) const
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	FEventContext Context;
	Context.Location = Location;
	Context.Name = Scare.Name;
	Context.WorldTimeSeconds = GetWorld()->GetTimeSeconds();
	Context.AdditionalTags = Scare.EventTags;
	Context.Payload = Scare.EventPayload.Get();
	Context.EventTag = AtmosphereTags::Event_Atmosphere_Scare;
	Bus->Broadcast(Context.EventTag, Context);

	// Each command on its own, so a bridge subscribes to exactly what it handles.
	for (const FGameplayTag& Command : Scare.EventTags)
	{
		Context.EventTag = Command;
		Bus->Broadcast(Command, Context);
	}
}

void UAmbienceDirectorSubsystem::DrawDebug() const
{
	if (!GEngine)
	{
		return;
	}
	const AAmbienceZoneVolume* Volume = CurrentVolume.Get();
	const FString Text = FString::Printf(TEXT("Ambience %s  zone %s (%s)  beds %d  next scare %.0fs%s"),
		*GetNameSafe(CurrentProfile), Volume ? *Volume->GetName() : TEXT("-"), Volume ? *Volume->ZoneTag.ToString() : TEXT("-"),
		Beds.Num(), ScareCountdown, SilenceLeft > 0.f ? TEXT("  SILENCED") : TEXT(""));
	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor::Cyan, Text);
}
