#include "Map/Doors/ShipDoor.h"

#include "ShipWorldTags.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AShipDoor::AShipDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	DoorMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(Root);
	DoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DoorMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	// Only animates while visible and moving; a still door costs nothing.
	DoorMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Root);
	Leaf->SetMobility(EComponentMobility::Movable);
	Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Root);
	Trigger->SetBoxExtent(FVector(250.f, 200.f, 150.f));
	Trigger->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Trigger->SetCollisionProfileName(TEXT("Trigger"));

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->SetBoxExtent(FVector(20.f, 200.f, 150.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Blocker->SetCollisionProfileName(TEXT("BlockAll"));
}

void AShipDoor::BeginPlay()
{
	// Before Super: components (a lock component...) may lock the door in their own BeginPlay.
	bLocked = bStartLocked;

	Super::BeginPlay();

	LeafClosedLocation = Leaf->GetRelativeLocation();
	PlayTo(bStartOpen, true);

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AShipDoor::OnTriggerBegin);
	Trigger->OnComponentEndOverlap.AddDynamic(this, &AShipDoor::OnTriggerEnd);

	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>())
		{
			IM->OnIncidentTriggered.AddUniqueDynamic(this, &AShipDoor::OnIncidentTriggered);
			IM->OnIncidentResolved.AddUniqueDynamic(this, &AShipDoor::OnIncidentResolved);
		}
	}
	if (IsAffectedByActiveIncident())
	{
		ApplyPowerState(true);
	}
}

void AShipDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(this))
	{
		if (UIncidentManager* IM = GI->GetSubsystem<UIncidentManager>())
		{
			IM->OnIncidentTriggered.RemoveDynamic(this, &AShipDoor::OnIncidentTriggered);
			IM->OnIncidentResolved.RemoveDynamic(this, &AShipDoor::OnIncidentResolved);
		}
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AShipDoor::Open()
{
	if (bPowerCut || bWantsOpen)
	{
		return;
	}
	PlayTo(true, false);
}

void AShipDoor::Close()
{
	if (bPowerCut || !bWantsOpen)
	{
		return;
	}
	PlayTo(false, false);
}

void AShipDoor::SetLocked(bool bNewLocked)
{
	bLocked = bNewLocked;
	RefreshFromPawns();
}

bool AShipDoor::UsesLeaf() const
{
	return !OpenAnimation && Leaf && Leaf->GetStaticMesh();
}

void AShipDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Target = bWantsOpen ? 1.f : 0.f;
	LeafAlpha = FMath::FInterpConstantTo(LeafAlpha, Target, DeltaSeconds, (bGentle ? GentleSpeed : 1.f) / FMath::Max(SlideDuration, 0.05f));
	Leaf->SetRelativeLocation(LeafClosedLocation + LeafOpenOffset * FMath::InterpEaseInOut(0.f, 1.f, LeafAlpha, 2.f));
	if (FMath::IsNearlyEqual(LeafAlpha, Target))
	{
		SetActorTickEnabled(false);
	}
}

float AShipDoor::GetOpenedTime() const
{
	if (!OpenAnimation)
	{
		return 0.f;
	}
	const float Length = OpenAnimation->GetPlayLength();
	return OpenedTime > 0.f ? FMath::Min(OpenedTime, Length) : Length;
}

void AShipDoor::PlayTo(bool bOpen, bool bInstant)
{
	const bool bChanged = bWantsOpen != bOpen;
	bWantsOpen = bOpen;
	// A power cut or a lock slams it; only a pawn at the door can ease it.
	bGentle = !bInstant && bLastPawnCrouched && LastPawn.IsValid() && !bLocked;
	const float Speed = bGentle ? FMath::Clamp(GentleSpeed, 0.1f, 1.f) : 1.f;
	GetWorldTimerManager().ClearTimer(BlockerTimer);

	const float Target = bOpen ? GetOpenedTime() : 0.f;
	float Duration = 0.f;

	if (UsesLeaf())
	{
		if (bInstant)
		{
			LeafAlpha = bOpen ? 1.f : 0.f;
			Leaf->SetRelativeLocation(LeafClosedLocation + (bOpen ? LeafOpenOffset : FVector::ZeroVector));
		}
		else
		{
			Duration = FMath::Abs((bOpen ? 1.f : 0.f) - LeafAlpha) * SlideDuration / Speed;
			SetActorTickEnabled(true);
		}
	}
	else if (OpenAnimation && DoorMesh)
	{
		const bool bSameAnim = DoorMesh->GetSingleNodeInstance() && DoorMesh->GetSingleNodeInstance()->GetCurrentAsset() == OpenAnimation;
		const float From = bSameAnim ? DoorMesh->GetPosition() : (bOpen ? 0.f : GetOpenedTime());
		if (!bSameAnim)
		{
			DoorMesh->SetAnimation(OpenAnimation);
		}
		if (bInstant)
		{
			DoorMesh->SetPosition(Target, false);
			DoorMesh->Stop();
		}
		else
		{
			DoorMesh->SetPosition(From, false);
			DoorMesh->SetPlayRate((bOpen ? PlayRate : -PlayRate) * Speed);
			DoorMesh->Play(false);
			Duration = FMath::Abs(Target - From) / FMath::Max(PlayRate * Speed, 0.05f);
			// Stop exactly on the target pose (the open pose may be mid-animation).
			FTimerHandle StopTimer;
			GetWorldTimerManager().SetTimer(StopTimer, FTimerDelegate::CreateWeakLambda(this, [this, Target]()
			{
				if (DoorMesh)
				{
					DoorMesh->Stop();
					DoorMesh->SetPosition(Target, false);
				}
			}), FMath::Max(Duration, 0.01f), false);
		}
	}

	if (bOpen)
	{
		// Let pawns through as soon as the leaves start moving.
		Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		// Solid again once the leaves have met.
		const float BlockDelay = bInstant ? 0.f : Duration * 0.8f;
		if (BlockDelay <= 0.f)
		{
			Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		}
		else
		{
			GetWorldTimerManager().SetTimer(BlockerTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				Blocker->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}), BlockDelay, false);
		}
	}

	if (bChanged && !bInstant)
	{
		if (USoundBase* Sound = bOpen ? OpenSound : CloseSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation(), bGentle ? 0.3f : 1.f, bGentle ? 0.85f : 1.f);
		}
		UGameplayNoiseSubsystem::Report(this, GetActorLocation(), bGentle ? GentleNoiseLoudness : NoiseLoudness, LastPawn.Get(), 0.f, TEXT("Door"));
		if (bOpen)
		{
			OnOpened.Broadcast(this);
		}
		else
		{
			OnClosed.Broadcast(this);
		}
	}
}

