// UServiceAutomatonComponent: requests, jobs (lists of steps), idle routines, chatter.
#include "ServiceAutomatonComponent.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "ServiceAutomataLog.h"
#include "ServiceAutomatonProfile.h"
#include "ServiceTags.h"
#include "ServiceTask.h"
#include "ServiceTasks.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "ServiceAutomaton"

// --- Asking -----------------------------------------------------------------------------------

FText UServiceAutomatonComponent::GetUnavailableReason(FName RequestId) const
{
	const FServiceRequest* Request = Profile ? Profile->FindRequest(RequestId) : nullptr;
	if (!Request)
	{
		return GameText::Get(TEXT("Service.Reason.Unknown"), LOCTEXT("ReasonUnknown", "unavailable"));
	}
	if (!IsPowered())
	{
		return GameText::Get(TEXT("Service.Reason.Off"), LOCTEXT("ReasonOff", "out of order"));
	}
	if (State == EServiceAutomatonState::Rebooting)
	{
		return GameText::Get(TEXT("Service.Reason.Rebooting"), LOCTEXT("ReasonRebooting", "starting up"));
	}
	if (State == EServiceAutomatonState::Working && JobKind == EServiceJobKind::Request)
	{
		return GameText::Get(TEXT("Service.Reason.Busy"), LOCTEXT("ReasonBusy", "busy"));
	}
	if (GetUsesLeft(RequestId) == 0)
	{
		return GameText::Get(TEXT("Service.Reason.Empty"), LOCTEXT("ReasonEmpty", "empty"));
	}
	const double* Ready = ReadyAt.Find(RequestId);
	const UWorld* World = GetWorld();
	if (Ready && World && World->GetTimeSeconds() < *Ready)
	{
		return GameText::Get(TEXT("Service.Reason.Cooldown"), LOCTEXT("ReasonCooldown", "please wait"));
	}
	return FText::GetEmpty();
}

FName UServiceAutomatonComponent::GetSuggestedRequest() const
{
	if (!Profile)
	{
		return NAME_None;
	}
	// The first offered request that can be served now (a drink on cooldown lets the next one
	// through: the prompt alternates naturally), else the first not empty, else the first.
	FName FirstOffered;
	FName FirstNotEmpty;
	for (const FServiceRequest& Request : Profile->Requests)
	{
		if (!Request.bOfferOnBody)
		{
			continue;
		}
		if (FirstOffered.IsNone())
		{
			FirstOffered = Request.Id;
		}
		if (FirstNotEmpty.IsNone() && GetUsesLeft(Request.Id) != 0)
		{
			FirstNotEmpty = Request.Id;
		}
		if (GetUnavailableReason(Request.Id).IsEmpty())
		{
			return Request.Id;
		}
	}
	// Nothing available: still offer one (the automaton says why).
	return !FirstNotEmpty.IsNone() ? FirstNotEmpty : FirstOffered;
}

int32 UServiceAutomatonComponent::GetUsesLeft(FName RequestId) const
{
	const int32* Found = UsesLeft.Find(RequestId);
	return Found ? *Found : -1;
}

void UServiceAutomatonComponent::RefillRequest(FName RequestId, int32 Amount)
{
	const FServiceRequest* Request = Profile ? Profile->FindRequest(RequestId) : nullptr;
	if (!Request || Request->MaxUses < 0)
	{
		return;
	}
	int32& Left = UsesLeft.FindOrAdd(RequestId);
	Left = Amount < 0 ? Request->MaxUses : FMath::Min(Request->MaxUses, Left + Amount);
	SaveState();
}

bool UServiceAutomatonComponent::RefuseRequest(FName RequestId, AActor* Requester, const TArray<FServiceLine>& Lines, const FText& Fallback)
{
	if (Lines.Num() > 0)
	{
		SayRandom(Lines);
	}
	else if (!Fallback.IsEmpty())
	{
		FServiceLine Line;
		Line.Text = Fallback;
		Say(Line);
	}
	Publish(ServiceTags::Event_Service_RequestRefused, Requester, RequestId);
	return false;
}

FName UServiceAutomatonComponent::PickWrongRequest(FName Asked) const
{
	TArray<FName> Others;
	for (const FServiceRequest& Request : Profile->Requests)
	{
		if (Request.Id != Asked && Request.Tasks.Num() > 0 && GetUsesLeft(Request.Id) != 0)
		{
			Others.Add(Request.Id);
		}
	}
	return Others.Num() > 0 ? Others[FMath::RandHelper(Others.Num())] : Asked;
}

