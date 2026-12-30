#include "TensionSubsystem.h"

#include "AtmosphereLog.h"
#include "AtmosphereSettings.h"
#include "AtmosphereTags.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

bool UTensionSubsystem::bDebugDraw = false;

namespace
{
	constexpr float ThreatSampleInterval = 0.25f;

	FAutoConsoleCommandWithWorldAndArgs GTensionAddCommand(
		TEXT("atmo.tension.add"),
		TEXT("Adds a tension impulse (0..1, negative calms). Usage: atmo.tension.add 0.4"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UTensionSubsystem* Tension = UTensionSubsystem::Get(World))
			{
				Tension->AddImpulse(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.3f);
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs GTensionDebugCommand(
		TEXT("atmo.tension.debug"),
		TEXT("Shows the tension on screen. Usage: atmo.tension.debug 1"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
		{
			UTensionSubsystem::bDebugDraw = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !UTensionSubsystem::bDebugDraw;
		}));

	FAutoConsoleCommandWithWorldAndArgs GTensionPhaseCommand(
		TEXT("atmo.tension.phase"),
		TEXT("Forces the pacing phase: 0 build-up, 1 peak, 2 relax."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UTensionSubsystem* Tension = UTensionSubsystem::Get(World))
			{
				const int32 Value = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0;
				Tension->ForcePhase(static_cast<EAtmospherePacingPhase>(FMath::Clamp(Value, 0, 2)));
			}
		}));
}

// --- Lifetime ---------------------------------------------------------------------------------

bool UTensionSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UTensionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UAtmosphereSettings* Settings = GetDefault<UAtmosphereSettings>();
	Profile = Settings ? Settings->TensionProfile.LoadSynchronous() : nullptr;
	if (!Profile)
	{
		Profile = NewObject<UTensionProfile>(this, TEXT("DefaultTensionProfile"));
	}
}

void UTensionSubsystem::Deinitialize()
{
	UnsubscribeFromBus();
	Super::Deinitialize();
}

void UTensionSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	SubscribeToBus();
}

UTensionSubsystem* UTensionSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UTensionSubsystem>() : nullptr;
}

TStatId UTensionSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UTensionSubsystem, STATGROUP_Tickables);
}

void UTensionSubsystem::SetProfile(UTensionProfile* NewProfile)
{
	if (!NewProfile || NewProfile == Profile)
	{
		return;
	}
	Profile = NewProfile;
	if (GetWorld() && GetWorld()->HasBegunPlay())
	{
		UnsubscribeFromBus();
		SubscribeToBus();
	}
}

// --- Event bus --------------------------------------------------------------------------------

void UTensionSubsystem::SubscribeToBus()
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !Profile)
	{
		return;
	}

	ActiveRules = Profile->EventRules.Num() > 0 ? Profile->EventRules : UTensionProfile::MakeDefaultEventRules();
	for (int32 Index = 0; Index < ActiveRules.Num(); ++Index)
	{
		const FTensionEventRule& Rule = ActiveRules[Index];
		if (!Rule.EventTag.IsValid())
		{
			continue;
		}
		TWeakObjectPtr<UTensionSubsystem> WeakThis(this);
		const FDelegateHandle Handle = Bus->SubscribeNative(Rule.EventTag, this, [WeakThis, Index](const FEventContext& Context)
		{
			if (UTensionSubsystem* Self = WeakThis.Get())
			{
				Self->HandleBusEvent(Context, Index);
			}
		}, Rule.bIncludeChildTags);
		BusHandles.Emplace(Rule.EventTag, Handle);
	}
}

void UTensionSubsystem::UnsubscribeFromBus()
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : BusHandles)
		{
			Bus->Unsubscribe(Pair.Key, Pair.Value);
		}
	}
	BusHandles.Reset();
}

void UTensionSubsystem::HandleBusEvent(const FEventContext& Context, int32 RuleIndex)
{
	if (!ActiveRules.IsValidIndex(RuleIndex))
	{
		return;
	}
	const FTensionEventRule& Rule = ActiveRules[RuleIndex];

	if (!Rule.RequiredAdditionalTags.IsEmpty() && !Context.AdditionalTags.HasAny(Rule.RequiredAdditionalTags))
	{
		return;
	}
	if (Rule.MaxDistance > 0.f)
	{
		FVector ListenerLocation;
		FRotator ListenerRotation;
		if (!GetListenerViewPoint(ListenerLocation, ListenerRotation)
			|| FVector::DistSquared(ListenerLocation, Context.Location) > FMath::Square(Rule.MaxDistance))
		{
			return;
		}
	}
	AddImpulse(Rule.Impulse);
}

// --- Feeding ----------------------------------------------------------------------------------

