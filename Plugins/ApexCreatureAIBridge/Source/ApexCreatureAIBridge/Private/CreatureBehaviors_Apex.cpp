#include "CreatureBehaviors_Apex.h"

#include "ApexCreatureSubsystem.h"
#include "ApexLureComponent.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBrainComponent.h"
#include "LightSenseSubsystem.h"

#include "CollisionQueryParams.h"
#include "Components/LightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "NavigationSystem.h"

namespace ApexBehaviorPrivate
{
	constexpr float ChoiceInterval = 0.4f;
	/** The goal moved this much: ask for a new path (cm). */
	constexpr float RepathDistance = 120.f;
	/** Seconds without moving nor arriving before a light counts as out of reach. */
	constexpr float StuckSeconds = 2.f;
	/** Stopped this close to a light it cannot quite reach, it drinks from there (cm). */
	constexpr float ReachMargin = 200.f;
	/** Seconds it leaves an unreachable player alone. */
	constexpr float IgnorePlayerSeconds = 4.f;
	constexpr float GropeStepSeconds = 3.f;
	/** Drinks from a lure are reported in parts of this much of its hunger. */
	constexpr float SatietyStep = 0.03f;
}

// ---------------------------------------------------------------------------------------------
// Shared rules
// ---------------------------------------------------------------------------------------------

float ApexLight::MeasureOnPlayer(const APawn& Player, const AActor* Creature)
{
	const ULightSenseSubsystem* Lights = ULightSenseSubsystem::Get(&Player);
	if (!Lights)
	{
		return 0.f;
	}
	// Its own glow must not betray the player it is looking for.
	TArray<const AActor*> Ignored = { &Player };
	if (Creature)
	{
		Ignored.Add(Creature);
	}
	return Lights->SampleLocation(Player.GetActorLocation(), Ignored).Illuminance;
}

bool ApexLight::HasClearLine(const AActor& From, const FVector& To, const AActor* IgnoredTarget)
{
	const UWorld* World = From.GetWorld();
	if (!World)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ApexLight), /*bTraceComplex*/ false);
	Params.AddIgnoredActor(&From);
	if (IgnoredTarget)
	{
		Params.AddIgnoredActor(IgnoredTarget);
	}
	return !World->LineTraceTestByChannel(From.GetActorLocation() + FVector(0.f, 0.f, 40.f), To, ECC_Visibility, Params);
}

// ---------------------------------------------------------------------------------------------
// Seek light: choice
// ---------------------------------------------------------------------------------------------

float UCreatureBehavior_SeekLight::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(GetPawn());
	if (Apex && Apex->GetPhase() == EApexPhase::Leaving)
	{
		return Score; // it stands still while its light goes out
	}
	const float Time = Now();
	if (Time >= NextChoiceTime)
	{
		NextChoiceTime = Time + ApexBehaviorPrivate::ChoiceInterval;
		ChooseGoal(Knowledge);
	}
	return Goal.Kind != EGoal::None ? Score : 0.f;
}

bool UCreatureBehavior_SeekLight::IsIgnored(const UObject* Source) const
{
	const float* Until = IgnoredUntil.Find(TWeakObjectPtr<UObject>(const_cast<UObject*>(Source)));
	return Until && Now() < *Until;
}

void UCreatureBehavior_SeekLight::Ignore(UObject* Source, float Seconds)
{
	const float Time = Now();
	for (auto It = IgnoredUntil.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Value() <= Time)
		{
			It.RemoveCurrent();
		}
	}
	if (Source)
	{
		IgnoredUntil.Add(Source, Time + Seconds);
	}
}

bool UCreatureBehavior_SeekLight::IsSourceAlive(const FGoal& InGoal) const
{
	switch (InGoal.Kind)
	{
	case EGoal::Memory:
		return true;
	case EGoal::Lure:
	{
		const UApexLureComponent* Lure = Cast<UApexLureComponent>(InGoal.Source.Get());
		return Lure && Lure->IsTempting();
	}
	case EGoal::Lamp:
	{
		const ULightComponent* Light = Cast<ULightComponent>(InGoal.Source.Get());
		return Light && Light->IsVisible() && Light->Intensity > 0.f;
	}
	default:
		return false; // the player is judged again at every choice
	}
}

