#include "InteractionComponent.h"

#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InteractionInterface.h"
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

bool UInteractionComponent::CanInteractNow() const
{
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
		SetFocusedActor(nullptr);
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
	SetFocusedActor(HitActor && HitActor->Implements<UInteractionInterface>() ? HitActor : nullptr);

	// The focused actor's text can change while we look at it (door open / closed...).
	RefreshPrompt();
}

void UInteractionComponent::SetFocusedActor(AActor* NewFocus)
{
	if (FocusedActor == NewFocus)
	{
		return;
	}

	AActor* Previous = FocusedActor;
	FocusedActor = NewFocus;
	RefreshPrompt();
	OnFocusChanged.Broadcast(FocusedActor, Previous);
}

void UInteractionComponent::RefreshPrompt()
{
	if (!PromptWidgetClass)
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

	if (FocusedActor->Implements<UInteractionInterface>())
	{
		IInteractionInterface::Execute_Interact(FocusedActor, GetOwner());
	}
}

FText UInteractionComponent::GetFocusedInteractionText() const
{
	if (!FocusedActor || !FocusedActor->Implements<UInteractionInterface>())
	{
		return FText::GetEmpty();
	}

	return IInteractionInterface::Execute_GetInteractionDisplayName(FocusedActor);
}

void UInteractionComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (InteractInputTag.IsValid() && Tag == InteractInputTag && InteractPress.IsNewPress(TriggerEvent))
	{
		Interact();
	}
}