void UTensionSubsystem::AddImpulse(float Amount)
{
	const float MaxImpulse = Profile ? Profile->MaxImpulse : 0.9f;
	Impulse = FMath::Clamp(Impulse + Amount, 0.f, MaxImpulse);
	if (Amount > 0.f)
	{
		ImpulseHoldLeft = Profile ? Profile->ImpulseHoldSeconds : 3.f;
	}
}

void UTensionSubsystem::SetSustained(FName Key, float Value)
{
	if (Key.IsNone())
	{
		return;
	}
	if (FMath::IsNearlyZero(Value))
	{
		Sustained.Remove(Key);
	}
	else
	{
		Sustained.Add(Key, FMath::Clamp(Value, -1.f, 1.f));
	}
}

void UTensionSubsystem::ClearSustained(FName Key)
{
	Sustained.Remove(Key);
}

// --- Tick -------------------------------------------------------------------------------------

void UTensionSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Profile)
	{
		return;
	}

	// Impulses: held, then decaying.
	if (ImpulseHoldLeft > 0.f)
	{
		ImpulseHoldLeft -= DeltaTime;
	}
	else
	{
		Impulse = FMath::Max(0.f, Impulse - Profile->DecayPerSecond * DeltaTime);
	}

	ThreatSampleTimer -= DeltaTime;
	if (ThreatSampleTimer <= 0.f)
	{
		ThreatSampleTimer = ThreatSampleInterval;
		SampleThreats();
	}

	float SustainedSum = 0.f;
	for (const TPair<FName, float>& Pair : Sustained)
	{
		SustainedSum += Pair.Value;
	}

	Tension = FMath::Clamp(Impulse + SustainedSum + ThreatTension, 0.f, 1.f);
	SmoothedTension = FMath::FInterpTo(SmoothedTension, Tension, DeltaTime, Profile->SmoothingSpeed);

	UpdateBand();
	UpdatePacing(DeltaTime);

	if (bDebugDraw)
	{
		DrawDebug();
	}
}

bool UTensionSubsystem::GetListenerViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return false;
	}
	if (PC->PlayerCameraManager)
	{
		OutLocation = PC->PlayerCameraManager->GetCameraLocation();
		OutRotation = PC->PlayerCameraManager->GetCameraRotation();
		return true;
	}
	if (const APawn* Pawn = PC->GetPawn())
	{
		Pawn->GetActorEyesViewPoint(OutLocation, OutRotation);
		return true;
	}
	return false;
}

void UTensionSubsystem::SampleThreats()
{
	ThreatTension = 0.f;
	ClosestThreatDistance = TNumericLimits<float>::Max();

	UWorld* World = GetWorld();
	FVector ListenerLocation;
	FRotator ListenerRotation;
	if (!World || !Profile || Profile->ThreatActorTag.IsNone() || !GetListenerViewPoint(ListenerLocation, ListenerRotation))
	{
		return;
	}

	const APlayerController* PC = World->GetFirstPlayerController();
	const APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
	const float Near = Profile->ThreatNearDistance;
	const float Far = FMath::Max(Profile->ThreatFarDistance, Near + 1.f);

	for (TActorIterator<APawn> It(World); It; ++It)
	{
		APawn* Threat = *It;
		if (!IsValid(Threat) || Threat == PlayerPawn || !Threat->ActorHasTag(Profile->ThreatActorTag))
		{
			continue;
		}

		const FVector ThreatLocation = Threat->GetActorLocation();
		const float Distance = FVector::Dist(ListenerLocation, ThreatLocation);
		ClosestThreatDistance = FMath::Min(ClosestThreatDistance, Distance);
		if (Distance >= Far)
		{
			continue;
		}

		// 1 when near, 0 at Far, eased so that the last meters count the most.
		const float Closeness = FMath::Square(1.f - FMath::Clamp((Distance - Near) / (Far - Near), 0.f, 1.f));
		float Contribution = Closeness * Profile->MaxThreatTension;

		if (Profile->VisibleThreatBonus > 0.f)
		{
			FCollisionQueryParams Params(SCENE_QUERY_STAT(AtmosphereThreatSight), false);
			Params.AddIgnoredActor(Threat);
			if (PlayerPawn)
			{
				Params.AddIgnoredActor(PlayerPawn);
			}
			FHitResult Hit;
			const bool bBlocked = World->LineTraceSingleByChannel(Hit, ListenerLocation, ThreatLocation, ECC_Visibility, Params);
			if (!bBlocked)
			{
				Contribution += Profile->VisibleThreatBonus * Closeness;
			}
		}
		ThreatTension = FMath::Max(ThreatTension, Contribution);
	}
}