void UCreatureBehavior_SeekLight::Consider(FGoal& Best, EGoal Kind, UObject* Source, const FVector& Location, float Value) const
{
	const APawn* Pawn = GetPawn();
	if (!Pawn || Value <= 0.f || IsIgnored(Source))
	{
		return;
	}
	float Temptation = Value / (1.f + static_cast<float>(FVector::Dist(Pawn->GetActorLocation(), Location)) / DistanceScale);
	if (Goal.Kind == Kind && Goal.Source.Get() == Source)
	{
		Temptation *= Stubbornness;
	}
	if (Temptation > Best.Temptation)
	{
		Best.Kind = Kind;
		Best.Source = Source;
		Best.Location = Location;
		Best.Temptation = Temptation;
	}
}

void UCreatureBehavior_SeekLight::ChooseGoal(const FCreatureKnowledge& Knowledge)
{
	APawn* Pawn = GetPawn();
	if (!Pawn)
	{
		return;
	}
	const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(Pawn);
	const FVector Here = Pawn->GetActorLocation();
	// Without current in the zone the lamps are dead, or on their batteries: nothing to drink.
	const bool bCurrent = !Apex || !Apex->GetZone().IsValid() || Apex->GetZoneAttraction(Apex->GetZone()) > 0.f;

	FGoal Best;

	APawn* Player = Knowledge.Target;
	if (Player)
	{
		const FVector Place = Player->GetActorLocation();
		const float Distance = static_cast<float>(FVector::Dist(Here, Place));
		// Behind the door of a locker no light gets out, nor in.
		const bool bClear = !Knowledge.bTargetConcealed && Distance <= SeeLightRange && ApexLight::HasClearLine(*Pawn, Place, Player);
		// A dimmed lamp tempts it less, and from less far.
		const float Glow = FMath::Clamp(Knowledge.TargetGlow, 0.f, 1.f);
		if (Knowledge.bTargetCarriesLight && ((bClear && Distance <= SeeLightRange * Glow) || Distance <= FeelLightRange * Glow))
		{
			Consider(Best, EGoal::Player, Player, Place, CarriedLightValue * Glow);
		}
		else if (bClear && ApexLight::MeasureOnPlayer(*Player, Pawn) >= LitThreshold)
		{
			Consider(Best, EGoal::Player, Player, Place, LitPlayerValue);
		}
	}

	if (Apex)
	{
		for (const TWeakObjectPtr<UApexLureComponent>& Weak : Apex->GetLures())
		{
			UApexLureComponent* Lure = Weak.Get();
			const AActor* Owner = Lure ? Lure->GetOwner() : nullptr;
			if (Owner && Owner->GetWorld() == Pawn->GetWorld() && Lure->IsTempting()
				&& FVector::Dist(Here, Owner->GetActorLocation()) <= Lure->Radius)
			{
				Consider(Best, EGoal::Lure, Lure, Owner->GetActorLocation(), Lure->Strength);
			}
		}
	}

	if (bCurrent)
	{
		if (const ULightSenseSubsystem* Lights = ULightSenseSubsystem::Get(Pawn))
		{
			TArray<ULightComponent*> Near;
			Lights->GetLocalLightsNear(Here, LampRange, Near);
			for (ULightComponent* Light : Near)
			{
				const AActor* Owner = Light ? Light->GetOwner() : nullptr;
				// Carried lights belong to their pawn, and a lure is judged as a lure.
				if (!Owner || Owner->IsA<APawn>() || Cast<APawn>(Owner->GetAttachParentActor()) || Owner->FindComponentByClass<UApexLureComponent>()
					|| !Light->IsVisible() || Light->Intensity <= 0.f
					|| FVector::Dist(Here, Light->GetComponentLocation()) > LampRange)
				{
					continue;
				}
				Consider(Best, EGoal::Lamp, Light, Light->GetComponentLocation(), LampValue);
			}
		}
	}

	// The player just went dark: the last lit place still draws it, unless a real light is stronger.
	if ((Goal.Kind == EGoal::Player || Goal.Kind == EGoal::Memory) && Best.Kind != EGoal::Player)
	{
		const float Distance = static_cast<float>(FVector::Dist(Here, Goal.Location));
		const float Temptation = LitPlayerValue / (1.f + Distance / DistanceScale) * Stubbornness;
		if (Temptation >= Best.Temptation)
		{
			Best.Kind = EGoal::Memory;
			Best.Source = nullptr;
			Best.Location = Goal.Location;
			Best.Temptation = Temptation;
		}
	}
	SetGoal(Best);
}

