#include "CreatureBehavior_FakeCall.h"

#include "CreatureAITags.h"
#include "CreatureBrainComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "IntercomStation.h"
#include "IntercomSubsystem.h"

UCreatureBehavior_FakeCall::UCreatureBehavior_FakeCall()
{
	MinActiveTime = 0.0f;
}

AIntercomStation* UCreatureBehavior_FakeCall::FindCallingStation() const
{
	const APawn* Pawn = GetPawn();
	const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(Pawn);
	AIntercomStation* Nearest = Intercom && Pawn ? Intercom->FindNearestStation(Pawn->GetActorLocation(), /*bConsoles*/ false) : nullptr;
	if (!Nearest || FVector::DistSquared(Nearest->GetActorLocation(), Pawn->GetActorLocation()) > FMath::Square(MaxStationDistance))
	{
		return nullptr;
	}
	return Nearest;
}

float UCreatureBehavior_FakeCall::EvaluateScore_Implementation(const FCreatureKnowledge& Knowledge)
{
	if (IsActive())
	{
		// Keeps waiting by its box until the call is over (or something stronger takes over).
		return CallId != 0 ? Score : 0.0f;
	}
	const APawn* Pawn = GetPawn();
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(Pawn);
	if (!Pawn || !Player || !Intercom || Knowledge.bSeenByTarget || !Intercom->CanPlaceImpostorCall())
	{
		return 0.0f;
	}
	if (FVector::DistSquared(Player->GetActorLocation(), Pawn->GetActorLocation()) < FMath::Square(MinPlayerDistance))
	{
		return 0.0f;
	}
	return FindCallingStation() ? Score : 0.0f;
}

void UCreatureBehavior_FakeCall::OnEnter_Implementation()
{
	CallId = 0;
	AmbushUntil = -1.0f;
	UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(GetPawn());
	AIntercomStation* From = FindCallingStation();
	const TArray<FName> Voices = Intercom ? Intercom->GetHeardCallers() : TArray<FName>();
	FIntercomCallRequest Request;
	if (!From || Voices.Num() == 0 || !Intercom->MakeImpostorRequest(Voices[FMath::RandRange(0, Voices.Num() - 1)], From, Request))
	{
		Finish(10.0f);
		return;
	}
	Request.Payload = GetPawn();
	CallId = Intercom->PlaceCall(Request);
	if (CallId == 0)
	{
		Finish(10.0f);
		return;
	}
	Station = From;

	// Hide a little away from the box, on the side away from its front.
	const FVector Back = -From->GetActorForwardVector();
	AmbushSpot = From->GetActorLocation() + Back * AmbushOffset + FVector(FMath::FRandRange(-1.f, 1.f), FMath::FRandRange(-1.f, 1.f), 0.f) * AmbushOffset * 0.5f;
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		Brain->MoveToLocation(AmbushSpot, ECreatureSpeed::Sneak, 80.0f);
		Brain->PublishThreatEventAt(CreatureAITags::Event_Threat_Lure, From->GetActorLocation());
	}
}

void UCreatureBehavior_FakeCall::OnThink_Implementation(const FCreatureKnowledge& Knowledge)
{
	const UIntercomSubsystem* Intercom = UIntercomSubsystem::Get(GetPawn());
	const FIntercomCall* Call = Intercom ? Intercom->FindCall(CallId) : nullptr;
	if (!Call)
	{
		GiveUp();
		return;
	}
	if (Call->bAnswered && AmbushUntil < 0.0f)
	{
		AmbushUntil = Now() + AmbushSeconds;
	}
	const bool bOver = !Call->IsLive();
	if (bOver && !Call->bAnswered)
	{
		GiveUp();
		return;
	}
	if (AmbushUntil >= 0.0f && Now() > AmbushUntil)
	{
		GiveUp();
		return;
	}
	if (UCreatureBrainComponent* Brain = GetBrain())
	{
		if (!Brain->IsMoving() && GetPawn() && FVector::DistSquared(GetPawn()->GetActorLocation(), AmbushSpot) > FMath::Square(150.0f))
		{
			Brain->MoveToLocation(AmbushSpot, ECreatureSpeed::Sneak, 80.0f);
		}
	}
}

void UCreatureBehavior_FakeCall::OnExit_Implementation()
{
	// Interrupted (seen, attacking): the call stays on, the trap simply moved.
	CallId = 0;
	AmbushUntil = -1.0f;
}

void UCreatureBehavior_FakeCall::GiveUp()
{
	CallId = 0;
	Finish(FMath::FRandRange(FMath::Min(CooldownRange.X, CooldownRange.Y), FMath::Max(CooldownRange.X, CooldownRange.Y)));
}

FString UCreatureBehavior_FakeCall::GetDebugState() const
{
	if (CallId == 0)
	{
		return TEXT("idle");
	}
	return AmbushUntil >= 0.0f ? FString::Printf(TEXT("call %d answered, ambush %.0f s"), CallId, AmbushUntil - Now()) : FString::Printf(TEXT("call %d ringing"), CallId);
}
