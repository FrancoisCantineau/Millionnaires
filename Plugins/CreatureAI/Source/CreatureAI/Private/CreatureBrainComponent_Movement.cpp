// UCreatureBrainComponent: movement, feedback, director, debug.
#include "CreatureBrainComponent.h"
#include "CreatureBrainPrivate.h"
#include "CreatureAIModule.h"
#include "CreatureAITags.h"
#include "CreatureArchetype.h"
#include "CreatureBehavior.h"
#include "CreatureComponent.h"
#include "CreaturePerceptionLibrary.h"
#include "CreatureSpotFinder.h"
#include "CreatureTerritoryVolume.h"
#include "Director/CreatureDirectorSubsystem.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Comfort/PlayerComfort.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "LightSenseLibrary.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Sound/SoundBase.h"

// --- Movement --------------------------------------------------------------------------------

void UCreatureBrainComponent::SetSpeed(ECreatureSpeed Speed)
{
	ACharacter* Character = Cast<ACharacter>(GetPawn());
	if (Character && Archetype && Character->GetCharacterMovement())
	{
		Character->GetCharacterMovement()->MaxWalkSpeed = Archetype->Speeds.Get(Speed);
	}
}

bool UCreatureBrainComponent::MoveToLocation(FVector Location, ECreatureSpeed Speed, float AcceptanceRadius)
{
	AAIController* AI = GetAIController();
	if (!AI || bPoseFrozen)
	{
		return false;
	}
	SetSpeed(Speed);
	const EPathFollowingRequestResult::Type Result = AI->MoveToLocation(Location, AcceptanceRadius, /*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true, /*bProjectDestinationToNavigation*/ true, /*bCanStrafe*/ bFacingFocus, {}, /*bAllowPartialPath*/ true);
	return Result != EPathFollowingRequestResult::Failed;
}

bool UCreatureBrainComponent::MoveToActor(AActor* Goal, ECreatureSpeed Speed, float AcceptanceRadius)
{
	AAIController* AI = GetAIController();
	if (!AI || !Goal || bPoseFrozen)
	{
		return false;
	}
	SetSpeed(Speed);
	const EPathFollowingRequestResult::Type Result = AI->MoveToActor(Goal, AcceptanceRadius, /*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true, /*bCanStrafe*/ bFacingFocus, {}, /*bAllowPartialPath*/ true);
	return Result != EPathFollowingRequestResult::Failed;
}

void UCreatureBrainComponent::StopMoving()
{
	if (AAIController* AI = GetAIController())
	{
		AI->StopMovement();
	}
}

bool UCreatureBrainComponent::IsMoving() const
{
	const AAIController* AI = GetAIController();
	return AI && AI->GetMoveStatus() == EPathFollowingStatus::Moving;
}

void UCreatureBrainComponent::FaceLocation(FVector Location)
{
	if (AAIController* AI = GetAIController())
	{
		AI->SetFocalPoint(Location);
	}
}

void UCreatureBrainComponent::FaceActor(AActor* Goal)
{
	if (AAIController* AI = GetAIController())
	{
		AI->SetFocus(Goal);
	}
}

void UCreatureBrainComponent::ClearFacing()
{
	if (AAIController* AI = GetAIController())
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
}

void UCreatureBrainComponent::SetFaceFocusWhileMoving(bool bEnable)
{
	if (bEnable == bFacingFocus)
	{
		return;
	}
	ACharacter* Character = Cast<ACharacter>(GetPawn());
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		bFacingFocus = false;
		return;
	}

	if (bEnable)
	{
		bSavedOrientToMovement = Movement->bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = Movement->bUseControllerDesiredRotation;
		Movement->bOrientRotationToMovement = false;
		Movement->bUseControllerDesiredRotation = true;
	}
	else
	{
		Movement->bOrientRotationToMovement = bSavedOrientToMovement;
		Movement->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
	bFacingFocus = bEnable;
}

void UCreatureBrainComponent::SetPoseFrozen(bool bFrozen)
{
	if (bFrozen == bPoseFrozen)
	{
		return;
	}
	bPoseFrozen = bFrozen;

	ACharacter* Character = Cast<ACharacter>(GetPawn());
	if (!Character)
	{
		return;
	}
	USkeletalMeshComponent* Mesh = Character->GetMesh();
	UCharacterMovementComponent* Movement = Character->GetCharacterMovement();

	if (bFrozen)
	{
		StopMoving();
		ClearFacing();
		if (Mesh)
		{
			SavedAnimRate = Mesh->GlobalAnimRateScale;
			Mesh->GlobalAnimRateScale = 0.0f;
		}
		if (Movement)
		{
			Movement->StopMovementImmediately();
			Movement->DisableMovement();
		}
	}
	else
	{
		if (Mesh)
		{
			Mesh->GlobalAnimRateScale = SavedAnimRate > 0.0f ? SavedAnimRate : 1.0f;
		}
		if (Movement)
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}
}

bool UCreatureBrainComponent::CouldTargetSeeLocation(FVector Location) const
{
	if (!Archetype || !Knowledge.Target)
	{
		return false;
	}
	return UCreatureSpotFinder::CouldViewerNoticeAt(this, Knowledge.Target, Location, GetPawn(),
		Archetype->Senses.NoticeIlluminance, Archetype->Senses.NoticeDistanceInDark, false);
}

