#include "SabotageSite.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "SabotageCase.h"
#include "SabotageClue.h"
#include "SabotageSubsystem.h"
#include "TimerManager.h"

ASabotageSite::ASabotageSite()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	ClueSpot = CreateDefaultSubobject<USceneComponent>(TEXT("ClueSpot"));
	ClueSpot->SetupAttachment(Root);
}

FName ASabotageSite::GetSiteId() const
{
	return SiteId.IsNone() ? GetFName() : SiteId;
}

bool ASabotageSite::AcceptsAct(const FGameplayTag& ActTag) const
{
	return AcceptedActs.IsEmpty() || ActTag.MatchesAny(AcceptedActs);
}

void ASabotageSite::BeginPlay()
{
	Super::BeginPlay();
	// Next tick: Blueprint subclasses finish their own BeginPlay (zone set by a level script...).
	GetWorldTimerManager().SetTimerForNextTick(this, &ASabotageSite::Register);
}

void ASabotageSite::Register()
{
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->EnsureCaseStarted();
		Sabotage->RegisterSite(this);
	}
}

void ASabotageSite::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(WatchTimer);
	if (USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this))
	{
		Sabotage->UnregisterSite(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASabotageSite::NotifyPreparing(const FSabotageAct& Act)
{
	GetWorldTimerManager().SetTimer(WatchTimer, this, &ASabotageSite::WatchForPlayer, 0.25f, true, 0.25f);
	OnPreparing(Act);
}

void ASabotageSite::NotifyActEnded(const FSabotageAct& Act)
{
	GetWorldTimerManager().ClearTimer(WatchTimer);
	if (Act.Phase == ESabotageActPhase::Interrupted)
	{
		OnCaught(Act);
	}
	else if (Act.Phase == ESabotageActPhase::Committed)
	{
		OnCommitted(Act);
	}
}

void ASabotageSite::WatchForPlayer()
{
	USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Sabotage || !Player)
	{
		return;
	}
	const FSabotageAct Act = Sabotage->GetCurrentAct();
	if (Act.Phase != ESabotageActPhase::Preparing || Act.SiteId != GetSiteId())
	{
		GetWorldTimerManager().ClearTimer(WatchTimer);
		return;
	}
	const FVector Spot = ClueSpot->GetComponentLocation();
	if (FVector::DistSquared(Player->GetActorLocation(), Spot) > FMath::Square(InterruptRadius))
	{
		return;
	}
	if (bInterruptNeedsLineOfSight)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SabotageSiteSight), false);
		Params.AddIgnoredActor(Player);
		Params.AddIgnoredActor(this);
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Player->GetPawnViewLocation(), Spot + FVector(0.f, 0.f, 30.f), ECC_Visibility, Params))
		{
			return;
		}
	}
	Sabotage->InterruptAct(this, Player);
}

void ASabotageSite::SyncClues()
{
	USabotageSubsystem* Sabotage = USabotageSubsystem::Get(this);
	if (!Sabotage || !GetWorld())
	{
		return;
	}
	const TArray<FSabotagePlacedClue> Pending = Sabotage->GetPendingCluesAt(GetSiteId());

	// Remove clues that were examined (or belong to a case that was stopped).
	for (auto It = SpawnedClues.CreateIterator(); It; ++It)
	{
		const FName Id = It.Key();
		const bool bStillPending = Pending.ContainsByPredicate([Id](const FSabotagePlacedClue& Clue) { return Clue.ClueId == Id; });
		if (!bStillPending || !IsValid(It.Value()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}

	const USabotageCase* Case = Sabotage->GetCase();
	for (int32 Index = 0; Index < Pending.Num(); ++Index)
	{
		const FSabotagePlacedClue& Clue = Pending[Index];
		if (SpawnedClues.Contains(Clue.ClueId))
		{
			continue;
		}
		const FSabotageTraitInfo* Info = Case ? Case->FindTraitInfo(Clue.Trait) : nullptr;
		UClass* ClueClass = ASabotageClue::StaticClass();
		if (Info && Info->ClueClass)
		{
			ClueClass = Info->ClueClass.Get();
		}
		else if (Case && Case->DefaultClueClass)
		{
			ClueClass = Case->DefaultClueClass.Get();
		}
		// Several clues at one site: spread them a little.
		FTransform Transform = ClueSpot->GetComponentTransform();
		Transform.AddToTranslation(Transform.GetRotation().RotateVector(FVector(0.f, 35.f * Index, 0.f)));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.Owner = this;
		if (ASabotageClue* Spawned = GetWorld()->SpawnActor<ASabotageClue>(ClueClass, Transform, Params))
		{
			Spawned->Setup(Clue.ClueId, Clue.Trait);
			SpawnedClues.Add(Clue.ClueId, Spawned);
		}
	}
}
