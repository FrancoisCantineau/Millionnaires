#include "CreatureBehavior_VentTravel.h"

#include "CreatureBrainComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Modules/ModuleManager.h"
#include "PassageHatch.h"
#include "PassageSubsystem.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, PassagesCreatureBridge)

UCreatureBehavior_VentTravel::UCreatureBehavior_VentTravel()
{
	CooldownAfterFinish = 20.0f;
	MinActiveTime = 1.0f;
	// Inside the ducts only something exceptional may interrupt (OnExit puts it back out anyway).
	LockedInterruptScore = 5000.0f;
}

// --- Choice -------------------------------------------------------------------------------------

bool UCreatureBehavior_VentTravel::IsUsable(const APassageHatch* Hatch) const
{
	return Hatch && Hatch->bCreaturesUse && !Hatch->VentNetwork.IsNone() && Hatch->GetWorld() == GetWorld()
		&& (bKickClosedCovers || Hatch->IsOpen());
}

bool UCreatureBehavior_VentTravel::FindRoute(const FCreatureKnowledge& Knowledge, APassageHatch*& OutEntry, APassageHatch*& OutExit) const
{
	OutEntry = nullptr;
	OutExit = nullptr;
	const APawn* Pawn = GetPawn();
	const UPassageSubsystem* Passages = Pawn ? UPassageSubsystem::Get(Pawn) : nullptr;
	if (!Passages)
	{
		return false;
	}

	TArray<APassageHatch*> Vents;
	for (APassageBase* Passage : Passages->GetPassages())
	{
		APassageHatch* Hatch = Cast<APassageHatch>(Passage);
		if (IsUsable(Hatch))
		{
			Vents.Add(Hatch);
		}
	}

	const FVector Here = Pawn->GetActorLocation();
	const FVector Target = Knowledge.TargetLocation;
	const float WalkDistance = FVector::Dist(Here, Target);
	float BestScore = TNumericLimits<float>::Max();

	for (APassageHatch* In : Vents)
	{
		const float ToEntry = FVector::Dist(Here, In->GetRoomSideLocation());
		if (ToEntry > EntryRadius)
		{
			continue;
		}
		for (APassageHatch* Out : Vents)
		{
			if (Out == In || Out->VentNetwork != In->VentNetwork)
			{
				continue;
			}
			const float ToTarget = FVector::Dist(Out->GetRoomSideLocation(), Target);
			if (ToTarget > ExitRadius || ToTarget < ExitMinDistance || ToTarget > WalkDistance * 0.6f)
			{
				continue;
			}
			// Short walk to the entry, exit close to the player.
			const float RouteScore = ToEntry + ToTarget;
			if (RouteScore < BestScore)
			{
				BestScore = RouteScore;
				OutEntry = In;
				OutExit = Out;
			}
		}
	}
	return OutEntry && OutExit;
}

float UCreatureBehavior_VentTravel::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (IsActive())
	{
		return Score;
	}
	if (!Knowledge.bTargetKnown || Knowledge.DistanceToTarget < MinTargetDistance)
	{
		return 0.0f;
	}
	APassageHatch* In = nullptr;
	APassageHatch* Out = nullptr;
	if (!FindRoute(Knowledge, In, Out))
	{
		return 0.0f;
	}
	return Score * (0.5f + 0.5f * FMath::Clamp(Knowledge.Aggression, 0.0f, 1.0f));
}

// --- Running ------------------------------------------------------------------------------------

void UCreatureBehavior_VentTravel::OnEnter_Implementation()
{
	APassageHatch* In = nullptr;
	APassageHatch* Out = nullptr;
	UCreatureBrainComponent* Brain = GetBrain();
	if (!Brain || !FindRoute(GetKnowledge(), In, Out))
	{
		Phase = EPhase::Done;
		Finish(5.0f);
		return;
	}
	Entry = In;
	Exit = Out;
	Phase = EPhase::GoToEntry;
	if (!Brain->MoveToLocation(In->GetRoomSideLocation(), ECreatureSpeed::Run, 60.0f))
	{
		Phase = EPhase::Done;
		Finish(5.0f);
	}
}

void UCreatureBehavior_VentTravel::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (Phase != EPhase::GoToEntry)
	{
		return;
	}
	UCreatureBrainComponent* Brain = GetBrain();
	const APawn* Pawn = GetPawn();
	const APassageHatch* In = Entry.Get();
	if (!Brain || !Pawn || !In || !Exit.IsValid())
	{
		Phase = EPhase::Done;
		Finish(5.0f);
		return;
	}
	if (Brain->IsMoving())
	{
		return;
	}
	if (FVector::Dist2D(Pawn->GetActorLocation(), In->GetRoomSideLocation()) <= 200.0f)
	{
		EnterDucts();
	}
	else if (!Brain->MoveToLocation(In->GetRoomSideLocation(), ECreatureSpeed::Run, 60.0f))
	{
		Phase = EPhase::Done;
		Finish(5.0f);
	}
}