bool UCreatureBrainComponent::TryShadowStep(FVector Destination)
{
	APawn* Self = GetPawn();
	UWorld* World = GetWorld();
	if (!Self || !World || !Archetype || bPoseFrozen)
	{
		return false;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	FNavLocation NavLocation;
	if (!NavSys || !NavSys->ProjectPointToNavigation(Destination, NavLocation, FVector(100.0f, 100.0f, 250.0f)))
	{
		return false;
	}
	const FVector Feet = NavLocation.Location;

	if (Knowledge.Target && (Knowledge.bSeenByTarget || CouldTargetSeeLocation(Feet)))
	{
		return false;
	}
	if (!AcquireToken(CreatureAITags::Token_ShadowStep))
	{
		return false;
	}
	ReleaseToken(CreatureAITags::Token_ShadowStep);

	FVector CapsuleCentre = Feet;
	if (const ACharacter* Character = Cast<ACharacter>(Self))
	{
		CapsuleCentre.Z += Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	}
	FRotator Rotation = Self->GetActorRotation();
	if (Knowledge.Target)
	{
		Rotation.Yaw = (Knowledge.Target->GetActorLocation() - CapsuleCentre).Rotation().Yaw;
	}

	StopMoving();
	if (!Self->TeleportTo(CapsuleCentre, Rotation))
	{
		return false;
	}

	PlayCreatureSound(Archetype->Sounds.ShadowStep);
	PublishThreatEvent(CreatureAITags::Event_Threat_Moved);
	return true;
}

// --- Feedback --------------------------------------------------------------------------------

void UCreatureBrainComponent::PlayCreatureSound(USoundBase* Sound, float VolumeMultiplier)
{
	const APawn* Self = GetPawn();
	if (Sound && Self)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Self->GetActorLocation(), VolumeMultiplier);
		PlayerComfort::ReportSound(Self, Sound);
	}
}

void UCreatureBrainComponent::PublishThreatEvent(FGameplayTag EventTag)
{
	const APawn* Self = GetPawn();
	PublishThreatEventAt(EventTag, Self ? Self->GetActorLocation() : FVector::ZeroVector);
}

void UCreatureBrainComponent::PublishThreatEventAt(FGameplayTag EventTag, FVector Location)
{
	if (!EventTag.IsValid())
	{
		return;
	}

	OnThreatEvent.Broadcast(EventTag);

	const UWorld* World = GetWorld();
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	UGameplayEventBus* Bus = GameInstance ? GameInstance->GetSubsystem<UGameplayEventBus>() : nullptr;
	if (!Bus)
	{
		return;
	}

	APawn* Self = GetPawn();
	FEventContext Context = FEventContext::Make(EventTag, Self, Knowledge.Target);
	Context.Location = Location;
	if (Archetype && Archetype->ArchetypeTag.IsValid())
	{
		Context.AdditionalTags.AddTag(Archetype->ArchetypeTag);
	}
	Bus->Broadcast(EventTag, Context);
}

// --- Director --------------------------------------------------------------------------------

bool UCreatureBrainComponent::AcquireToken(FGameplayTag Token)
{
	UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this);
	if (!Director)
	{
		return true;
	}
	if (Director->TryAcquireToken(Token, this))
	{
		HeldTokens.AddTag(Token);
		return true;
	}
	return false;
}

void UCreatureBrainComponent::ReleaseToken(FGameplayTag Token)
{
	if (UCreatureDirectorSubsystem* Director = UCreatureDirectorSubsystem::Get(this))
	{
		Director->ReleaseToken(Token, this);
	}
	HeldTokens.RemoveTag(Token);
}

// --- Debug -----------------------------------------------------------------------------------

void UCreatureBrainComponent::DrawDebug() const
{
#if ENABLE_DRAW_DEBUG
	const APawn* Self = GetPawn();
	UWorld* World = GetWorld();
	if (!Self || !World)
	{
		return;
	}

	FString Text = FString::Printf(TEXT("%s [%s]\n%s"),
		*GetNameSafe(Archetype),
		CurrentBehavior ? *CurrentBehavior->GetDebugName() : TEXT("idle"),
		CurrentBehavior ? *CurrentBehavior->GetDebugState() : TEXT(""));
	Text += FString::Printf(TEXT("\nknown %d  sees %d  seen %d (x%d)  lux %.2f  aggr %.2f  %s"),
		Knowledge.bTargetKnown, Knowledge.bCanSeeTarget, Knowledge.bSeenByTarget, Knowledge.TimesSeenByTarget,
		Knowledge.SelfIlluminance, Knowledge.Aggression, *StateTags.ToStringSimple());

	if (CVarCreatureDebug.GetValueOnGameThread() > 1)
	{
		for (UCreatureBehavior* Behavior : Behaviors)
		{
			if (Behavior && Behavior->bEnabled && !Behavior->bPassive)
			{
				// EvaluateScore may have side effects in Blueprint; only show the cooldown state here.
				Text += FString::Printf(TEXT("\n  %s%s"), *Behavior->GetDebugName(), Behavior->IsOnCooldown() ? TEXT(" (cooldown)") : TEXT(""));
			}
		}
	}

	const FColor Color = Knowledge.bSeenByTarget ? FColor::Red : (Knowledge.bTargetKnown ? FColor::Orange : FColor::White);
	DrawDebugString(World, Self->GetActorLocation() + FVector(0.0f, 0.0f, 140.0f), Text, nullptr, Color, Archetype->ThinkInterval * 1.1f, false, 1.0f);
	if (Knowledge.bTargetKnown)
	{
		DrawDebugLine(World, Self->GetActorLocation(), Knowledge.TargetLocation, Color, false, Archetype->ThinkInterval * 1.1f);
	}
#endif
}