bool AShipDoor::CountsAsOpener(AActor* Actor) const
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (!Pawn)
	{
		return false;
	}
	return !bOnlyPlayers || Pawn->IsPlayerControlled();
}

void AShipDoor::NotePawn(AActor* Actor)
{
	LastPawn = Cast<APawn>(Actor);
	const ACharacter* Character = Cast<ACharacter>(Actor);
	bLastPawnCrouched = Character && Character->IsCrouched();
}

void AShipDoor::RefreshFromPawns()
{
	if (!bAutoOpen || bPowerCut)
	{
		return;
	}
	if (PawnsInside > 0 && !bLocked)
	{
		GetWorldTimerManager().ClearTimer(CloseTimer);
		Open();
	}
	else if (bWantsOpen && !GetWorldTimerManager().IsTimerActive(CloseTimer))
	{
		GetWorldTimerManager().SetTimer(CloseTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (PawnsInside == 0 || bLocked)
			{
				Close();
			}
		}), FMath::Max(CloseDelay, 0.01f), false);
	}
}

void AShipDoor::OnTriggerBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
	// One count per pawn: only its root (capsule) counts, not every overlapping component.
	if (!CountsAsOpener(Other) || OtherComp != Other->GetRootComponent())
	{
		return;
	}
	++PawnsInside;
	NotePawn(Other);
	OnPawnApproach.Broadcast(this);

	if (bAutoOpen && (bLocked || bPowerCut) && !bWantsOpen && DeniedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeniedSound, GetActorLocation());
	}
	RefreshFromPawns();
}

void AShipDoor::OnTriggerEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32)
{
	if (!CountsAsOpener(Other) || OtherComp != Other->GetRootComponent())
	{
		return;
	}
	PawnsInside = FMath::Max(0, PawnsInside - 1);
	NotePawn(Other);
	RefreshFromPawns();
}

void AShipDoor::ApplyPowerState(bool bNewPowerCut)
{
	if (bNewPowerCut == bPowerCut)
	{
		return;
	}
	if (bNewPowerCut)
	{
		GetWorldTimerManager().ClearTimer(CloseTimer);
		LastPawn.Reset(); // nobody's hand on it
		if (PowerCutBehavior == EShipDoorPowerCut::ForceClose)
		{
			PlayTo(false, false);
		}
		else if (PowerCutBehavior == EShipDoorPowerCut::ForceOpen)
		{
			PlayTo(true, false);
		}
		bPowerCut = true;
	}
	else
	{
		bPowerCut = false;
		if (bAutoOpen)
		{
			RefreshFromPawns();
		}
	}
}

bool AShipDoor::IsAffectedByActiveIncident() const
{
	UGameInstance* GI = UGameplayStatics::GetGameInstance(this);
	const UIncidentManager* IM = GI ? GI->GetSubsystem<UIncidentManager>() : nullptr;
	return IM && IM->IsSystemAffected(ShipWorldTags::Incident_AffectsSystem_Door, ZoneType, Floor);
}

void AShipDoor::OnIncidentTriggered(FShipIncident Incident)
{
	if (UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Door, ZoneType, Floor))
	{
		ApplyPowerState(true);
	}
}

void AShipDoor::OnIncidentResolved(FShipIncident Incident)
{
	if (UIncidentManager::DoesIncidentAffect(Incident, ShipWorldTags::Incident_AffectsSystem_Door, ZoneType, Floor)
		&& !IsAffectedByActiveIncident())
	{
		ApplyPowerState(false);
	}
}
