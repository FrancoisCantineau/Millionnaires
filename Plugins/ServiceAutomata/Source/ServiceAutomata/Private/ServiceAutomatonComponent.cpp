// UServiceAutomatonComponent: lifetime, identity, speech, movement, save, interaction.
// Jobs are in ServiceAutomatonComponent_Jobs.cpp, power and malfunctions in ServiceAutomatonComponent_Power.cpp.
#include "ServiceAutomatonComponent.h"

#include "AIController.h"
#include "Comfort/PlayerComfort.h"
#include "Components/AudioComponent.h"
#include "Components/LightComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "ServiceAutomataLog.h"
#include "ServiceAutomatonProfile.h"
#include "ServiceSaveSubsystem.h"
#include "ServiceSubsystem.h"
#include "ServiceTags.h"
#include "ServiceTask.h"
#include "Sound/SoundBase.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "ServiceAutomaton"

namespace ServiceAutomatonPrivate
{
	const FName LightTag(TEXT("ServiceLight"));
	const FName SpeechTag(TEXT("ServiceSpeech"));

	/** "Good evening" -> "Go-go-good eve-- evening": a broken voice, readable. */
	FText Stutter(const FText& Text)
	{
		FString Source = Text.ToString();
		if (Source.Len() < 4)
		{
			return Text;
		}
		const int32 Cut = FMath::Clamp(FMath::RandRange(2, 3), 1, Source.Len() - 1);
		const FString Start = Source.Left(Cut);
		FString Result = Start + TEXT("-") + Start + TEXT("-") + Source;
		const int32 Space = Result.Find(TEXT(" "), ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		if (Space > Cut * 3 && FMath::RandBool())
		{
			Result.InsertAt(Space, TEXT("--"));
		}
		return FText::FromString(Result);
	}
}

UServiceAutomatonComponent::UServiceAutomatonComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

// --- Lifetime ---------------------------------------------------------------------------------

void UServiceAutomatonComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	HomeLocation = Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
	bScriptPowered = bStartPowered;
	BatteryLeft = BatterySeconds;

	if (Owner)
	{
		TArray<ULightComponent*> Lights;
		Owner->GetComponents(Lights);
		for (ULightComponent* Light : Lights)
		{
			if (Light && Light->ComponentHasTag(ServiceAutomatonPrivate::LightTag))
			{
				StatusLights.Emplace(Light, Light->Intensity);
			}
		}
		TArray<UTextRenderComponent*> Texts;
		Owner->GetComponents(Texts);
		for (UTextRenderComponent* Text : Texts)
		{
			if (Text && Text->ComponentHasTag(ServiceAutomatonPrivate::SpeechTag))
			{
				SpeechText = Text;
				SpeechText->SetText(FText::GetEmpty());
				break;
			}
		}
		if (Profile && Profile->WalkSpeed > 0.f)
		{
			if (ACharacter* Character = Cast<ACharacter>(Owner))
			{
				Character->GetCharacterMovement()->MaxWalkSpeed = Profile->WalkSpeed;
			}
		}
	}

	if (Profile)
	{
		for (const FServiceRequest& Request : Profile->Requests)
		{
			if (Request.MaxUses >= 0)
			{
				UsesLeft.Add(Request.Id, Request.MaxUses);
			}
		}
	}

	if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
	{
		Save->OnRestored.AddDynamic(this, &UServiceAutomatonComponent::HandleSaveRestored);
	}
	LoadState();

	// Starts working at once (no reboot at the start of the level).
	State = bScriptPowered ? EServiceAutomatonState::Idle : EServiceAutomatonState::Off;
	ApplyLights();
	if (IsPowered())
	{
		ScheduleIdle(FMath::FRandRange(0.5f, 3.f));
		ScheduleChatter();
		ScheduleMalfunctionRoll();
	}
	UpdateTickEnabled();

	// Last: power bridges set the mains in this callback.
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->RegisterAutomaton(this);
	}
}

void UServiceAutomatonComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	AbortJob();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
	{
		Save->OnRestored.RemoveDynamic(this, &UServiceAutomatonComponent::HandleSaveRestored);
	}
	if (UServiceSubsystem* Service = UServiceSubsystem::Get(this))
	{
		Service->UnregisterAutomaton(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UServiceAutomatonComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsPowered())
	{
		UpdateTickEnabled();
		return;
	}

	// Battery.
	if (!bMains)
	{
		BatteryLeft = FMath::Max(0.f, BatteryLeft - DeltaTime);
		if (BatteryLeft <= 0.f)
		{
			RefreshPower();
			return;
		}
	}

	if (State == EServiceAutomatonState::Working)
	{
		AdvanceJob(DeltaTime);
	}

	// Turning toward something (walking robots, when not walking).
	if (bTurning && !IsMoving())
	{
		if (AActor* Owner = GetOwner())
		{
			FRotator Rotation = Owner->GetActorRotation();
			const float NewYaw = FMath::FixedTurn(Rotation.Yaw, DesiredYaw, 240.f * DeltaTime);
			bTurning = !FMath::IsNearlyEqual(FRotator::NormalizeAxis(NewYaw - DesiredYaw), 0.f, 1.f);
			Rotation.Yaw = NewYaw;
			Owner->SetActorRotation(Rotation);
		}
	}

	// Broken lights flicker.
	if (bMalfunctioning)
	{
		const float Flicker = FMath::FRand() < 0.15f ? FMath::FRandRange(0.f, 0.3f) : FMath::FRandRange(0.6f, 1.1f);
		for (const TPair<TWeakObjectPtr<ULightComponent>, float>& Pair : StatusLights)
		{
			if (ULightComponent* Light = Pair.Key.Get())
			{
				Light->SetIntensity(Pair.Value * PlayerComfort::SoftenFlash(Flicker, 1.f));
			}
		}
	}
}

void UServiceAutomatonComponent::UpdateTickEnabled()
{
	const bool bNeedsTick = IsPowered();
	if (IsComponentTickEnabled() != bNeedsTick)
	{
		SetComponentTickEnabled(bNeedsTick);
	}
}

// --- Identity ---------------------------------------------------------------------------------

FText UServiceAutomatonComponent::GetDisplayName() const
{
	if (!DisplayNameOverride.IsEmpty())
	{
		return DisplayNameOverride;
	}
	if (Profile && !Profile->DisplayName.IsEmpty())
	{
		return Profile->DisplayName;
	}
	return GameText::Get(TEXT("Service.DefaultName"), LOCTEXT("DefaultName", "Service automaton"));
}

bool UServiceAutomatonComponent::HasRole(FGameplayTag Role) const
{
	return !Role.IsValid() || (Profile && Profile->Roles.HasTag(Role));
}

FName UServiceAutomatonComponent::GetPersistentId() const
{
	if (!PersistentId.IsNone())
	{
		return PersistentId;
	}
	const AActor* Owner = GetOwner();
	return Owner ? FName(*UWorld::RemovePIEPrefix(Owner->GetPathName())) : NAME_None;
}

FVector UServiceAutomatonComponent::GetAutomatonLocation() const
{
	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
}

void UServiceAutomatonComponent::Publish(const FGameplayTag& EventTag, AActor* Instigator, FName Name, float Magnitude, const FGameplayTagContainer& ExtraTags) const
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FGameplayTagContainer Tags = ExtraTags;
		if (Profile)
		{
			Tags.AppendTags(Profile->Roles);
		}
		Bus->PublishEventWithDetails(EventTag, GetOwner(), Tags, Magnitude, Name, Instigator);
	}
}

// --- Speech -----------------------------------------------------------------------------------

