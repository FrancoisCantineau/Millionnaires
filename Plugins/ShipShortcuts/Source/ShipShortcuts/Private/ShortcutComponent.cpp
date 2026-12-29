#include "ShortcutComponent.h"

#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "LockableInterface.h"
#include "ShortcutSubsystem.h"
#include "ShortcutTags.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "Shortcuts"

UShortcutComponent::UShortcutComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UShortcutComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->OnShortcutUnlocked.AddDynamic(this, &UShortcutComponent::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.AddDynamic(this, &UShortcutComponent::HandleShortcutsRestored);
		Shortcuts->RegisterPlaced(this);
	}

	// Next tick, so the owner's BeginPlay and the linked actors' have run before OnOpened(bFromSave) fires.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!IsUnlocked())
			{
				LockLinkedActors(true);
			}
			HandleShortcutsRestored();
		}));
		if (SpotDistance > 0.f && ShortcutTag.IsValid())
		{
			// Spread over time: not every shortcut on the same frame.
			World->GetTimerManager().SetTimer(SpotTimer, this, &UShortcutComponent::CheckSpotted, 0.5f, true, FMath::FRandRange(0.5f, 1.f));
		}
	}
}

void UShortcutComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->OnShortcutUnlocked.RemoveDynamic(this, &UShortcutComponent::HandleShortcutUnlocked);
		Shortcuts->OnShortcutsRestored.RemoveDynamic(this, &UShortcutComponent::HandleShortcutsRestored);
		Shortcuts->UnregisterPlaced(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpotTimer);
	}
	Super::EndPlay(EndPlayReason);
}

// --- Spotting -----------------------------------------------------------------------------------

void UShortcutComponent::CheckSpotted()
{
	UShortcutSubsystem* Shortcuts = GetShortcuts();
	const UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	// Unknown only: once spotted or open there is nothing to look for, unless an older save is loaded.
	if (!Shortcuts || !World || !Owner || Shortcuts->GetShortcutState(ShortcutTag) != EShortcutState::Unknown)
	{
		return;
	}
	const APlayerController* Controller = World->GetFirstPlayerController();
	const APawn* Player = Controller ? Controller->GetPawn() : nullptr;
	if (!Player)
	{
		return;
	}
	FVector Eyes;
	FRotator Look;
	Controller->GetPlayerViewPoint(Eyes, Look);
	FVector Center;
	FVector Extent;
	Owner->GetActorBounds(false, Center, Extent);
	const FVector ToOwner = Center - Eyes;
	if (ToOwner.SizeSquared() > FMath::Square(SpotDistance) || FVector::DotProduct(ToOwner.GetSafeNormal(), Look.Vector()) < 0.7f)
	{
		return;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShortcutSpot), false, Player);
	Params.AddIgnoredActor(Owner);
	for (const AActor* Linked : LinkedActors)
	{
		if (Linked)
		{
			Params.AddIgnoredActor(Linked);
		}
	}
	FHitResult Hit;
	if (!World->LineTraceSingleByChannel(Hit, Eyes, Center, ECC_Visibility, Params))
	{
		Shortcuts->SpotShortcut(ShortcutTag, Owner);
	}
}

// --- Opening ------------------------------------------------------------------------------------

bool UShortcutComponent::TryUnlock(AActor* Interactor)
{
	if (IsUnlocked())
	{
		return true;
	}
	if (!IsOnUnlockSide(Interactor))
	{
		ReportWrongSide(Interactor);
		return false;
	}
	ForceUnlock(Interactor);
	return true;
}

void UShortcutComponent::CompleteStep(AActor* Worker)
{
	if (IsUnlocked())
	{
		return;
	}
	if (StepsDone + 1 >= Steps)
	{
		ForceUnlock(Worker);
		return;
	}
	++StepsDone;
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->SetSteps(ShortcutTag, StepsDone);
		Shortcuts->SpotShortcut(ShortcutTag, GetOwner());
		Shortcuts->Publish(ShortcutTags::Event_Shortcut_StepDone, ShortcutTag, GetOwner(), Worker, static_cast<float>(StepsDone));
	}
	OnStep.Broadcast(StepsDone, false);
}

