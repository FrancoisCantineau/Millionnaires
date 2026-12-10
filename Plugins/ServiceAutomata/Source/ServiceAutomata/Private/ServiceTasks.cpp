#include "ServiceTasks.h"

#include "Animation/AnimMontage.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "ServiceAutomatonComponent.h"
#include "ServiceSpot.h"
#include "ServiceSubsystem.h"
#include "Sound/SoundBase.h"

namespace ServiceTasksPrivate
{
	/** Close enough, on the floor plane (the capsule keeps the robot a bit away from the goal). */
	bool IsNear(const FVector& A, const FVector& B, float Radius)
	{
		return FVector::DistSquared2D(A, B) <= FMath::Square(Radius + 40.f) && FMath::Abs(A.Z - B.Z) < 250.f;
	}
}

// --- Move To ----------------------------------------------------------------------------------

bool UServiceTask_MoveTo::ResolveGoal(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	const FVector From = Automaton->GetAutomatonLocation();
	Followed.Reset();
	switch (Target)
	{
	case EServiceMoveTarget::Requester:
	case EServiceMoveTarget::Player:
	{
		AActor* Actor = Target == EServiceMoveTarget::Requester ? Requester : UGameplayStatics::GetPlayerPawn(Automaton, 0);
		if (!Actor)
		{
			return false;
		}
		Followed = Actor;
		Goal = Actor->GetActorLocation();
		FaceTarget = Goal;
		return true;
	}
	case EServiceMoveTarget::Home:
		Goal = Automaton->GetHomeLocation();
		FaceTarget = Goal + (Automaton->GetOwner() ? Automaton->GetOwner()->GetActorForwardVector() * 100.f : FVector::ZeroVector);
		return true;
	case EServiceMoveTarget::Spot:
	default:
	{
		const UServiceSubsystem* Service = UServiceSubsystem::Get(Automaton);
		const UServiceSpotComponent* Spot = Service ? Service->FindSpot(SpotTag, From, bRandomSpot, SpotSearchRadius) : nullptr;
		if (!Spot)
		{
			return false;
		}
		Goal = Spot->GetComponentLocation();
		FaceTarget = Goal + Spot->GetForwardVector() * 100.f;
		return true;
	}
	}
}

EServiceTaskStatus UServiceTask_MoveTo::Arrive(UServiceAutomatonComponent* Automaton) const
{
	if (bFaceAtEnd)
	{
		const AActor* Actor = Followed.Get();
		Automaton->FaceLocation(Actor ? Actor->GetActorLocation() : FaceTarget);
	}
	return EServiceTaskStatus::Succeeded;
}

EServiceTaskStatus UServiceTask_MoveTo::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	if (!Automaton->CanMove())
	{
		return EServiceTaskStatus::Succeeded; // a machine stays where it is
	}
	if (!ResolveGoal(Automaton, Requester))
	{
		return EServiceTaskStatus::Failed;
	}
	Elapsed = 0.f;
	RepathTimer = 0.f;
	Retries = 0;
	if (ServiceTasksPrivate::IsNear(Automaton->GetAutomatonLocation(), Goal, AcceptRadius))
	{
		return Arrive(Automaton);
	}
	return Automaton->MoveToLocation(Goal, AcceptRadius) ? EServiceTaskStatus::Running : EServiceTaskStatus::Failed;
}

EServiceTaskStatus UServiceTask_MoveTo::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	Elapsed += DeltaSeconds;
	if (Elapsed > TimeoutSeconds)
	{
		Automaton->StopMoving();
		return EServiceTaskStatus::Failed;
	}

	// Following someone who walks.
	if (const AActor* Actor = Followed.Get())
	{
		RepathTimer -= DeltaSeconds;
		if (RepathTimer <= 0.f)
		{
			RepathTimer = 1.f;
			const FVector Now = Actor->GetActorLocation();
			if (FVector::DistSquared2D(Now, Goal) > FMath::Square(AcceptRadius))
			{
				Goal = Now;
				Automaton->MoveToLocation(Goal, AcceptRadius);
			}
		}
	}
	else if (Target == EServiceMoveTarget::Requester || Target == EServiceMoveTarget::Player)
	{
		Automaton->StopMoving();
		return EServiceTaskStatus::Failed; // they are gone
	}

	if (ServiceTasksPrivate::IsNear(Automaton->GetAutomatonLocation(), Goal, AcceptRadius))
	{
		Automaton->StopMoving();
		return Arrive(Automaton);
	}
	if (!Automaton->IsMoving())
	{
		// Stopped short (partial path, pushed): try again a couple of times.
		if (++Retries > 2 || !Automaton->MoveToLocation(Goal, AcceptRadius))
		{
			return EServiceTaskStatus::Failed;
		}
	}
	return EServiceTaskStatus::Running;
}

void UServiceTask_MoveTo::AbortTask_Implementation(UServiceAutomatonComponent* Automaton)
{
	Automaton->StopMoving();
}

FString UServiceTask_MoveTo::Describe() const
{
	switch (Target)
	{
	case EServiceMoveTarget::Requester: return TEXT("MoveTo requester");
	case EServiceMoveTarget::Player: return TEXT("MoveTo player");
	case EServiceMoveTarget::Home: return TEXT("MoveTo home");
	default: return FString::Printf(TEXT("MoveTo %s"), *SpotTag.ToString());
	}
}

