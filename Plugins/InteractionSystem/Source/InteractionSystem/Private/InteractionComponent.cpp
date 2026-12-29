#include "InteractionComponent.h"

#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InteractionInterface.h"
#include "LockableInterface.h"
#include "Components/PrimitiveComponent.h"
#include "InputTriggers.h"
#include "Interfaces/ActionGateInterface.h"
#include "UI/InteractionWidget.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Action_Interact, "Action.Interact");


UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Native default: the plugin works in any project without editing its tag list.
	InteractInputTag = TAG_Action_Interact;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CheckTimer += DeltaTime;
	if (CheckTimer >= CheckInterval)
	{
		CheckTimer = 0.0f;
		CheckForInteractables();
	}
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PromptWidget)
	{
		PromptWidget->RemoveFromParent();
		PromptWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::Deactivate()
{
	Super::Deactivate();
	SetFocus(nullptr, nullptr);
}

bool UInteractionComponent::CanInteractNow() const
{
	// Nobody at the controls (the player left this body): no prompt, no focus.
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (OwnerPawn && !OwnerPawn->GetController())
	{
		return false;
	}
	if (CanInteractDelegate.IsBound() && !CanInteractDelegate.Execute())
	{
		return false;
	}

	return IActionGateInterface::CanActorPerform(GetOwner(), InteractInputTag);
}

void UInteractionComponent::CheckForInteractables()
{
	FVector CameraLocation;
	FVector CameraDirection;
	if (!CanInteractNow() || !GetCameraViewPoint(CameraLocation, CameraDirection))
	{
		SetFocus(nullptr, nullptr);
		return;
	}

	const FVector TraceEnd = CameraLocation + (CameraDirection * InteractionDistance);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractionTrace), false, GetOwner());

	FHitResult HitResult;
	const bool bHit = GetWorld()->SweepSingleByChannel(
		HitResult,
		CameraLocation,
		TraceEnd,
		FQuat::Identity,
		ECC_Visibility,
		FCollisionShape::MakeSphere(InteractionRadius),
		QueryParams);

	if (bShowDebugTrace)
	{
		DrawDebugLine(GetWorld(), CameraLocation, TraceEnd, bHit ? FColor::Green : FColor::Red, false, CheckInterval, 0, 2.0f);
		if (bHit)
		{
			DrawDebugSphere(GetWorld(), HitResult.Location, InteractionRadius, 12, FColor::Green, false, CheckInterval);
		}
	}

	AActor* HitActor = bHit ? HitResult.GetActor() : nullptr;
	UObject* Interactable = HitActor ? ResolveInteractable(HitActor, HitResult.GetComponent()) : nullptr;
	UObject* Fallback = FallbackInteractable.Get();
	if (!Interactable && Fallback && Fallback->Implements<UInteractionInterface>()
		&& !IInteractionInterface::Execute_GetInteractionDisplayName(Fallback).IsEmpty())
	{
		SetFocus(GetOwner(), Fallback);
	}
	else
	{
		SetFocus(Interactable ? HitActor : nullptr, Interactable);
	}

	// The focused actor's text can change while we look at it (door open / closed...).
	RefreshPrompt();
}

UObject* UInteractionComponent::ResolveInteractable(AActor* Actor, UPrimitiveComponent* HitComponent)
{
	if (!Actor)
	{
		return nullptr;
	}

	auto HasPrompt = [](UObject* Object)
	{
		return !IInteractionInterface::Execute_GetInteractionDisplayName(Object).IsEmpty();
	};

	// 1. The exact component looked at (a slot of a shop window, a button of a panel...).
	if (HitComponent && HitComponent->GetOwner() == Actor && HitComponent->Implements<UInteractionInterface>() && HasPrompt(HitComponent))
	{
		return HitComponent;
	}

	// 2. A locked actor is used through its lock (key reader, keypad component...).
	const bool bLocked = ILockableInterface::IsObjectLocked(Actor);
	TArray<UActorComponent*> InteractableComponents = Actor->GetComponentsByInterface(UInteractionInterface::StaticClass());
	if (bLocked)
	{
		for (UActorComponent* Component : InteractableComponents)
		{
			if (Component && HasPrompt(Component))
			{
				return Component;
			}
		}
	}

	// 3. The actor itself.
	if (Actor->Implements<UInteractionInterface>())
	{
		return Actor;
	}

	// 4. Any component with something to say (an NPC made interactable by a component).
	for (UActorComponent* Component : InteractableComponents)
	{
		if (Component && HasPrompt(Component))
		{
			return Component;
		}
	}
	return nullptr;
}

void UInteractionComponent::SetFocus(AActor* NewFocus, UObject* NewInteractable)
{
	FocusedInteractable = NewInteractable;

	if (FocusedActor == NewFocus)
	{
		return;
	}

	AActor* Previous = FocusedActor;
	FocusedActor = NewFocus;
	RefreshPrompt();
	OnFocusChanged.Broadcast(FocusedActor, Previous);
}

void UInteractionComponent::SetOwnPromptShown(bool bShown)
{
	if (bOwnPromptShown == bShown)
	{
		return;
	}
	bOwnPromptShown = bShown;
	if (!bShown && PromptWidget)
	{
		PromptWidget->RemoveFromParent();
		PromptWidget = nullptr;
	}
	RefreshPrompt();
}

void UInteractionComponent::RefreshPrompt()
{
	if (!PromptWidgetClass || !bOwnPromptShown)
	{
		return;
	}

	if (!PromptWidget)
	{
		if (!FocusedActor)
		{
			return; // created lazily, the first time something is in focus
		}

		// Only the local player gets a prompt. The pawn is usually not possessed yet at BeginPlay,
		// which is why this is not done there.
		const APawn* OwnerPawn = Cast<APawn>(GetOwner());
		APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
		if (!PC || !PC->IsLocalController())
		{
			return;
		}

		PromptWidget = CreateWidget<UInteractionWidget>(PC, PromptWidgetClass);
		if (!PromptWidget)
		{
			return;
		}
		PromptWidget->AddToViewport();
	}

	if (FocusedActor)
	{
		PromptWidget->UpdateInteractionText(GetFocusedInteractionText());
		PromptWidget->SetInteractionVisible(true);
	}
	else
	{
		PromptWidget->SetInteractionVisible(false);
	}
}

bool UInteractionComponent::GetCameraViewPoint(FVector& OutLocation, FVector& OutDirection) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	if (const UCameraComponent* CameraComponent = Owner->FindComponentByClass<UCameraComponent>())
	{
		OutLocation = CameraComponent->GetComponentLocation();
		OutDirection = CameraComponent->GetForwardVector();
		return true;
	}

	FRotator ViewRotation;
	Owner->GetActorEyesViewPoint(OutLocation, ViewRotation);
	OutDirection = ViewRotation.Vector();
	return true;
}

void UInteractionComponent::Interact()
{
	if (!FocusedActor || !CanInteractNow())
	{
		return;
	}

	if (FocusedInteractable && FocusedInteractable->Implements<UInteractionInterface>())
	{
		IInteractionInterface::Execute_Interact(FocusedInteractable, GetOwner());
	}
}

FText UInteractionComponent::GetFocusedInteractionText() const
{
	if (!FocusedActor || !FocusedInteractable || !FocusedInteractable->Implements<UInteractionInterface>())
	{
		return FText::GetEmpty();
	}

	return IInteractionInterface::Execute_GetInteractionDisplayName(FocusedInteractable);
}

void UInteractionComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (InteractInputTag.IsValid() && Tag == InteractInputTag && InteractPress.IsNewPress(TriggerEvent))
	{
		Interact();
	}
}