void UCreatureBehavior_SeekLight::SetGoal(const FGoal& NewGoal)
{
	const bool bSame = NewGoal.Kind == Goal.Kind && NewGoal.Source == Goal.Source;
	Goal = NewGoal;
	if (!bSame)
	{
		bHasMoveGoal = false;
		DrinkTime = 0.f;
		GropeTime = 0.f;
		GropeStepTime = 0.f;
		StuckTime = 0.f;
	}
	SetHunting(IsActive() && Goal.Kind == EGoal::Player);
}

void UCreatureBehavior_SeekLight::SetHunting(bool bNewHunting)
{
	UCreatureBrainComponent* Brain = GetBrain();
	if (bHunting == bNewHunting || !Brain)
	{
		return;
	}
	bHunting = bNewHunting;
	if (bHunting)
	{
		Brain->AddStateTag(CreatureAITags::State_Hunting);
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Hunting);
	}
	else
	{
		Brain->RemoveStateTag(CreatureAITags::State_Hunting);
		Brain->PublishThreatEvent(CreatureAITags::Event_Threat_Lost);
	}
}

// ---------------------------------------------------------------------------------------------
// Seek light: action
// ---------------------------------------------------------------------------------------------

void UCreatureBehavior_SeekLight::OnEnter_Implementation()
{
	bHasMoveGoal = false; // the brain stopped every move
	LastThinkTime = Now();
	StuckTime = 0.f;
	SetHunting(Goal.Kind == EGoal::Player);
}

void UCreatureBehavior_SeekLight::OnExit_Implementation()
{
	// Often to strike: it did not lose the player, so no Event.Threat.Lost.
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->RemoveStateTag(CreatureAITags::State_Hunting);
	}
	bHunting = false;
}

void UCreatureBehavior_SeekLight::GoTo(const FVector& Location)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	if (!Brain || !Pawn || (bHasMoveGoal && FVector::Dist(MoveGoal, Location) < ApexBehaviorPrivate::RepathDistance))
	{
		return;
	}
	// Lamps hang from ceilings: walk to the floor under them.
	FVector Floor = Location;
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld()))
	{
		FNavLocation OnNav;
		if (Nav->ProjectPointToNavigation(Location, OnNav, FVector(250.f, 250.f, 600.f)))
		{
			Floor = OnNav.Location;
		}
	}
	bHasMoveGoal = true;
	MoveGoal = Location;
	Brain->ClearFacing();
	Brain->MoveToLocation(Floor, ECreatureSpeed::Walk, 60.f);
}

void UCreatureBehavior_SeekLight::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return;
	}
	const float Time = Now();
	const float DeltaTime = FMath::Clamp(Time - LastThinkTime, 0.f, 1.f);
	LastThinkTime = Time;

	const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(Pawn);
	if (Apex && Apex->GetPhase() == EApexPhase::Leaving)
	{
		Brain->StopMoving();
		return;
	}

	if (Goal.Kind == EGoal::Player)
	{
		if (const APawn* Player = Knowledge.Target)
		{
			Goal.Location = Player->GetActorLocation();
		}
	}
	else if (!IsSourceAlive(Goal))
	{
		SetGoal(FGoal());
		NextChoiceTime = -1.f;
		return;
	}

	const float Distance = static_cast<float>(FVector::Dist2D(Pawn->GetActorLocation(), Goal.Location));
	const bool bSameFloor = FMath::Abs(Pawn->GetActorLocation().Z - Goal.Location.Z) < 600.f;
	const bool bIdle = !Brain->IsMoving();
	StuckTime = bIdle ? StuckTime + DeltaTime : 0.f;

	if (Goal.Kind == EGoal::Memory && (GropeTime > 0.f || (Distance <= DrinkRange && bSameFloor)))
	{
		Grope(DeltaTime);
		return;
	}
	if (Goal.Kind == EGoal::Lamp || Goal.Kind == EGoal::Lure)
	{
		const float Reach = DrinkRange + (StuckTime > 0.5f ? ApexBehaviorPrivate::ReachMargin : 0.f);
		if (DrinkTime > 0.f || (Distance <= Reach && bSameFloor))
		{
			Drink(DeltaTime);
			return;
		}
	}

	GoTo(Goal.Location);
	if (StuckTime >= ApexBehaviorPrivate::StuckSeconds)
	{
		// As close as it can get, and not close enough.
		Ignore(Goal.Source.Get(), Goal.Kind == EGoal::Player ? ApexBehaviorPrivate::IgnorePlayerSeconds : IgnoreSeconds);
		SetGoal(FGoal());
		NextChoiceTime = -1.f;
	}
}

