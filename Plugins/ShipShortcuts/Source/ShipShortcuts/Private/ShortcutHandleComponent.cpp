#include "ShortcutHandleComponent.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "ShortcutComponent.h"
#include "Sound/SoundBase.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "Shortcuts"

UShortcutHandleComponent::UShortcutHandleComponent()
{
	InitBoxExtent(FVector(30.f, 50.f, 50.f));
	// Only the interaction trace (visibility) sees it: nothing collides with it.
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetHiddenInGame(true);

	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UShortcutHandleComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UShortcutComponent* Shortcut = GetShortcut())
	{
		Shortcut->OnOpened.AddDynamic(this, &UShortcutHandleComponent::HandleOpened);
		Shortcut->OnClosed.AddDynamic(this, &UShortcutHandleComponent::HandleClosed);
	}
}

void UShortcutHandleComponent::HandleOpened(bool /*bFromSave*/)
{
	StopWork();
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UShortcutHandleComponent::HandleClosed()
{
	Progress01 = 0.f;
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void UShortcutHandleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopWork();
	Super::EndPlay(EndPlayReason);
}

UShortcutComponent* UShortcutHandleComponent::GetShortcut() const
{
	const AActor* Owner = GetOwner();
	return Owner ? Owner->FindComponentByClass<UShortcutComponent>() : nullptr;
}

void UShortcutHandleComponent::Interact_Implementation(AActor* Interactor)
{
	UShortcutComponent* Shortcut = GetShortcut();
	if (!Shortcut || !Interactor || Shortcut->IsUnlocked())
	{
		return;
	}
	if (IsWorking())
	{
		StopWork();
		return;
	}
	if (!Shortcut->IsOnUnlockSide(Interactor))
	{
		if (DeniedSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, DeniedSound, GetComponentLocation());
		}
		Shortcut->ReportWrongSide(Interactor);
		return;
	}

	Worker = Interactor;
	const APawn* WorkerPawn = Cast<APawn>(Interactor);
	bWorkerWasControlled = WorkerPawn && WorkerPawn->GetController();
	NoiseCountdown = 0.f;
	if (WorkSeconds <= 0.f)
	{
		FinishStep();
		return;
	}
	if (WorkLoopSound)
	{
		LoopAudio = UGameplayStatics::SpawnSoundAttached(WorkLoopSound, this);
	}
	SetComponentTickEnabled(true);
	OnWork.Broadcast(true, Progress01);
}

FText UShortcutHandleComponent::GetInteractionDisplayName_Implementation() const
{
	const UShortcutComponent* Shortcut = GetShortcut();
	if (!Shortcut || Shortcut->IsUnlocked())
	{
		return FText::GetEmpty(); // nothing to do: no prompt
	}
	if (IsWorking())
	{
		return GameText::Get(TEXT("Shortcut.Prompt.Stop"), LOCTEXT("PromptStop", "Stop"));
	}
	// The contract does not say who looks: the local player.
	const UWorld* World = GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Shortcut->IsOnUnlockSide(Controller ? Controller->GetPawn() : nullptr))
	{
		return Shortcut->GetWrongSideText();
	}

	const FText Prompt = OpenPrompt.IsEmpty() ? GameText::Get(TEXT("Shortcut.Prompt.Open"), LOCTEXT("PromptOpen", "Open the shortcut")) : OpenPrompt;
	const int32 Percent = FMath::FloorToInt((Shortcut->GetStepsDone() + Progress01) * 100.f / FMath::Max(1, Shortcut->Steps));
	return Percent > 0
		? FText::Format(GameText::Get(TEXT("Shortcut.Prompt.Resume"), LOCTEXT("PromptResume", "{0} ({1}%)")), Prompt, FText::AsNumber(Percent))
		: Prompt;
}

void UShortcutHandleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Hands = Worker.Get();
	const UShortcutComponent* Shortcut = GetShortcut();
	if (!Hands || !Shortcut || Shortcut->IsUnlocked())
	{
		StopWork(); // the worker is gone, or it opened another way
		return;
	}

	FVector Closest;
	const float Distance = GetClosestPointOnCollision(Hands->GetActorLocation(), Closest);
	const float Away = Distance >= 0.f ? Distance : static_cast<float>(FVector::Dist(Hands->GetActorLocation(), GetComponentLocation()));
	// Down for good: the body stays there, another crew member has taken over.
	const APawn* HandsPawn = Cast<APawn>(Hands);
	const bool bLeftBehind = bWorkerWasControlled && HandsPawn && !HandsPawn->GetController();
	if (Away > Reach || bLeftBehind || !Shortcut->IsOnUnlockSide(Hands))
	{
		StopWork();
		return;
	}

	NoiseCountdown -= DeltaTime;
	if (NoiseCountdown <= 0.f && NoiseLoudness > 0.f)
	{
		NoiseCountdown = NoiseInterval;
		UAISense_Hearing::ReportNoiseEvent(this, GetComponentLocation(), NoiseLoudness, Hands, 0.f, TEXT("Shortcut"));
	}

	Progress01 = FMath::Min(1.f, Progress01 + DeltaTime / FMath::Max(0.1f, WorkSeconds));
	if (Progress01 >= 1.f)
	{
		FinishStep();
		return;
	}
	OnWork.Broadcast(true, Progress01);
}

void UShortcutHandleComponent::FinishStep()
{
	AActor* Hands = Worker.Get();
	Progress01 = 0.f;
	StopWork();
	if (UShortcutComponent* Shortcut = GetShortcut())
	{
		Shortcut->CompleteStep(Hands);
	}
}

void UShortcutHandleComponent::StopWork()
{
	const bool bWasWorking = IsWorking();
	Worker.Reset();
	SetComponentTickEnabled(false);
	if (LoopAudio)
	{
		LoopAudio->Stop();
		LoopAudio = nullptr;
	}
	if (bWasWorking)
	{
		OnWork.Broadcast(false, Progress01);
	}
}

#undef LOCTEXT_NAMESPACE
