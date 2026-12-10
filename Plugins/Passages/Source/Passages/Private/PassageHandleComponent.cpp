#include "PassageHandleComponent.h"

#include "PassageBase.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UPassageHandleComponent::UPassageHandleComponent()
{
	InitBoxExtent(FVector(10.f, 20.f, 20.f));
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);
}

void UPassageHandleComponent::Interact_Implementation(AActor* Interactor)
{
	if (APassageBase* Passage = Cast<APassageBase>(GetOwner()))
	{
		Passage->HandleUsed(this, Interactor);
	}
}

bool UPassageHandleComponent::IsAimedAtByLocalPlayer() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Viewer = PC ? PC->GetPawn() : nullptr;
	if (!Viewer)
	{
		return false;
	}

	FVector Start;
	FVector Direction;
	if (const UCameraComponent* Camera = Viewer->FindComponentByClass<UCameraComponent>())
	{
		Start = Camera->GetComponentLocation();
		Direction = Camera->GetForwardVector();
	}
	else
	{
		FRotator ViewRotation;
		Viewer->GetActorEyesViewPoint(Start, ViewRotation);
		Direction = ViewRotation.Vector();
	}

	// Box in its own space, slightly fattened (the interaction trace is a small sphere).
	const FTransform BoxTransform = GetComponentTransform();
	const FVector LocalStart = BoxTransform.InverseTransformPosition(Start);
	const FVector LocalEnd = BoxTransform.InverseTransformPosition(Start + Direction * 500.f);
	const FVector Extent = GetUnscaledBoxExtent() + FVector(8.f);
	return FMath::LineBoxIntersection(FBox(-Extent, Extent), LocalStart, LocalEnd, LocalEnd - LocalStart);
}

FText UPassageHandleComponent::GetInteractionDisplayName_Implementation() const
{
	if (bRequireAim && !IsAimedAtByLocalPlayer())
	{
		return FText::GetEmpty();
	}
	const APassageBase* Passage = Cast<APassageBase>(GetOwner());
	return Passage ? Passage->GetHandlePrompt(this) : FText::GetEmpty();
}