void UCreatureBehavior_SeekLight::Drink(float DeltaTime)
{
	UCreatureBrainComponent* Brain = GetBrain();
	UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(GetPawn());
	if (!Brain || !Apex)
	{
		return;
	}
	if (DrinkTime <= 0.f)
	{
		Brain->StopMoving();
		Brain->FaceLocation(Goal.Location);
	}
	DrinkTime += FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	StuckTime = 0.f;

	if (Goal.Kind == EGoal::Lure)
	{
		UApexLureComponent* Lure = Cast<UApexLureComponent>(Goal.Source.Get());
		if (!Lure)
		{
			return;
		}
		PendingSatiety += Lure->Drain(LureDrainPerSecond * DeltaTime);
		const bool bEmpty = !Lure->IsTempting();
		if (PendingSatiety > 0.f && (bEmpty || PendingSatiety >= ApexBehaviorPrivate::SatietyStep))
		{
			const float Amount = PendingSatiety;
			PendingSatiety = 0.f;
			Apex->NotifyDrank(Goal.Location, Amount);
		}
		return; // an empty lure stops being a goal at the next think
	}

	if (DrinkTime >= LampDrinkSeconds)
	{
		const FVector Place = Goal.Location;
		Ignore(Goal.Source.Get(), IgnoreSeconds);
		SetGoal(FGoal());
		NextChoiceTime = -1.f;
		Apex->NotifyDrank(Place, LampSatiety); // last: it may end the visit
	}
}

void UCreatureBehavior_SeekLight::Grope(float DeltaTime)
{
	UCreatureBrainComponent* Brain = GetBrain();
	APawn* Pawn = GetPawn();
	if (!Brain || !Pawn)
	{
		return;
	}
	GropeTime += FMath::Max(DeltaTime, KINDA_SMALL_NUMBER);
	GropeStepTime -= DeltaTime;
	StuckTime = 0.f;
	if (GropeTime >= GropeSeconds)
	{
		SetGoal(FGoal());
		NextChoiceTime = -1.f;
		return;
	}
	if (GropeStepTime > 0.f)
	{
		return;
	}
	GropeStepTime = ApexBehaviorPrivate::GropeStepSeconds;
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld()))
	{
		FNavLocation Step;
		if (Nav->GetRandomReachablePointInRadius(Pawn->GetActorLocation(), GropeRadius, Step))
		{
			Brain->MoveToLocation(Step.Location, ECreatureSpeed::Sneak, 40.f);
		}
	}
}

FString UCreatureBehavior_SeekLight::GetDebugState() const
{
	static const TCHAR* Names[] = { TEXT("nothing"), TEXT("player"), TEXT("last lit place"), TEXT("lure"), TEXT("lamp") };
	return FString::Printf(TEXT("%s %.2f%s"), Names[static_cast<int32>(Goal.Kind)], Goal.Temptation,
		DrinkTime > 0.f ? TEXT(" (drinking)") : GropeTime > 0.f ? TEXT(" (groping)") : TEXT(""));
}

// ---------------------------------------------------------------------------------------------
// Drain touch
// ---------------------------------------------------------------------------------------------

float UCreatureBehavior_DrainTouch::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (IsActive())
	{
		return Super::EvaluateScore_Implementation(Knowledge); // finish the swing
	}
	const UCreatureBrainComponent* Brain = GetBrain();
	const UCreatureArchetype* Archetype = Brain ? Brain->GetArchetype() : nullptr;
	const APawn* Pawn = GetPawn();
	const APawn* Player = Knowledge.Target;
	if (!Archetype || !Pawn || !Player || Knowledge.DistanceToTarget > Archetype->Attack.Range)
	{
		return 0.f;
	}
	const UApexCreatureSubsystem* Apex = UApexCreatureSubsystem::Get(Pawn);
	if (Apex && Apex->GetPhase() == EApexPhase::Leaving)
	{
		return 0.f;
	}
	if (Knowledge.bTargetConcealed)
	{
		return 0.f;
	}
	const bool bFelt = Knowledge.bTargetCarriesLight || Knowledge.DistanceToTarget <= BumpRange
		|| ApexLight::MeasureOnPlayer(*Player, Pawn) >= LitThreshold;
	return bFelt && ApexLight::HasClearLine(*Pawn, Player->GetActorLocation(), Player) ? Score : 0.f;
}
