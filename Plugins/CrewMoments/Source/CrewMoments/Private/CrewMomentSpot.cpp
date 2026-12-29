#include "CrewMomentSpot.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CrewMomentsLog.h"
#include "CrewMomentsSettings.h"
#include "CrewMomentsSubsystem.h"
#include "CrewMomentsTags.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

ACrewMomentSpot::ACrewMomentSpot()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);

	MusicAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MusicAudio"));
	MusicAudio->SetupAttachment(Root);
	MusicAudio->bAutoActivate = false;

	VoiceAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("VoiceAudio"));
	VoiceAudio->SetupAttachment(Root);
	VoiceAudio->bAutoActivate = false;
}

void ACrewMomentSpot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(LineTimer);
	Super::EndPlay(EndPlayReason);
}

void ACrewMomentSpot::Interact_Implementation(AActor* Interactor)
{
	StartMoment(Interactor);
}

FText ACrewMomentSpot::GetInteractionDisplayName_Implementation() const
{
	if (bBusy || !Activity)
	{
		return FText::GetEmpty();
	}
	// The prompt reads the looking player's inventory (records, keepsakes).
	const APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return Activity->GetPrompt(PC ? PC->GetPawn() : nullptr, this);
}

bool ACrewMomentSpot::StartMoment(AActor* Player)
{
	UCrewMomentsSubsystem* Moments = UCrewMomentsSubsystem::Get(this);
	ICrewMomentsCrew* Crew = Moments ? Moments->GetCrew() : nullptr;
	if (bBusy || !Activity || !Moments || !Activity->GetUnavailableReason(Player, this).IsEmpty())
	{
		return false;
	}
	FCrewMomentOutcome Outcome;
	if (!Activity->Run(Player, this, Outcome))
	{
		return false;
	}

	if (Outcome.Music)
	{
		MusicAudio->Stop();
		MusicAudio->SetSound(Outcome.Music);
		MusicAudio->Play();
	}
	OnMomentStarted.Broadcast(Outcome);
	if (!Outcome.bCounts)
	{
		return true;
	}

	const FGameplayTag ContextTag = Activity->GetContextTag();
	Moments->StartCooldown(ContextTag, Activity->CooldownHours);
	const FCrewScene* Scene = Moments->PickScene(Outcome.SceneContexts, Outcome.Participants, Outcome.FocusMember);
	for (const TPair<FName, float>& Relief : Outcome.Relief)
	{
		const float Extra = Scene ? Scene->ExtraRelief01 : 0.f;
		if (Crew && !FMath::IsNearlyZero(Relief.Value + Extra))
		{
			Crew->ChangeStress(Relief.Key, -(Relief.Value + Extra));
		}
	}

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		FEventContext Context = FEventContext::Make(CrewMomentsTags::Event_Morale_Moment, this, Player);
		Context.AdditionalTags = Outcome.SceneContexts;
		Context.Magnitude = static_cast<float>(Outcome.Participants.Num());
		Context.Name = Outcome.FocusMember;
		Bus->Broadcast(CrewMomentsTags::Event_Morale_Moment, Context);
	}

	if (!Scene)
	{
		return true;
	}
	UE_LOG(LogCrewMoments, Log, TEXT("Moment %s: scene %s with %d member(s)."), *ContextTag.ToString(), *Scene->SceneId.ToString(), Outcome.Participants.Num());
	Moments->MarkSeen(*Scene);

	// Lines with no named speaker go to a participant, not the one who just spoke.
	Queue.Reset();
	FName Previous;
	for (const FCrewSceneLine& Line : Scene->Lines)
	{
		FQueuedLine& Queued = Queue.AddDefaulted_GetRef();
		Queued.Speaker = Line.Speaker;
		if (Queued.Speaker.IsNone() && Outcome.Participants.Num() > 0)
		{
			TArray<FName> Pool = Outcome.Participants;
			if (Pool.Num() > 1)
			{
				Pool.Remove(Previous);
			}
			Queued.Speaker = Pool[FMath::RandRange(0, Pool.Num() - 1)];
		}
		Queued.Text = Line.Text;
		Queued.Voice = Line.Voice;
		Previous = Queued.Speaker;
	}
	bBusy = true;
	PlayNextLine();
	return true;
}

FText ACrewMomentSpot::GetSpeakerName(FName MemberId) const
{
	const UCrewMomentsSubsystem* Moments = UCrewMomentsSubsystem::Get(this);
	FCrewMomentMember Member;
	return Moments && Moments->FindMember(MemberId, Member) && !Member.Name.IsEmpty() ? Member.Name : FText::FromName(MemberId);
}

void ACrewMomentSpot::PlayNextLine()
{
	if (Queue.Num() == 0)
	{
		FinishScene();
		return;
	}
	const FQueuedLine Line = Queue[0];
	Queue.RemoveAt(0);

	const UCrewMomentsSettings* Settings = GetDefault<UCrewMomentsSettings>();
	const FText Name = GetSpeakerName(Line.Speaker);
	float Duration = Settings->MinLineSeconds + Settings->SecondsPerCharacter * static_cast<float>(Line.Text.ToString().Len());
	if (Line.Voice)
	{
		VoiceAudio->Stop();
		VoiceAudio->SetSound(Line.Voice);
		VoiceAudio->Play();
		Duration = FMath::Max(0.5f, Line.Voice->GetDuration());
	}
	OnLineSpoken.Broadcast(Name, Line.Text, Line.Voice);
	if (const UCrewMomentsSubsystem* Moments = UCrewMomentsSubsystem::Get(this); Moments && Moments->OnAnyLineSpoken.IsBound())
	{
		Moments->OnAnyLineSpoken.Broadcast(Name, Line.Text, Line.Voice, this);
	}
	else if (Settings->bDebugSubtitles && GEngine && !Line.Text.IsEmpty())
	{
		GEngine->AddOnScreenDebugMessage(-1, Duration + 1.f, FColor(200, 230, 255), FString::Printf(TEXT("%s : %s"), *Name.ToString(), *Line.Text.ToString()));
	}
	GetWorldTimerManager().SetTimer(LineTimer, this, &ACrewMomentSpot::PlayNextLine, Duration + Settings->LineGapSeconds, false);
}

void ACrewMomentSpot::FinishScene()
{
	bBusy = false;
	OnMomentEnded.Broadcast();
}