bool UServiceAutomatonComponent::RequestService(FName RequestId, AActor* Requester)
{
	const FServiceRequest* Request = Profile ? Profile->FindRequest(RequestId) : nullptr;
	if (!Request)
	{
		UE_LOG(LogServiceAutomata, Warning, TEXT("%s: no request %s in its profile"), *GetNameSafe(GetOwner()), *RequestId.ToString());
		return false;
	}
	if (!IsPowered() || State == EServiceAutomatonState::Rebooting)
	{
		Publish(ServiceTags::Event_Service_RequestRefused, Requester, RequestId);
		return false; // a dead machine says nothing
	}
	if (Requester)
	{
		FaceLocation(Requester->GetActorLocation());
	}
	if (State == EServiceAutomatonState::Working && JobKind == EServiceJobKind::Request)
	{
		return RefuseRequest(RequestId, Requester, Profile->Voice.Busy,
			GameText::Get(TEXT("Service.Line.Busy"), LOCTEXT("LineBusy", "One moment, please.")));
	}
	if (GetUsesLeft(RequestId) == 0)
	{
		return RefuseRequest(RequestId, Requester, Request->EmptyLines,
			GameText::Get(TEXT("Service.Line.Empty"), LOCTEXT("LineEmpty", "I'm afraid we are out of it.")));
	}
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (const double* Ready = ReadyAt.Find(RequestId); Ready && Now < *Ready)
	{
		return RefuseRequest(RequestId, Requester, Profile->Voice.Busy,
			GameText::Get(TEXT("Service.Line.Busy"), LOCTEXT("LineBusy", "One moment, please.")));
	}

	// A broken automaton refuses, or does something else.
	FName Served = RequestId;
	if (bMalfunctioning)
	{
		if (FMath::FRand() < Profile->RefuseChance)
		{
			return RefuseRequest(RequestId, Requester, Profile->Voice.Malfunction, FText::GetEmpty());
		}
		if (FMath::FRand() < Profile->WrongRequestChance)
		{
			Served = PickWrongRequest(RequestId);
		}
	}
	const FServiceRequest* ServedRequest = Profile->FindRequest(Served);
	if (!ServedRequest)
	{
		return false;
	}

	if (int32* Left = UsesLeft.Find(Served); Left && *Left > 0)
	{
		--(*Left);
		SaveState();
	}
	if (ServedRequest->CooldownSeconds > 0.f)
	{
		ReadyAt.Add(Served, Now + ServedRequest->CooldownSeconds);
	}

	UE_LOG(LogServiceAutomata, Log, TEXT("%s serves %s to %s%s"), *GetNameSafe(GetOwner()), *Served.ToString(), *GetNameSafe(Requester),
		Served != RequestId ? TEXT(" (malfunction: wrong request)") : TEXT(""));

	const bool bStartsWithLine = ServedRequest->Tasks.Num() > 0 && ServedRequest->Tasks[0] && ServedRequest->Tasks[0]->IsA<UServiceTask_Say>();
	if (!bStartsWithLine)
	{
		SayRandom(Profile->Voice.Acknowledge);
	}
	Publish(ServiceTags::Event_Service_RequestStarted, Requester, Served);
	StartJob(ServedRequest->Tasks, EServiceJobKind::Request, Served, Requester);
	return true;
}

void UServiceAutomatonComponent::CancelJob()
{
	const bool bWasRequest = JobKind == EServiceJobKind::Request;
	const FName Id = JobRequestId;
	AActor* Requester = JobRequester.Get();
	AbortJob();
	if (bWasRequest)
	{
		OnRequestFinished.Broadcast(Id, Requester, false);
	}
	if (IsPowered() && State != EServiceAutomatonState::Rebooting)
	{
		ScheduleIdle();
	}
}

UServiceTask* UServiceAutomatonComponent::GetCurrentTask() const
{
	return JobTasks.IsValidIndex(JobIndex) ? JobTasks[JobIndex].Get() : nullptr;
}

// --- Jobs -------------------------------------------------------------------------------------

void UServiceAutomatonComponent::StartJob(const TArray<TObjectPtr<UServiceTask>>& Templates, EServiceJobKind Kind, FName RequestId, AActor* Requester)
{
	AbortJob();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IdleTimer);
	}

	for (const TObjectPtr<UServiceTask>& Template : Templates)
	{
		if (Template)
		{
			// Each run works on its own copy: tasks keep their state in their members.
			JobTasks.Add(DuplicateObject<UServiceTask>(Template, this));
		}
	}
	JobKind = Kind;
	JobRequestId = RequestId;
	JobRequester = Requester;
	JobIndex = 0;
	bStepStarted = false;
	++JobSerial;
	State = EServiceAutomatonState::Working;
	UpdateTickEnabled();

	// Instant steps run now; the rest is ticked.
	AdvanceJob(0.f);
}

void UServiceAutomatonComponent::AdvanceJob(float DeltaSeconds)
{
	const uint32 Serial = JobSerial;
	// A few instant steps per frame at most (lines that do not wait, events...).
	for (int32 Guard = 0; Guard < 16; ++Guard)
	{
		if (Serial != JobSerial || State != EServiceAutomatonState::Working)
		{
			return; // the job changed during a step (power cut, cancel, new request)
		}
		if (!JobTasks.IsValidIndex(JobIndex))
		{
			FinishJob(true);
			return;
		}
		UServiceTask* Task = JobTasks[JobIndex];
		AActor* Requester = JobRequester.Get();
		EServiceTaskStatus Status;
		if (!bStepStarted)
		{
			bStepStarted = true;
			Status = Task->StartTask(this, Requester);
		}
		else
		{
			Status = Task->TickTask(this, Requester, DeltaSeconds);
		}
		if (Serial != JobSerial)
		{
			return;
		}
		if (Status == EServiceTaskStatus::Running)
		{
			return;
		}
		if (Status == EServiceTaskStatus::Failed && !Task->bContinueOnFailure)
		{
			UE_LOG(LogServiceAutomata, Verbose, TEXT("%s: step %s failed"), *GetNameSafe(GetOwner()), *Task->Describe());
			FinishJob(false);
			return;
		}
		++JobIndex;
		bStepStarted = false;
		DeltaSeconds = 0.f;
	}
}