// --- Lead To ----------------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_LeadTo::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	const UServiceSubsystem* Service = UServiceSubsystem::Get(Automaton);
	const UServiceSpotComponent* Spot = Service ? Service->FindSpot(SpotTag, Automaton->GetAutomatonLocation()) : nullptr;
	if (!Automaton->CanMove() || !Requester || !Spot)
	{
		return EServiceTaskStatus::Failed;
	}
	Goal = Spot->GetComponentLocation();
	bWaiting = false;
	Elapsed = 0.f;
	LineCooldown = 0.f;
	return Automaton->MoveToLocation(Goal, AcceptRadius) ? EServiceTaskStatus::Running : EServiceTaskStatus::Failed;
}

EServiceTaskStatus UServiceTask_LeadTo::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	Elapsed += DeltaSeconds;
	LineCooldown -= DeltaSeconds;
	if (!Requester || Elapsed > TimeoutSeconds)
	{
		Automaton->StopMoving();
		return EServiceTaskStatus::Failed;
	}
	const FVector Here = Automaton->GetAutomatonLocation();
	if (ServiceTasksPrivate::IsNear(Here, Goal, AcceptRadius))
	{
		Automaton->StopMoving();
		Automaton->FaceLocation(Requester->GetActorLocation());
		Automaton->SayRandom(ArrivalLines);
		return EServiceTaskStatus::Succeeded;
	}

	const float Distance = FVector::Dist(Here, Requester->GetActorLocation());
	if (!bWaiting && Distance > WaitDistance)
	{
		bWaiting = true;
		Automaton->StopMoving();
		Automaton->FaceLocation(Requester->GetActorLocation());
		if (LineCooldown <= 0.f)
		{
			LineCooldown = 10.f;
			Automaton->SayRandom(WaitLines);
		}
	}
	else if (bWaiting && Distance < ResumeDistance)
	{
		bWaiting = false;
		Automaton->MoveToLocation(Goal, AcceptRadius);
	}
	else if (!bWaiting && !Automaton->IsMoving())
	{
		if (!Automaton->MoveToLocation(Goal, AcceptRadius))
		{
			return EServiceTaskStatus::Failed;
		}
	}
	return EServiceTaskStatus::Running;
}

void UServiceTask_LeadTo::AbortTask_Implementation(UServiceAutomatonComponent* Automaton)
{
	Automaton->StopMoving();
}

FString UServiceTask_LeadTo::Describe() const
{
	return FString::Printf(TEXT("LeadTo %s"), *SpotTag.ToString());
}

// --- Say --------------------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_Say::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	if (bFaceRequester && Requester)
	{
		Automaton->FaceLocation(Requester->GetActorLocation());
	}
	TimeLeft = Automaton->SayRandom(Lines);
	return (bWaitUntilDone && TimeLeft > 0.f) ? EServiceTaskStatus::Running : EServiceTaskStatus::Succeeded;
}

EServiceTaskStatus UServiceTask_Say::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	TimeLeft -= DeltaSeconds;
	return TimeLeft > 0.f ? EServiceTaskStatus::Running : EServiceTaskStatus::Succeeded;
}

// --- Wait -------------------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_Wait::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	TimeLeft = Seconds + FMath::FRandRange(0.f, RandomExtra);
	if (bFaceRequester && Requester)
	{
		Automaton->FaceLocation(Requester->GetActorLocation());
	}
	AActor* Owner = Automaton->GetOwner();
	if (Sound && Owner && Owner->GetRootComponent())
	{
		Audio = UGameplayStatics::SpawnSoundAttached(Sound, Owner->GetRootComponent());
	}
	if (Montage)
	{
		if (ACharacter* Character = Cast<ACharacter>(Owner))
		{
			Character->PlayAnimMontage(Montage);
		}
	}
	return TimeLeft > 0.f ? EServiceTaskStatus::Running : EServiceTaskStatus::Succeeded;
}

EServiceTaskStatus UServiceTask_Wait::TickTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester, float DeltaSeconds)
{
	TimeLeft -= DeltaSeconds;
	if (TimeLeft > 0.f)
	{
		return EServiceTaskStatus::Running;
	}
	StopEffects(Automaton);
	return EServiceTaskStatus::Succeeded;
}

void UServiceTask_Wait::AbortTask_Implementation(UServiceAutomatonComponent* Automaton)
{
	StopEffects(Automaton);
}

void UServiceTask_Wait::StopEffects(UServiceAutomatonComponent* Automaton)
{
	if (Audio)
	{
		Audio->Stop();
		Audio = nullptr;
	}
	if (Montage)
	{
		if (ACharacter* Character = Cast<ACharacter>(Automaton->GetOwner()))
		{
			Character->StopAnimMontage(Montage);
		}
	}
}

// --- Make Noise -------------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_MakeNoise::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	const FVector Location = Automaton->GetAutomatonLocation();
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(Automaton, Sound, Location);
	}
	if (Loudness > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(Automaton, Location, Loudness, Automaton->GetOwner(), Range, NoiseTag);
	}
	return EServiceTaskStatus::Succeeded;
}

// --- Publish Event ----------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_PublishEvent::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	UGameplayEventBus* Bus = UGameplayEventBus::Get(Automaton);
	if (!Bus || !EventTag.IsValid())
	{
		return EServiceTaskStatus::Failed;
	}
	Bus->PublishEventWithDetails(EventTag, Automaton->GetOwner(), AdditionalTags, Magnitude, Name, Requester);
	return EServiceTaskStatus::Succeeded;
}

FString UServiceTask_PublishEvent::Describe() const
{
	return FString::Printf(TEXT("PublishEvent %s"), *EventTag.ToString());
}

// --- Set Malfunction --------------------------------------------------------------------------

EServiceTaskStatus UServiceTask_SetMalfunction::StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester)
{
	if (bMalfunction)
	{
		Automaton->StartMalfunction(Seconds);
	}
	else
	{
		Automaton->EndMalfunction();
	}
	return EServiceTaskStatus::Succeeded;
}
