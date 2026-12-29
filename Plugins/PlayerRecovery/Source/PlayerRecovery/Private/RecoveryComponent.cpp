#include "RecoveryComponent.h"

#include "BodyCarrierComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Controller.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "NativeGameplayTags.h"
#include "PlayerRecoveryModule.h"
#include "RecoveryPoint.h"
#include "Time/GameClockSubsystem.h"
#include "TimerManager.h"

UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Player_KnockedOut, "Event.Player.KnockedOut", "The player blacked out (Sender = player).");
UE_DEFINE_GAMEPLAY_TAG_COMMENT(TAG_Event_Player_Recovered, "Event.Player.Recovered", "The player woke up at a recovery point (Name = point name, Magnitude = hours lost).");

URecoveryComponent::URecoveryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URecoveryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StepTimer);
	}
	Super::EndPlay(EndPlayReason);
}

URecoveryComponent* URecoveryComponent::FindOrAdd(AActor* Actor)
{
	if (!Actor)
	{
		return nullptr;
	}
	URecoveryComponent* Recovery = Actor->FindComponentByClass<URecoveryComponent>();
	if (!Recovery)
	{
		Recovery = NewObject<URecoveryComponent>(Actor, TEXT("RecoveryAuto"));
		Recovery->RegisterComponent();
	}
	return Recovery;
}

void URecoveryComponent::StartRecovery()
{
	UWorld* World = GetWorld();
	if (bRecovering || !World || !GetOwner())
	{
		return;
	}
	bRecovering = true;
	++KnockOutCount;
	UE_LOG(LogPlayerRecovery, Log, TEXT("%s knocked out (%d)."), *GetOwner()->GetName(), KnockOutCount);

	// Waking up at the infirmary does not bring the carried crew member along.
	if (UBodyCarrierComponent* Carrier = GetOwner()->FindComponentByClass<UBodyCarrierComponent>())
	{
		Carrier->ReleaseBody();
	}
	SetInputBlocked(true);
	Fade(0.f, 1.f, FadeOutTime, true);
	OnKnockedOut.Broadcast();
	Publish(TAG_Event_Player_KnockedOut, NAME_None);

	World->GetTimerManager().SetTimer(StepTimer, FTimerDelegate::CreateUObject(this, &URecoveryComponent::WakeUp),
		FMath::Max(0.01f, FadeOutTime + BlackScreenTime), false);
}

void URecoveryComponent::WakeUp()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	if (HoursLost > 0.f)
	{
		if (UGameClockSubsystem* Clock = UGameClockSubsystem::Get(this))
		{
			Clock->AdvanceTime(Clock->HoursToGameSeconds(HoursLost));
		}
	}

	ARecoveryPoint* Point = ARecoveryPoint::FindBest(this, Owner->GetActorLocation());
	OnWakingUp.Broadcast(Point);

	FVector Location = Owner->GetActorLocation();
	FRotator Rotation = Owner->GetActorRotation();
	bool bMove = false;
	if (Point)
	{
		Location = Point->GetActorLocation();
		Rotation = Point->GetActorRotation();
		bMove = true;
	}
	else if (bUsePlayerStartWithoutPoint)
	{
		APawn* Pawn = Cast<APawn>(Owner);
		AGameModeBase* GameMode = World->GetAuthGameMode();
		AActor* Start = (GameMode && Pawn) ? GameMode->FindPlayerStart(Pawn->GetController()) : nullptr;
		if (Start)
		{
			Location = Start->GetActorLocation();
			Rotation = Start->GetActorRotation();
			bMove = true;
		}
	}
	if (bMove)
	{
		Rotation.Pitch = 0.f;
		Rotation.Roll = 0.f;
		Owner->TeleportTo(Location, Rotation, false, true);
		if (APawn* Pawn = Cast<APawn>(Owner))
		{
			if (AController* Controller = Pawn->GetController())
			{
				Controller->SetControlRotation(Rotation);
			}
		}
	}

	UE_LOG(LogPlayerRecovery, Log, TEXT("%s woke up at %s after %.1f hours."), *Owner->GetName(),
		Point ? *Point->GetName() : TEXT("(no recovery point)"), HoursLost);
	OnRecovered.Broadcast(Point);
	if (Point)
	{
		Point->OnSomeoneRecovered(Owner);
	}
	Publish(TAG_Event_Player_Recovered, Point ? Point->GetFName() : NAME_None);

	Fade(1.f, 0.f, FadeInTime, false);
	World->GetTimerManager().SetTimer(StepTimer, FTimerDelegate::CreateUObject(this, &URecoveryComponent::FinishRecovery),
		FMath::Max(0.01f, FadeInTime * 0.5f), false);
}

void URecoveryComponent::FinishRecovery()
{
	// Control comes back half way through the fade-in: waking up, still blurry.
	SetInputBlocked(false);
	bRecovering = false;
}

void URecoveryComponent::SetInputBlocked(bool bBlocked)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC)
	{
		return;
	}
	PC->SetIgnoreMoveInput(bBlocked);
	PC->SetIgnoreLookInput(bBlocked);
	if (bBlocked)
	{
		Pawn->DisableInput(PC);
		PC->DisableInput(PC); // the controller may read the input itself
	}
	else
	{
		Pawn->EnableInput(PC);
		PC->EnableInput(PC);
	}
}

void URecoveryComponent::Fade(float From, float To, float Duration, bool bHold)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (PC && PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(From, To, Duration, FLinearColor::Black, false, bHold);
	}
}

void URecoveryComponent::Publish(const FGameplayTag& Tag, FName Name) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEventWithDetails(Tag, GetOwner(), FGameplayTagContainer(), HoursLost, Name, GetOwner());
	}
}