float UServiceAutomatonComponent::Say(const FServiceLine& Line)
{
	if (!IsPowered() || (Line.Text.IsEmpty() && !Line.Sound))
	{
		return 0.f;
	}
	StopSpeaking();

	const FText Text = bMalfunctioning ? ServiceAutomatonPrivate::Stutter(Line.Text) : Line.Text;
	float Duration = FMath::Max(1.5f, Text.ToString().Len() * 0.06f);
	if (Line.Sound)
	{
		const float Pitch = bMalfunctioning ? FMath::FRandRange(0.75f, 1.2f) : 1.f;
		AActor* Owner = GetOwner();
		USceneComponent* Attach = Owner ? Owner->GetRootComponent() : nullptr;
		VoiceAudio = Attach ? UGameplayStatics::SpawnSoundAttached(Line.Sound, Attach, NAME_None, FVector(0.f, 0.f, 60.f), EAttachLocation::KeepRelativeOffset, true, 1.f, Pitch) : nullptr;
		const float SoundLength = Line.Sound->GetDuration();
		// A looping sound reports a duration of 10000 s: treated as unknown.
		if (SoundLength > 0.f && SoundLength < 1000.f)
		{
			Duration = SoundLength / Pitch;
		}
	}

	UWorld* World = GetWorld();
	SpeechEndTime = World ? World->GetTimeSeconds() + Duration : 0.0;
	if (SpeechText)
	{
		SpeechText->SetText(Text);
		if (World)
		{
			World->GetTimerManager().SetTimer(SpeechClearTimer, this, &UServiceAutomatonComponent::ClearSpeech, Duration + 0.5f, false);
		}
	}
	OnSpoke.Broadcast(Text, Line.Sound);
	return Duration;
}

float UServiceAutomatonComponent::SayRandom(const TArray<FServiceLine>& Lines)
{
	return Lines.Num() > 0 ? Say(Lines[FMath::RandHelper(Lines.Num())]) : 0.f;
}

bool UServiceAutomatonComponent::IsSpeaking() const
{
	const UWorld* World = GetWorld();
	return World && World->GetTimeSeconds() < SpeechEndTime;
}

void UServiceAutomatonComponent::StopSpeaking()
{
	if (VoiceAudio)
	{
		VoiceAudio->Stop();
		VoiceAudio = nullptr;
	}
	SpeechEndTime = 0.0;
}

void UServiceAutomatonComponent::ClearSpeech()
{
	if (SpeechText)
	{
		SpeechText->SetText(FText::GetEmpty());
	}
}

// --- Movement ---------------------------------------------------------------------------------

AAIController* UServiceAutomatonComponent::GetAIController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
}

bool UServiceAutomatonComponent::CanMove() const
{
	return GetAIController() != nullptr;
}

bool UServiceAutomatonComponent::MoveToLocation(FVector Goal, float AcceptRadius)
{
	AAIController* AI = GetAIController();
	if (!AI || !IsPowered())
	{
		return false;
	}
	bTurning = false;
	const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Goal, AcceptRadius, /*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true, /*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ false, nullptr, /*bAllowPartialPath*/ true);
	return Result != EPathFollowingRequestResult::Failed;
}

bool UServiceAutomatonComponent::IsMoving() const
{
	const AAIController* AI = GetAIController();
	return AI && AI->GetMoveStatus() == EPathFollowingStatus::Moving;
}

void UServiceAutomatonComponent::StopMoving()
{
	if (AAIController* AI = GetAIController())
	{
		AI->StopMovement();
	}
}

void UServiceAutomatonComponent::FaceLocation(FVector Location)
{
	if (!CanMove())
	{
		return; // machines do not turn
	}
	const FVector Delta = Location - GetAutomatonLocation();
	if (Delta.SizeSquared2D() > 1.f)
	{
		DesiredYaw = Delta.Rotation().Yaw;
		bTurning = true;
	}
}

// --- Save -------------------------------------------------------------------------------------