void UCreatureBehavior_VentTravel::EnterDucts()
{
	APawn* Pawn = GetPawn();
	APassageHatch* In = Entry.Get();
	APassageHatch* Out = Exit.Get();
	if (!Pawn || !In || !Out)
	{
		Phase = EPhase::Done;
		Finish(5.0f);
		return;
	}
	if (!In->IsOpen())
	{
		In->KickOpen(Pawn);
	}

	SetLocked(true);
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->StopMoving();
	}
	SetCreatureHidden(true);

	const float Distance = FVector::Dist(In->GetRoomSideLocation(), Out->GetRoomSideLocation());
	TravelTime = FMath::Clamp(Distance / DuctSpeed, TravelTimeRange.X, FMath::Max(TravelTimeRange.X, TravelTimeRange.Y));
	Elapsed = 0.0f;
	NextKnock = FMath::FRandRange(KnockInterval.X, KnockInterval.Y) * 0.5f;
	Phase = EPhase::InDucts;
}

void UCreatureBehavior_VentTravel::OnTick_Implementation(float DeltaTime)
{
	if (Phase != EPhase::InDucts)
	{
		return;
	}
	const APassageHatch* In = Entry.Get();
	APassageHatch* Out = Exit.Get();
	if (!In || !Out)
	{
		LeaveDucts(Out ? Out : Entry.Get());
		return;
	}

	Elapsed += DeltaTime;
	NextKnock -= DeltaTime;
	if (NextKnock <= 0.0f)
	{
		NextKnock = FMath::FRandRange(KnockInterval.X, FMath::Max(KnockInterval.X, KnockInterval.Y));
		if (KnockSounds.Num() > 0)
		{
			const float Alpha = FMath::Clamp(Elapsed / FMath::Max(TravelTime, 0.1f), 0.0f, 1.0f);
			const FVector Where = FMath::Lerp(In->GetActorLocation(), Out->GetActorLocation(), Alpha);
			if (USoundBase* Sound = KnockSounds[FMath::RandRange(0, KnockSounds.Num() - 1)])
			{
				UGameplayStatics::PlaySoundAtLocation(this, Sound, Where);
			}
		}
	}

	if (Elapsed < TravelTime)
	{
		return;
	}
	const UCreatureBrainComponent* Brain = GetBrain();
	const bool bSeen = bAvoidSeenExit && Brain && Brain->CouldTargetSeeLocation(Out->GetRoomSideLocation());
	if (bSeen && Elapsed < TravelTime + MaxExitWait)
	{
		return; // keeps knocking right behind the grille
	}
	LeaveDucts(Out);
}

void UCreatureBehavior_VentTravel::LeaveDucts(APassageHatch* Through, bool bFinish)
{
	APawn* Pawn = GetPawn();
	Phase = EPhase::Done;
	// Collision back on first, so the teleport can push it out of the wall if needed (same frame:
	// it is never drawn at the entry).
	SetCreatureHidden(false);
	if (Pawn && Through)
	{
		const FVector Location = Through->GetRoomSideLocation();
		const FRotator Facing(0.0f, Through->GetActorRotation().Yaw, 0.0f);
		if (!Pawn->TeleportTo(Location, Facing))
		{
			Pawn->SetActorLocationAndRotation(Location, Facing, false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (!Through->IsOpen())
		{
			Through->KickOpen(Pawn);
		}
	}
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->PlayCreatureSound(ExitSound);
	}
	SetLocked(false);
	if (bFinish)
	{
		Finish();
	}
}

void UCreatureBehavior_VentTravel::OnExit_Implementation()
{
	// Interrupted inside the ducts: never leave the creature invisible somewhere.
	if (bHidden)
	{
		LeaveDucts(Exit.IsValid() ? Exit.Get() : Entry.Get(), false);
	}
	if (Phase == EPhase::GoToEntry)
	{
		if (UCreatureBrainComponent* Brain = GetBrain())
		{
			Brain->StopMoving();
		}
	}
	Phase = EPhase::Done;
	SetLocked(false);
}

void UCreatureBehavior_VentTravel::SetCreatureHidden(bool bHide)
{
	APawn* Pawn = GetPawn();
	if (!Pawn || bHidden == bHide)
	{
		return;
	}
	bHidden = bHide;
	Pawn->SetActorHiddenInGame(bHide);
	Pawn->SetActorEnableCollision(!bHide);
	if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			if (bHide)
			{
				Movement->StopMovementImmediately();
				Movement->DisableMovement();
			}
			else
			{
				Movement->SetMovementMode(MOVE_Walking);
			}
		}
	}
}

FString UCreatureBehavior_VentTravel::GetDebugState() const
{
	switch (Phase)
	{
	case EPhase::GoToEntry:
		return TEXT("to vent");
	case EPhase::InDucts:
		return FString::Printf(TEXT("in ducts %.1f / %.1f s"), Elapsed, TravelTime);
	default:
		return FString();
	}
}
