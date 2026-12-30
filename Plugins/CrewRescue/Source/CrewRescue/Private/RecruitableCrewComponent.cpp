#include "RecruitableCrewComponent.h"

#include "AIController.h"
#include "Components/AudioComponent.h"
#include "CrewRescueSubsystem.h"
#include "CrewRescueTags.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RecruitableCrew"

URecruitableCrewComponent::URecruitableCrewComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	DisplayName = GameText::Get(TEXT("CrewRescue.DefaultName"), LOCTEXT("DefaultName", "Crew member"));
}

// --- Lifetime ---------------------------------------------------------------------------------

void URecruitableCrewComponent::BeginPlay()
{
	Super::BeginPlay();
	// Next tick: a director spawning this NPC configures it right after spawn (Blueprint-added
	// components only exist once spawning finished).
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &URecruitableCrewComponent::StartRescue);
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		RestoredHandle = Crew->OnRestored.AddUObject(this, &URecruitableCrewComponent::HandleRestored);
	}
}

void URecruitableCrewComponent::HandleRestored()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(DistressTimer);
	Timers.ClearTimer(ContactTimer);
	Timers.ClearTimer(ReturnTimer);
	UnansweredCalls = 0;
	RescueState = ECrewRescueState::Lost;
	// Next tick: the Dispatch has its own state by then.
	Timers.SetTimerForNextTick(this, &URecruitableCrewComponent::StartRescue);
}

void URecruitableCrewComponent::AnnounceArrival()
{
	UCrewRescueSubsystem* Crew = GetCrewSubsystem();
	if (!Crew || CrewId.IsNone() || Crew->MarkArrived(CrewId))
	{
		Publish(CrewRescueTags::Event_Crew_Arrived, nullptr, Profile, CrewTag);
	}
}

void URecruitableCrewComponent::ConfigurePlacement(FName InCrewId, AActor* InRoomDoor, UObject* InProfile)
{
	if (!InCrewId.IsNone())
	{
		CrewId = InCrewId;
	}
	if (InRoomDoor)
	{
		RoomDoor = InRoomDoor;
	}
	if (InProfile)
	{
		Profile = InProfile;
	}
}

void URecruitableCrewComponent::StartRescue()
{
	const UCrewRescueSubsystem* Crew = GetCrewSubsystem();
	if (Crew && Crew->IsRecruited(CrewId))
	{
		// Already hired in this save: it is in the control room, not here.
		RescueState = ECrewRescueState::Arrived;
		AnnounceArrival(); // saved on the way back
		if (AActor* Owner = GetOwner())
		{
			Owner->SetLifeSpan(0.1f);
		}
		return;
	}
	if (Crew && Crew->IsTaken(CrewId))
	{
		RescueState = ECrewRescueState::Taken;
		if (AActor* Owner = GetOwner())
		{
			Owner->SetLifeSpan(0.1f);
		}
		return;
	}
	if (Crew && Crew->IsFound(CrewId))
	{
		RescueState = ECrewRescueState::Found;
	}

	if (RescueState == ECrewRescueState::Lost)
	{
		ScheduleDistress();
		GetWorld()->GetTimerManager().SetTimer(ContactTimer, this, &URecruitableCrewComponent::CheckContact, 0.5f, true, 1.f);
	}
}

void URecruitableCrewComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DistressTimer);
		World->GetTimerManager().ClearTimer(ContactTimer);
		World->GetTimerManager().ClearTimer(ReturnTimer);
	}
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		Crew->OnRestored.Remove(RestoredHandle);
	}
	Super::EndPlay(EndPlayReason);
}

UCrewRescueSubsystem* URecruitableCrewComponent::GetCrewSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UCrewRescueSubsystem>() : nullptr;
}

const AActor* URecruitableCrewComponent::GetLocalPlayerPawn() const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	return PC ? PC->GetPawn() : nullptr;
}

void URecruitableCrewComponent::SetRescueState(ECrewRescueState NewState)
{
	if (RescueState == NewState)
	{
		return;
	}
	RescueState = NewState;
	OnStateChanged.Broadcast(RescueState);
}

// --- Lost: calls and contact ------------------------------------------------------------------

void URecruitableCrewComponent::ScheduleDistress()
{
	if (DistressLines.Num() == 0)
	{
		return;
	}
	const float Delay = FMath::FRandRange(FMath::Min(DistressInterval.X, DistressInterval.Y), FMath::Max(DistressInterval.X, DistressInterval.Y));
	GetWorld()->GetTimerManager().SetTimer(DistressTimer, this, &URecruitableCrewComponent::CallForHelp, FMath::Max(1.f, Delay), false);
}

