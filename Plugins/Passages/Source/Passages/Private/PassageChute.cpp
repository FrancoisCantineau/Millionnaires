#include "PassageChute.h"

#include "Camera/CameraShakeBase.h"
#include "Components/AudioComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "PassageHandleComponent.h"
#include "PassagesTags.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PassageChute"

namespace PassageChuteHandles
{
	static const FName Enter(TEXT("Enter"));
}

APassageChute::APassageChute()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Hatch = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Hatch"));
	Hatch->SetupAttachment(Root);
	Hatch->SetMobility(EComponentMobility::Movable);

	EntryHandle = CreateDefaultSubobject<UPassageHandleComponent>(TEXT("EntryHandle"));
	EntryHandle->SetupAttachment(Root);
	EntryHandle->HandleId = PassageChuteHandles::Enter;
	EntryHandle->InitBoxExtent(FVector(15.f, 35.f, 30.f));
	EntryHandle->SetRelativeLocation(FVector(10.f, 0.f, 100.f));

	Path = CreateDefaultSubobject<USplineComponent>(TEXT("Path"));
	Path->SetupAttachment(Root);
	// Default: in through the hatch, then down 8 m.
	Path->ClearSplinePoints(false);
	Path->AddSplinePoint(FVector(-30.f, 0.f, 100.f), ESplineCoordinateSpace::Local, false);
	Path->AddSplinePoint(FVector(-120.f, 0.f, -200.f), ESplineCoordinateSpace::Local, false);
	Path->AddSplinePoint(FVector(-200.f, 0.f, -700.f), ESplineCoordinateSpace::Local, false);
	Path->AddSplinePoint(FVector(-400.f, 0.f, -780.f), ESplineCoordinateSpace::Local, true);

	SlideAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SlideAudio"));
	SlideAudio->SetupAttachment(Root);
	SlideAudio->bAutoActivate = false;
}

FText APassageChute::GetDefaultPassageName() const
{
	return GameText::Get(TEXT("Chute.DefaultName"), LOCTEXT("DefaultName", "the chute"));
}

void APassageChute::BeginPlay()
{
	// Before Super: a lock component (AccessControl) on the chute calls ApplyLockState during the
	// components' BeginPlay, and must win over the default.
	bLocked = bStartLocked;
	HatchClosedRotation = Hatch->GetRelativeRotation();
	Super::BeginPlay();
}

void APassageChute::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CurrentRider.IsValid())
	{
		FinishRide(false);
	}
	Super::EndPlay(EndPlayReason);
}

void APassageChute::ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator)
{
	if (bLocked != bNewLocked)
	{
		bLocked = bNewLocked;
		NotifyChanged();
	}
}

void APassageChute::ForceOpen(bool bInstant)
{
	ApplyLockState_Implementation(false, nullptr);
}

// --- Ride ---------------------------------------------------------------------------------------

bool APassageChute::StartRide(ACharacter* Rider)
{
	if (!Rider || bLocked || CurrentRider.IsValid() || Path->GetSplineLength() <= 1.f)
	{
		if (Rider)
		{
			PlaySoundAt(DeniedSound, EntryHandle->GetComponentLocation());
		}
		return false;
	}

	CurrentRider = Rider;
	Distance = 0.f;
	RideSpeed = StartSpeed;

	if (UCharacterMovementComponent* Movement = Rider->GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}
	Rider->SetActorEnableCollision(false);
	Rider->SetActorLocation(Path->GetLocationAtDistanceAlongSpline(0.f, ESplineCoordinateSpace::World), false, nullptr, ETeleportType::TeleportPhysics);

	Hatch->SetRelativeRotation(HatchClosedRotation + HatchOpenRotation);
	PlaySoundAt(HatchSound, Hatch->GetComponentLocation());
	GetWorldTimerManager().SetTimer(HatchTimer, this, &APassageChute::CloseHatch, 1.f, false);

	if (SlideLoop)
	{
		SlideAudio->SetSound(SlideLoop);
		SlideAudio->Play();
	}
	if (RideCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(Rider->GetController()))
		{
			PC->ClientStartCameraShake(RideCameraShake);
		}
	}

	SetActorTickEnabled(true);
	OnRideStarted.Broadcast(this, Rider);
	Publish(PassagesTags::Event_Passage_Ride_Started, Rider);
	return true;
}

void APassageChute::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ACharacter* Rider = CurrentRider.Get();
	if (!Rider)
	{
		FinishRide(false);
		return;
	}

	const float Length = Path->GetSplineLength();
	const FVector Tangent = Path->GetDirectionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	// Going down (tangent Z < 0) speeds up, going up or flat slows down.
	RideSpeed += (Gravity * -Tangent.Z - Friction) * DeltaSeconds;
	RideSpeed = FMath::Clamp(RideSpeed, MinSpeed, FMath::Max(MinSpeed, MaxSpeed));
	Distance = FMath::Min(Distance + RideSpeed * DeltaSeconds, Length);

	const FVector Location = Path->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
	Rider->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	SlideAudio->SetWorldLocation(Location);

	if (Distance >= Length)
	{
		FinishRide(true);
	}
}

void APassageChute::FinishRide(bool bReachedEnd)
{
	SetActorTickEnabled(false);
	SlideAudio->Stop();

	ACharacter* Rider = CurrentRider.Get();
	CurrentRider.Reset();
	if (!Rider)
	{
		return;
	}

	Rider->SetActorEnableCollision(true);
	if (UCharacterMovementComponent* Movement = Rider->GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Falling);
		if (bReachedEnd)
		{
			const FVector ExitDirection = Path->GetDirectionAtDistanceAlongSpline(Path->GetSplineLength(), ESplineCoordinateSpace::World);
			Movement->Velocity = ExitDirection * RideSpeed * ExitSpeedScale;
		}
	}

	if (bReachedEnd)
	{
		const FVector Where = Rider->GetActorLocation();
		PlaySoundAt(LandingSound, Where);
		ReportNoise(Where, LandingNoiseLoudness, LandingNoiseRange, Rider, TEXT("ChuteLanding"));
	}
	OnRideFinished.Broadcast(this, Rider);
	Publish(PassagesTags::Event_Passage_Ride_Finished, Rider);
}

void APassageChute::CloseHatch()
{
	Hatch->SetRelativeRotation(HatchClosedRotation);
}

// --- Handles ------------------------------------------------------------------------------------

void APassageChute::HandleUsed(UPassageHandleComponent* Handle, AActor* User)
{
	if (Handle && Handle->HandleId == PassageChuteHandles::Enter)
	{
		StartRide(Cast<ACharacter>(User));
	}
}

FText APassageChute::GetHandlePrompt(const UPassageHandleComponent* Handle) const
{
	// Locked: empty, so the interaction goes to the lock component (key, tool).
	if (!Handle || Handle->HandleId != PassageChuteHandles::Enter || bLocked || CurrentRider.IsValid())
	{
		return FText::GetEmpty();
	}
	return FText::Format(GameText::Get(TEXT("Chute.Prompt.Enter"), LOCTEXT("Enter", "Slide down {0} (no way back)")), GetPassageName());
}

#undef LOCTEXT_NAMESPACE