void UServiceAutomatonComponent::FinishJob(bool bSucceeded)
{
	const EServiceJobKind Kind = JobKind;
	const FName Id = JobRequestId;
	AActor* Requester = JobRequester.Get();

	JobTasks.Reset();
	JobKind = EServiceJobKind::None;
	JobRequestId = NAME_None;
	JobRequester.Reset();
	JobIndex = 0;
	bStepStarted = false;
	++JobSerial;
	if (State == EServiceAutomatonState::Working)
	{
		State = EServiceAutomatonState::Idle;
	}

	if (Kind == EServiceJobKind::Request)
	{
		Publish(ServiceTags::Event_Service_RequestCompleted, Requester, Id, bSucceeded ? 1.f : 0.f);
		OnRequestFinished.Broadcast(Id, Requester, bSucceeded);
	}
	if (State == EServiceAutomatonState::Idle)
	{
		ScheduleIdle();
	}
}

void UServiceAutomatonComponent::AbortJob()
{
	if (UServiceTask* Task = GetCurrentTask(); Task && bStepStarted)
	{
		Task->AbortTask(this);
	}
	const bool bHadJob = JobKind != EServiceJobKind::None;
	JobTasks.Reset();
	JobKind = EServiceJobKind::None;
	JobRequestId = NAME_None;
	JobRequester.Reset();
	JobIndex = 0;
	bStepStarted = false;
	++JobSerial;
	if (State == EServiceAutomatonState::Working)
	{
		State = EServiceAutomatonState::Idle;
	}
	if (bHadJob)
	{
		StopMoving();
	}
}

// --- Idle -------------------------------------------------------------------------------------

void UServiceAutomatonComponent::ScheduleIdle(float Delay)
{
	UWorld* World = GetWorld();
	if (!World || !Profile)
	{
		return;
	}
	if (Delay < 0.f)
	{
		Delay = FMath::FRandRange(Profile->IdlePause.X, FMath::Max(Profile->IdlePause.X, Profile->IdlePause.Y));
	}
	World->GetTimerManager().SetTimer(IdleTimer, this, &UServiceAutomatonComponent::StartIdleRoutine, FMath::Max(0.05f, Delay), false);
}

void UServiceAutomatonComponent::StartIdleRoutine()
{
	if (!Profile || State != EServiceAutomatonState::Idle)
	{
		return;
	}
	const TArray<FServiceRoutine>& Routines = (bMalfunctioning && Profile->MalfunctionRoutines.Num() > 0)
		? Profile->MalfunctionRoutines : Profile->IdleRoutines;

	float Total = 0.f;
	for (const FServiceRoutine& Routine : Routines)
	{
		Total += Routine.Tasks.Num() > 0 ? FMath::Max(0.f, Routine.Weight) : 0.f;
	}
	if (Total <= 0.f)
	{
		return; // nothing to do between requests
	}
	float Pick = FMath::FRand() * Total;
	for (const FServiceRoutine& Routine : Routines)
	{
		const float Weight = Routine.Tasks.Num() > 0 ? FMath::Max(0.f, Routine.Weight) : 0.f;
		if (Weight > 0.f && Pick <= Weight)
		{
			StartJob(Routine.Tasks, EServiceJobKind::Routine, NAME_None, nullptr);
			return;
		}
		Pick -= Weight;
	}
}

void UServiceAutomatonComponent::ScheduleChatter()
{
	UWorld* World = GetWorld();
	if (!World || !Profile || Profile->IdleChatterRadius <= 0.f)
	{
		return;
	}
	const FVector2D Range = Profile->IdleChatterInterval;
	World->GetTimerManager().SetTimer(ChatterTimer, this, &UServiceAutomatonComponent::Chatter,
		FMath::Max(1.f, FMath::FRandRange(Range.X, FMath::Max(Range.X, Range.Y))), false);
}

void UServiceAutomatonComponent::Chatter()
{
	if (Profile && IsPowered() && State != EServiceAutomatonState::Rebooting && JobKind != EServiceJobKind::Request && !IsSpeaking())
	{
		const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		if (Player && FVector::DistSquared(Player->GetActorLocation(), GetAutomatonLocation()) < FMath::Square(Profile->IdleChatterRadius))
		{
			SayRandom(bMalfunctioning && Profile->Voice.Malfunction.Num() > 0 ? Profile->Voice.Malfunction : Profile->Voice.Idle);
		}
	}
	ScheduleChatter();
}

#undef LOCTEXT_NAMESPACE
