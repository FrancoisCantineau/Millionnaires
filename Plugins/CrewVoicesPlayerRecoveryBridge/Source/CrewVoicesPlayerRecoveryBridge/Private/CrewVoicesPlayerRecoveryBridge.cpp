#include "CrewVoicesPlayerRecoveryBridge.h"

#include "CollisionQueryParams.h"
#include "CrewMemberComponent.h"
#include "CrewRelaySubsystem.h"
#include "CrewVoicesSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Modules/ModuleManager.h"
#include "PlayerRecoverySettings.h"
#include "TimerManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, CrewVoicesPlayerRecoveryBridge)

namespace CrewVoicesPlayerRecoveryPrivate
{
	constexpr float FindDistance = 700.f;
	/** Cosine: the body is in front of the eyes, not behind the back. */
	constexpr float FindAngle = 0.6f;
	constexpr int32 FoundPriority = 62;
	constexpr int32 CarriedPriority = 55;
}

bool UCrewVoicesPlayerRecoveryBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UCrewVoicesPlayerRecoveryBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(&InWorld))
	{
		BodyHandle = Relay->OnBodyAdded.AddUObject(this, &UCrewVoicesPlayerRecoveryBridge::HandleBodyAdded);
		InWorld.GetTimerManager().SetTimer(LookTimer, FTimerDelegate::CreateUObject(this, &UCrewVoicesPlayerRecoveryBridge::LookForBodies), 0.5f, true);
	}
}

void UCrewVoicesPlayerRecoveryBridge::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(LookTimer);
		if (UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(World))
		{
			Relay->OnBodyAdded.Remove(BodyHandle);
		}
	}
	Super::Deinitialize();
}

void UCrewVoicesPlayerRecoveryBridge::HandleBodyAdded(AActor* Body, bool bRestored)
{
	const APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (bRestored && Body && Pawn && FVector::Dist(Body->GetActorLocation(), Pawn->GetActorLocation()) < CrewVoicesPlayerRecoveryPrivate::FindDistance * 2.f)
	{
		FoundBodies.Add(Body);
	}
}

void UCrewVoicesPlayerRecoveryBridge::LookForBodies()
{
	const UWorld* World = GetWorld();
	const UCrewRelaySubsystem* Relay = UCrewRelaySubsystem::Get(World);
	UCrewVoicesSubsystem* Voices = UCrewVoicesSubsystem::Get(World);
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	if (!Relay || !Voices || !Pawn || Relay->IsRelayInProgress())
	{
		return;
	}
	const FName Controlled = Relay->GetControlledCrewId();
	Voices->SetListener(Controlled, Controlled == GetDefault<UPlayerRecoverySettings>()->StartingCrewId);

	FVector Eyes;
	FRotator Look;
	Player->GetPlayerViewPoint(Eyes, Look);
	for (AActor* Body : Relay->GetDownedBodies())
	{
		const UCrewMemberComponent* Member = UCrewMemberComponent::Find(Body);
		if (!Member || Body == Pawn)
		{
			continue;
		}
		FCrewVoiceRequest Request;
		Request.Subject = Member->CrewId;

		if (Member->IsBeingCarried())
		{
			FoundBodies.Add(Body);
			if (!CarriedBodies.Contains(Body))
			{
				CarriedBodies.Add(Body);
				Request.Situation = TEXT("Body.Carried");
				Request.Priority = CrewVoicesPlayerRecoveryPrivate::CarriedPriority;
				Voices->React(Request);
			}
			continue;
		}
		if (FoundBodies.Contains(Body))
		{
			continue;
		}
		const FVector Where = Member->GetBodyLocation();
		const FVector ToBody = Where - Eyes;
		if (ToBody.Size() > CrewVoicesPlayerRecoveryPrivate::FindDistance
			|| FVector::DotProduct(ToBody.GetSafeNormal(), Look.Vector()) < CrewVoicesPlayerRecoveryPrivate::FindAngle)
		{
			continue;
		}
		FCollisionQueryParams Params(FName(TEXT("CrewVoicesBody")), /*bTraceComplex*/ false, Pawn);
		Params.AddIgnoredActor(Body);
		FHitResult Hit;
		// A little above the floor: the body itself lies on it.
		if (World->LineTraceSingleByChannel(Hit, Eyes, Where + FVector(0.0, 0.0, 30.0), ECC_Visibility, Params))
		{
			continue;
		}
		FoundBodies.Add(Body);
		Request.Situation = TEXT("Body.Found");
		Request.Priority = CrewVoicesPlayerRecoveryPrivate::FoundPriority;
		Voices->React(Request);
	}
}
