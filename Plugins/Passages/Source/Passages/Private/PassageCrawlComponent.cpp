#include "PassageCrawlComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Core/GameplayEventContext.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "PassageCrawlVolume.h"
#include "PassagesTags.h"
#include "Perception/AISense_Hearing.h"

UPassageCrawlComponent::UPassageCrawlComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

ACharacter* UPassageCrawlComponent::GetCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}

const APassageCrawlVolume* UPassageCrawlComponent::GetCurrentVolume() const
{
	for (int32 Index = Volumes.Num() - 1; Index >= 0; --Index)
	{
		if (const APassageCrawlVolume* Volume = Volumes[Index].Get())
		{
			return Volume;
		}
	}
	return nullptr;
}

// --- Volumes ------------------------------------------------------------------------------------

void UPassageCrawlComponent::EnterVolume(APassageCrawlVolume* Volume)
{
	if (!Volume || !GetCharacter())
	{
		return;
	}
	const bool bWasCrawling = IsCrawling();
	Volumes.AddUnique(Volume);
	if (!bWasCrawling)
	{
		ApplyCrawl();
	}
}

void UPassageCrawlComponent::ExitVolume(APassageCrawlVolume* Volume)
{
	Volumes.RemoveAll([Volume](const TWeakObjectPtr<APassageCrawlVolume>& Entry) { return !Entry.IsValid() || Entry.Get() == Volume; });
	if (!IsCrawling() && bApplied)
	{
		RemoveCrawl();
	}
}

void UPassageCrawlComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Volumes.Reset();
	if (bApplied)
	{
		RemoveCrawl();
	}
	Super::EndPlay(EndPlayReason);
}

// --- Crawl on / off -----------------------------------------------------------------------------

void UPassageCrawlComponent::ApplyCrawl()
{
	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}

	const APassageCrawlVolume* Volume = GetCurrentVolume();
	const float HalfHeight = Volume && Volume->HalfHeightOverride > 0.f ? Volume->HalfHeightOverride : CrawlHalfHeight;
	const float Speed = Volume && Volume->SpeedOverride > 0.f ? Volume->SpeedOverride : CrawlSpeed;

	bApplied = true;
	SavedCrouchedHalfHeight = Movement->GetCrouchedHalfHeight();
	SavedCrouchedSpeed = Movement->MaxWalkSpeedCrouched;
	Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(HalfHeight);
	Movement->MaxWalkSpeedCrouched = Speed;

	// Already crouched at the normal crouch height: stand up for a frame at the mouth (there is room
	// there) so that crouching again uses the crawl height.
	if (Character->IsCrouched())
	{
		Movement->UnCrouch(false);
	}
	Character->Crouch();
	Movement->Crouch(false);
	ApplyMeshDrop();

	// Run before the movement so a released crouch key never stands the character up in a duct.
	Movement->AddTickPrerequisiteComponent(this);
	SetComponentTickEnabled(true);
	DistanceSinceKnock = 0.f;

	OnCrawlChanged.Broadcast(true);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->Broadcast(PassagesTags::Event_Passage_Crawl_Entered, FEventContext::Make(PassagesTags::Event_Passage_Crawl_Entered, Character));
	}
}

void UPassageCrawlComponent::RemoveCrawl()
{
	bApplied = false;
	SetComponentTickEnabled(false);

	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}
	RemoveMeshDrop();
	Movement->RemoveTickPrerequisiteComponent(this);
	Movement->SetCrouchedHalfHeight(SavedCrouchedHalfHeight);
	Movement->MaxWalkSpeedCrouched = SavedCrouchedSpeed;
	// Stands up as soon as there is room (the movement retries every frame).
	Character->UnCrouch();

	OnCrawlChanged.Broadcast(false);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->Broadcast(PassagesTags::Event_Passage_Crawl_Exited, FEventContext::Make(PassagesTags::Event_Passage_Crawl_Exited, Character));
	}
}

void UPassageCrawlComponent::ApplyMeshDrop()
{
	ACharacter* Character = GetCharacter();
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh || MeshDrop <= 0.f)
	{
		return;
	}
	MeshBaseZ = Mesh->GetRelativeLocation().Z;
	ExpectedMeshZ = MeshBaseZ - MeshDrop;
	FVector Location = Mesh->GetRelativeLocation();
	Location.Z = ExpectedMeshZ;
	Mesh->SetRelativeLocation(Location);
	bMeshDropped = true;
}

void UPassageCrawlComponent::RemoveMeshDrop()
{
	ACharacter* Character = GetCharacter();
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh || !bMeshDropped)
	{
		return;
	}
	bMeshDropped = false;
	// Only undo our own offset: if the character moved the mesh since, leave it alone.
	if (FMath::IsNearlyEqual(Mesh->GetRelativeLocation().Z, ExpectedMeshZ, 0.5f))
	{
		FVector Location = Mesh->GetRelativeLocation();
		Location.Z = MeshBaseZ;
		Mesh->SetRelativeLocation(Location);
	}
}

// --- While crawling -----------------------------------------------------------------------------

void UPassageCrawlComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* Character = GetCharacter();
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement || !bApplied)
	{
		SetComponentTickEnabled(false);
		return;
	}

	// Keep crouching whatever the crouch input says.
	if (!Movement->bWantsToCrouch)
	{
		Character->Crouch();
	}

	// The character resets its mesh height when it crouches again: put our drop back.
	if (MeshDrop > 0.f && Character->IsCrouched())
	{
		USkeletalMeshComponent* Mesh = Character->GetMesh();
		if (Mesh && (!bMeshDropped || !FMath::IsNearlyEqual(Mesh->GetRelativeLocation().Z, ExpectedMeshZ, 0.5f)))
		{
			ApplyMeshDrop();
		}
	}

	DistanceSinceKnock += Movement->Velocity.Size2D() * DeltaTime;
	if (DistanceSinceKnock >= KnockDistance)
	{
		DistanceSinceKnock = 0.f;
		Knock();
	}
}

void UPassageCrawlComponent::Knock()
{
	const ACharacter* Character = GetCharacter();
	if (!Character || !GetWorld())
	{
		return;
	}
	const APassageCrawlVolume* Volume = GetCurrentVolume();
	const float Multiplier = Volume ? Volume->NoiseMultiplier : 1.f;
	const FVector Where = Character->GetActorLocation();

	if (KnockSounds.Num() > 0)
	{
		if (USoundBase* Sound = KnockSounds[FMath::RandRange(0, KnockSounds.Num() - 1)])
		{
			UGameplayStatics::PlaySoundAtLocation(this, Sound, Where, FMath::Clamp(Multiplier, 0.2f, 2.f));
		}
	}
	if (KnockLoudness > 0.f && Multiplier > 0.f)
	{
		UAISense_Hearing::ReportNoiseEvent(GetWorld(), Where, KnockLoudness * Multiplier, GetOwner(), KnockRange, TEXT("Crawl"));
	}
}

bool UPassageCrawlComponent::CanPerformAction(const FGameplayTag& ActionTag) const
{
	return !(IsCrawling() && BlockedActions.HasTag(ActionTag));
}