void UServiceAutomatonComponent::SaveState() const
{
	if (UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this))
	{
		FServiceAutomatonSave Saved;
		Saved.UsesLeft = UsesLeft;
		Saved.bMalfunctioning = bMalfunctioning;
		Save->StoreAutomaton(GetPersistentId(), Saved);
	}
}

void UServiceAutomatonComponent::LoadState()
{
	const UServiceSaveSubsystem* Save = UServiceSaveSubsystem::Get(this);
	FServiceAutomatonSave Saved;
	if (!Save || !Save->FindAutomaton(GetPersistentId(), Saved))
	{
		return;
	}
	for (const TPair<FName, int32>& Pair : Saved.UsesLeft)
	{
		if (UsesLeft.Contains(Pair.Key))
		{
			UsesLeft.Add(Pair.Key, Pair.Value);
		}
	}
	bMalfunctioning = Saved.bMalfunctioning;
}

void UServiceAutomatonComponent::HandleSaveRestored()
{
	UsesLeft.Reset();
	if (Profile)
	{
		for (const FServiceRequest& Request : Profile->Requests)
		{
			if (Request.MaxUses >= 0)
			{
				UsesLeft.Add(Request.Id, Request.MaxUses);
			}
		}
	}
	const bool bWasMalfunctioning = bMalfunctioning;
	bMalfunctioning = false;
	LoadState();
	if (bMalfunctioning && !bWasMalfunctioning)
	{
		bMalfunctioning = false;
		StartMalfunction(-1.f);
	}
	else if (!bMalfunctioning && bWasMalfunctioning)
	{
		bMalfunctioning = true;
		EndMalfunction();
	}
}

// --- Interaction ------------------------------------------------------------------------------

void UServiceAutomatonComponent::Interact_Implementation(AActor* Interactor)
{
	if (!IsPowered())
	{
		return;
	}
	const FName Suggested = GetSuggestedRequest();
	if (!Suggested.IsNone())
	{
		RequestService(Suggested, Interactor);
		return;
	}
	if (State == EServiceAutomatonState::Working && JobKind == EServiceJobKind::Request)
	{
		if (Profile)
		{
			SayRandom(Profile->Voice.Busy);
		}
		return;
	}
	if (Profile && !IsSpeaking())
	{
		SayRandom(bMalfunctioning ? Profile->Voice.Malfunction : Profile->Voice.Idle);
	}
	if (Interactor)
	{
		FaceLocation(Interactor->GetActorLocation());
	}
}

FText UServiceAutomatonComponent::GetInteractionDisplayName_Implementation() const
{
	const FText Name = GetDisplayName();
	switch (State)
	{
	case EServiceAutomatonState::Off:
		return FText::Format(GameText::Get(TEXT("Service.Prompt.Off"), LOCTEXT("PromptOff", "{0} (out of order)")), Name);
	case EServiceAutomatonState::Rebooting:
		return FText::Format(GameText::Get(TEXT("Service.Prompt.Rebooting"), LOCTEXT("PromptRebooting", "{0} (starting up)")), Name);
	default:
		break;
	}
	if (State == EServiceAutomatonState::Working && JobKind == EServiceJobKind::Request)
	{
		return FText::Format(GameText::Get(TEXT("Service.Prompt.Busy"), LOCTEXT("PromptBusy", "{0} (busy)")), Name);
	}
	const FName Suggested = GetSuggestedRequest();
	const FServiceRequest* Request = (Profile && !Suggested.IsNone()) ? Profile->FindRequest(Suggested) : nullptr;
	if (Request)
	{
		return FText::Format(GameText::Get(TEXT("Service.Prompt.Ask"), LOCTEXT("PromptAsk", "Ask {0}: {1}")), Name, Request->DisplayName);
	}
	return FText::Format(GameText::Get(TEXT("Service.Prompt.Talk"), LOCTEXT("PromptTalk", "Talk to {0}")), Name);
}

#undef LOCTEXT_NAMESPACE