void UShortcutComponent::ForceUnlock(AActor* Opener)
{
	UShortcutSubsystem* Shortcuts = GetShortcuts();
	if (Shortcuts && ShortcutTag.IsValid())
	{
		// Broadcasts OnShortcutUnlocked -> HandleShortcutUnlocked opens every actor with this tag.
		Shortcuts->UnlockShortcut(ShortcutTag, GetOwner(), Opener);
	}
	else
	{
		// No tag: a local, unsaved shortcut.
		ApplyOpenedState(false);
	}
}

void UShortcutComponent::ReportWrongSide(AActor* Interactor)
{
	OnLockedSide.Broadcast(Interactor);
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->SpotShortcut(ShortcutTag, GetOwner());
		Shortcuts->Publish(ShortcutTags::Event_Shortcut_WrongSide, ShortcutTag, GetOwner(), Interactor);
	}
}

bool UShortcutComponent::IsUnlocked() const
{
	if (bOpened)
	{
		return true;
	}
	const UShortcutSubsystem* Shortcuts = GetShortcuts();
	return Shortcuts && Shortcuts->IsShortcutUnlocked(ShortcutTag);
}

bool UShortcutComponent::IsOnUnlockSide(const AActor* Interactor) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Interactor)
	{
		return false;
	}
	const FVector ToInteractor = Interactor->GetActorLocation() - Owner->GetActorLocation();
	switch (OpensFrom)
	{
	case EShortcutSide::Front: return FVector::DotProduct(Owner->GetActorForwardVector(), ToInteractor) >= 0.f;
	case EShortcutSide::Back: return FVector::DotProduct(Owner->GetActorForwardVector(), ToInteractor) <= 0.f;
	case EShortcutSide::Above: return ToInteractor.Z >= 0.f;
	case EShortcutSide::Below: return ToInteractor.Z <= 0.f;
	default: return true;
	}
}

FText UShortcutComponent::GetWrongSideText() const
{
	switch (OpensFrom)
	{
	case EShortcutSide::Above: return GameText::Get(TEXT("Shortcut.Prompt.FromAbove"), LOCTEXT("FromAbove", "Out of reach: it comes down from above"));
	case EShortcutSide::Below: return GameText::Get(TEXT("Shortcut.Prompt.FromBelow"), LOCTEXT("FromBelow", "Bolted from below"));
	default: return GameText::Get(TEXT("Shortcut.Prompt.OtherSide"), LOCTEXT("OtherSide", "Barred on the other side"));
	}
}

// --- State --------------------------------------------------------------------------------------

void UShortcutComponent::HandleShortcutUnlocked(FGameplayTag UnlockedTag)
{
	if (UnlockedTag == ShortcutTag)
	{
		ApplyOpenedState(false);
	}
}

void UShortcutComponent::HandleShortcutsRestored()
{
	const UShortcutSubsystem* Shortcuts = GetShortcuts();
	if (!Shortcuts || !ShortcutTag.IsValid())
	{
		return;
	}
	if (Shortcuts->IsShortcutUnlocked(ShortcutTag))
	{
		ApplyOpenedState(true);
		return;
	}
	ApplyClosedState();
	const int32 Saved = FMath::Clamp(Shortcuts->GetSteps(ShortcutTag), 0, FMath::Max(0, Steps - 1));
	if (Saved != StepsDone)
	{
		StepsDone = Saved;
		OnStep.Broadcast(StepsDone, true);
	}
}

void UShortcutComponent::ApplyOpenedState(bool bFromSave)
{
	if (bOpened)
	{
		return;
	}
	bOpened = true;
	StepsDone = Steps;
	LockLinkedActors(false);
	OnOpened.Broadcast(bFromSave);
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->NotifyPlacedChanged(this);
	}
}

void UShortcutComponent::ApplyClosedState()
{
	if (bOpened)
	{
		bOpened = false;
		StepsDone = 0;
		LockLinkedActors(true);
		OnClosed.Broadcast();
	}
	if (UShortcutSubsystem* Shortcuts = GetShortcuts())
	{
		Shortcuts->NotifyPlacedChanged(this);
	}
}

void UShortcutComponent::LockLinkedActors(bool bLocked) const
{
	for (AActor* Linked : LinkedActors)
	{
		if (Linked)
		{
			ILockableInterface::SetObjectLocked(Linked, bLocked, nullptr);
		}
	}
}

UShortcutSubsystem* UShortcutComponent::GetShortcuts() const
{
	return UShortcutSubsystem::Get(this);
}

#undef LOCTEXT_NAMESPACE