void URecruitableCrewComponent::CallForHelp()
{
	if (RescueState != ECrewRescueState::Lost || DistressLines.Num() == 0)
	{
		return;
	}
	const FCrewLine& Line = DistressLines[FMath::RandRange(0, DistressLines.Num() - 1)];
	Speak(Line);
	Publish(CrewRescueTags::Event_Crew_Distress, nullptr, Line.Voice);
	if (bDistressOnIntercom && Line.Voice)
	{
		Publish(CrewRescueTags::Event_Intercom_Broadcast, nullptr, Line.Voice);
	}
	ScheduleDistress();
}

void URecruitableCrewComponent::CheckContact()
{
	const AActor* Player = GetLocalPlayerPawn();
	const AActor* Owner = GetOwner();
	if (!Player || !Owner || RescueState != ECrewRescueState::Lost)
	{
		return;
	}
	if (FVector::DistSquared(Player->GetActorLocation(), Owner->GetActorLocation()) > FMath::Square(ContactRadius))
	{
		return;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CrewContact), false);
	Params.AddIgnoredActor(Player);
	Params.AddIgnoredActor(Owner);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Player->GetActorLocation(), Owner->GetActorLocation(), ECC_Visibility, Params);
	if (!bBlocked)
	{
		MarkFound(const_cast<AActor*>(Player));
	}
}

void URecruitableCrewComponent::MarkFound(AActor* ByWho)
{
	if (RescueState != ECrewRescueState::Lost)
	{
		return;
	}
	SetRescueState(ECrewRescueState::Found);
	GetWorld()->GetTimerManager().ClearTimer(DistressTimer);
	GetWorld()->GetTimerManager().ClearTimer(ContactTimer);
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		Crew->MarkFound(CrewId);
	}
	if (GreetingLines.Num() > 0)
	{
		Speak(GreetingLines[FMath::RandRange(0, GreetingLines.Num() - 1)]);
	}
	Publish(CrewRescueTags::Event_Crew_Found, ByWho, Profile);
}

void URecruitableCrewComponent::RegisterUnansweredCall()
{
	if (RescueState != ECrewRescueState::Lost || MaxUnansweredCalls <= 0)
	{
		return;
	}
	if (++UnansweredCalls >= MaxUnansweredCalls)
	{
		BeTaken();
	}
}

void URecruitableCrewComponent::BeTaken()
{
	if (RescueState != ECrewRescueState::Lost)
	{
		return;
	}
	GetWorld()->GetTimerManager().ClearTimer(DistressTimer);
	GetWorld()->GetTimerManager().ClearTimer(ContactTimer);
	SetRescueState(ECrewRescueState::Taken);
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		Crew->MarkTaken(CrewId);
	}
	Publish(CrewRescueTags::Event_Crew_Taken, nullptr, Profile, CrewTag);
	if (AActor* Owner = GetOwner())
	{
		Owner->Destroy();
	}
}

// --- Talking / hiring -------------------------------------------------------------------------

void URecruitableCrewComponent::Speak(const FCrewLine& Line)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}
	if (Line.Voice)
	{
		if (VoiceAudio)
		{
			VoiceAudio->Stop();
		}
		VoiceAudio = UGameplayStatics::SpawnSoundAttached(Line.Voice, Owner->GetRootComponent());
	}
	LastSpokeTime = GetWorld()->GetTimeSeconds();
	LastLine = Line;
	OnLineSpoken.Broadcast(Line.Subtitle, Line.Voice);
	if (const UCrewRescueSubsystem* Crew = GetCrewSubsystem(); Crew && Crew->OnAnyLineSpoken.IsBound())
	{
		Crew->OnAnyLineSpoken.Broadcast(DisplayName, Line.Subtitle, Line.Voice, Owner);
	}
	else if (bDebugSubtitles && GEngine && !Line.Subtitle.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::White, FString::Printf(TEXT("%s : %s"), *DisplayName.ToString(), *Line.Subtitle.ToString()));
	}
}

UCrewRecruitRequirement* URecruitableCrewComponent::GetUnmetRequirement(AActor* Recruiter) const
{
	for (UCrewRecruitRequirement* Requirement : Requirements)
	{
		if (Requirement && !Requirement->IsMet(GetOwner(), Recruiter))
		{
			return Requirement;
		}
	}
	return nullptr;
}

void URecruitableCrewComponent::Interact_Implementation(AActor* Interactor)
{
	if (RescueState == ECrewRescueState::Lost)
	{
		MarkFound(Interactor);
		return;
	}
	if (RescueState == ECrewRescueState::Found)
	{
		if (UCrewRecruitRequirement* Unmet = GetUnmetRequirement(Interactor))
		{
			if (GetWorld()->GetTimeSeconds() - LastSpokeTime > 2.0)
			{
				Speak(Unmet->UnmetLine);
			}
			return;
		}
		TryRecruit(Interactor);
	}
}