void UTensionSubsystem::UpdateBand()
{
	const float Up[] = { Profile->UneasyThreshold, Profile->TenseThreshold, Profile->PanicThreshold };
	const float Down = Profile->Hysteresis;

	int32 Current = static_cast<int32>(Band);
	// Climb as far as the tension allows.
	while (Current < 3 && Tension >= Up[Current])
	{
		++Current;
	}
	// Fall only below threshold minus hysteresis.
	while (Current > 0 && Tension < Up[Current - 1] - Down)
	{
		--Current;
	}

	const EAtmosphereTensionBand NewBand = static_cast<EAtmosphereTensionBand>(Current);
	if (NewBand != Band)
	{
		const EAtmosphereTensionBand OldBand = Band;
		Band = NewBand;
		OnTensionBandChanged.Broadcast(Band, OldBand);
		Publish(AtmosphereTags::Event_Atmosphere_TensionChanged, GetBandTag());
	}
}

void UTensionSubsystem::UpdatePacing(float DeltaTime)
{
	PhaseTime += DeltaTime;
	if (bExternalPacing)
	{
		return;
	}
	switch (Phase)
	{
	case EAtmospherePacingPhase::BuildUp:
		if (Tension >= Profile->PeakThreshold)
		{
			SetPhase(EAtmospherePacingPhase::Peak);
		}
		break;
	case EAtmospherePacingPhase::Peak:
		if (PhaseTime >= Profile->PeakMinSeconds && Tension < Profile->PeakThreshold - Profile->PeakExitMargin)
		{
			SetPhase(EAtmospherePacingPhase::Relax);
		}
		break;
	case EAtmospherePacingPhase::Relax:
		if (PhaseTime >= RelaxDuration)
		{
			SetPhase(EAtmospherePacingPhase::BuildUp);
		}
		break;
	}
}

void UTensionSubsystem::ForcePhase(EAtmospherePacingPhase NewPhase)
{
	SetPhase(NewPhase);
}

void UTensionSubsystem::SetPhase(EAtmospherePacingPhase NewPhase)
{
	if (NewPhase == Phase)
	{
		return;
	}
	Phase = NewPhase;
	PhaseTime = 0.f;

	switch (Phase)
	{
	case EAtmospherePacingPhase::Peak:
		Publish(AtmosphereTags::Event_Atmosphere_Peak);
		break;
	case EAtmospherePacingPhase::Relax:
	{
		const FVector2D Range = Profile ? Profile->RelaxSeconds : FVector2D(30.f, 60.f);
		RelaxDuration = FMath::FRandRange(FMath::Min(Range.X, Range.Y), FMath::Max(Range.X, Range.Y));
		Publish(AtmosphereTags::Event_Atmosphere_Lull);
		break;
	}
	case EAtmospherePacingPhase::BuildUp:
		Publish(AtmosphereTags::Event_Atmosphere_BuildUp);
		break;
	}
	UE_LOG(LogAtmosphere, Verbose, TEXT("Pacing phase -> %d (tension %.2f)"), static_cast<int32>(Phase), Tension);
	OnPacingPhaseChanged.Broadcast(Phase);
}

FGameplayTag UTensionSubsystem::GetBandTag() const
{
	switch (Band)
	{
	case EAtmosphereTensionBand::Uneasy: return AtmosphereTags::Atmosphere_Tension_Uneasy;
	case EAtmosphereTensionBand::Tense:  return AtmosphereTags::Atmosphere_Tension_Tense;
	case EAtmosphereTensionBand::Panic:  return AtmosphereTags::Atmosphere_Tension_Panic;
	default:                             return AtmosphereTags::Atmosphere_Tension_Calm;
	}
}

void UTensionSubsystem::Publish(const FGameplayTag& EventTag, const FGameplayTag& ExtraTag) const
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}
	FEventContext Context;
	Context.EventTag = EventTag;
	Context.WorldTimeSeconds = GetWorld()->GetTimeSeconds();
	FRotator Unused;
	GetListenerViewPoint(Context.Location, Unused);
	if (ExtraTag.IsValid())
	{
		Context.AdditionalTags.AddTag(ExtraTag);
	}
	Bus->Broadcast(EventTag, Context);
}

void UTensionSubsystem::DrawDebug() const
{
	if (!GEngine)
	{
		return;
	}
	static const TCHAR* PhaseNames[] = { TEXT("BuildUp"), TEXT("Peak"), TEXT("Relax") };
	FString Text = FString::Printf(TEXT("Tension %.2f (smoothed %.2f)  band %s  phase %s %.0fs  impulse %.2f  threat %.2f (%.0f cm)"),
		Tension, SmoothedTension, *GetBandTag().ToString(), PhaseNames[static_cast<int32>(Phase)], PhaseTime,
		Impulse, ThreatTension, ClosestThreatDistance < 1e8f ? ClosestThreatDistance : -1.f);
	for (const TPair<FName, float>& Pair : Sustained)
	{
		Text += FString::Printf(TEXT("  %s %.2f"), *Pair.Key.ToString(), Pair.Value);
	}
	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(reinterpret_cast<UPTRINT>(this)), 0.f, FColor::Orange, Text);
}