FText URecruitableCrewComponent::GetInteractionDisplayName_Implementation() const
{
	switch (RescueState)
	{
	case ECrewRescueState::Lost:
		return FText::Format(GameText::Get(TEXT("CrewRescue.Prompt.Talk"), LOCTEXT("PromptLost", "Talk to {0}")), DisplayName);
	case ECrewRescueState::Found:
	{
		AActor* Viewer = const_cast<AActor*>(GetLocalPlayerPawn());
		if (const UCrewRecruitRequirement* Unmet = GetUnmetRequirement(Viewer))
		{
			return Unmet->UnmetText.IsEmpty()
				? FText::Format(GameText::Get(TEXT("CrewRescue.Prompt.Waiting"), LOCTEXT("PromptWaiting", "{0} can't follow you yet")), DisplayName)
				: FText::Format(GameText::Get(TEXT("CrewRescue.Prompt.Needs"), LOCTEXT("PromptNeeds", "{0}: {1}")), DisplayName, Unmet->UnmetText);
		}
		return FText::Format(GameText::Get(TEXT("CrewRescue.Prompt.Recruit"), LOCTEXT("PromptRecruit", "Recruit {0}")), DisplayName);
	}
	default:
		return FText::GetEmpty();
	}
}

bool URecruitableCrewComponent::TryRecruit(AActor* Recruiter)
{
	if (RescueState != ECrewRescueState::Found || GetUnmetRequirement(Recruiter))
	{
		return false;
	}
	for (UCrewRecruitRequirement* Requirement : Requirements)
	{
		if (Requirement)
		{
			Requirement->Fulfil(GetOwner(), Recruiter);
		}
	}

	SetRescueState(ECrewRescueState::Recruited);
	if (UCrewRescueSubsystem* Crew = GetCrewSubsystem())
	{
		Crew->MarkRecruited(CrewId);
	}
	if (RecruitedLines.Num() > 0)
	{
		Speak(RecruitedLines[FMath::RandRange(0, RecruitedLines.Num() - 1)]);
	}
	Publish(CrewRescueTags::Event_Crew_Recruited, Recruiter, Profile, CrewTag);

	GetWorld()->GetTimerManager().SetTimer(ReturnTimer, this, &URecruitableCrewComponent::UpdateReturn, 1.f, true, 2.f);
	return true;
}

void URecruitableCrewComponent::UpdateReturn()
{
	AActor* Owner = GetOwner();
	APawn* Pawn = Cast<APawn>(Owner);
	if (!Owner)
	{
		return;
	}

	// Nearest rally point (control room).
	AActor* Rally = nullptr;
	float RallyDistSq = TNumericLimits<float>::Max();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(RallyPointTag))
		{
			const float DistSq = FVector::DistSquared(It->GetActorLocation(), Owner->GetActorLocation());
			if (DistSq < RallyDistSq)
			{
				RallyDistSq = DistSq;
				Rally = *It;
			}
		}
	}

	auto Arrive = [this, Owner]()
	{
		GetWorld()->GetTimerManager().ClearTimer(ReturnTimer);
		SetRescueState(ECrewRescueState::Arrived);
		AnnounceArrival();
		Owner->Destroy();
	};

	if (Rally && RallyDistSq < FMath::Square(300.f))
	{
		Arrive();
		return;
	}

	AAIController* AI = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	const AActor* Player = GetLocalPlayerPawn();
	if (ReturnMode == ECrewReturnMode::FollowPlayer && AI && Player)
	{
		AI->MoveToActor(const_cast<AActor*>(Player), 180.f);
		return;
	}

	if (AI && Rally)
	{
		AI->MoveToActor(Rally, 100.f);
	}

	// Returning alone: vanish once out of the player's sight (it took the service ducts).
	if (ReturnMode == ECrewReturnMode::ReturnAlone && Player)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(CrewReturn), false);
		Params.AddIgnoredActor(Player);
		Params.AddIgnoredActor(Owner);
		FHitResult Hit;
		const bool bHidden = GetWorld()->LineTraceSingleByChannel(Hit, Player->GetActorLocation(), Owner->GetActorLocation(), ECC_Visibility, Params);
		if (bHidden || FVector::DistSquared(Player->GetActorLocation(), Owner->GetActorLocation()) > FMath::Square(2500.f))
		{
			Arrive();
		}
	}
}

void URecruitableCrewComponent::Publish(const FGameplayTag& EventTag, AActor* Who, UObject* Payload, const FGameplayTag& Extra)
{
	UGameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus || !GetOwner())
	{
		return;
	}
	FEventContext Context = FEventContext::Make(EventTag, GetOwner(), Who);
	Context.Payload = Payload;
	if (Extra.IsValid())
	{
		Context.AdditionalTags.AddTag(Extra);
	}
	Bus->Broadcast(EventTag, Context);
}

#undef LOCTEXT_NAMESPACE
