#include "PassageHatch.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "InteractionInterface.h"
#include "PassageHandleComponent.h"
#include "PassageSubsystem.h"
#include "PassagesTags.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PassageHatch"

namespace PassageHatchHandles
{
	static const FName Front(TEXT("Front"));
	static const FName Back(TEXT("Back"));
}

APassageHatch::APassageHatch()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Root);

	Cover = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Cover"));
	Cover->SetupAttachment(Root);
	Cover->SetMobility(EComponentMobility::Movable);

	FrontHandle = CreateDefaultSubobject<UPassageHandleComponent>(TEXT("FrontHandle"));
	FrontHandle->SetupAttachment(Root);
	FrontHandle->HandleId = PassageHatchHandles::Front;
	FrontHandle->InitBoxExtent(FVector(5.f, 35.f, 25.f));
	FrontHandle->SetRelativeLocation(FVector(8.f, 0.f, 0.f));

	BackHandle = CreateDefaultSubobject<UPassageHandleComponent>(TEXT("BackHandle"));
	BackHandle->SetupAttachment(Root);
	BackHandle->HandleId = PassageHatchHandles::Back;
	BackHandle->InitBoxExtent(FVector(5.f, 35.f, 25.f));
	BackHandle->SetRelativeLocation(FVector(-8.f, 0.f, 0.f));

	RoomSidePoint = CreateDefaultSubobject<USceneComponent>(TEXT("RoomSidePoint"));
	RoomSidePoint->SetupAttachment(Root);
	RoomSidePoint->SetRelativeLocation(FVector(90.f, 0.f, 0.f));
}

FText APassageHatch::GetDefaultPassageName() const
{
	return GameText::Get(TEXT("Hatch.DefaultName"), LOCTEXT("DefaultName", "the grille"));
}

// --- Lifetime -----------------------------------------------------------------------------------

void APassageHatch::BeginPlay()
{
	// Before Super: a lock component on the hatch calls ApplyLockState during the components'
	// BeginPlay and must win over this default.
	bLocked = bStartLocked;
	CoverClosedTransform = Cover->GetRelativeTransform();
	Super::BeginPlay();

	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->OnPassagesRestored.AddDynamic(this, &APassageHatch::HandlePassagesRestored);
	}
	HandlePassagesRestored();
}

void APassageHatch::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->OnPassagesRestored.RemoveDynamic(this, &APassageHatch::HandlePassagesRestored);
	}
	Super::EndPlay(EndPlayReason);
}

void APassageHatch::HandlePassagesRestored()
{
	const UPassageSubsystem* Passages = GetPassageSubsystem();
	const bool bRemembered = bRememberOpen && Passages && Passages->IsMarkedOpened(GetPersistentId());
	if (bRemembered && !bOpen)
	{
		Open(nullptr, true);
	}
	else if (!bRemembered && bOpen && bRememberOpen && !bCoverGone)
	{
		// An older save: it was still shut then.
		bOpen = false;
		AnimateCoverTo(0.f, true);
		NotifyChanged();
	}
}

// --- Lock ---------------------------------------------------------------------------------------

void APassageHatch::ApplyLockState_Implementation(bool bNewLocked, AActor* LockInstigator)
{
	const bool bWasLocked = bLocked;
	bLocked = bNewLocked;
	if (bWasLocked && !bNewLocked && bOpenWhenUnlocked && !bOpen && HasActorBegunPlay())
	{
		// Unscrewed by someone: animated. Unlocked by a load or a script: at once, silently.
		Open(LockInstigator, LockInstigator == nullptr);
	}
	else if (bWasLocked != bNewLocked)
	{
		NotifyChanged();
	}
}

bool APassageHatch::HasLockComponent() const
{
	TArray<UActorComponent*> Interactables = GetComponentsByInterface(UInteractionInterface::StaticClass());
	for (const UActorComponent* Component : Interactables)
	{
		if (Component && !Component->IsA<UPassageHandleComponent>())
		{
			return true;
		}
	}
	return false;
}

// --- Opening ------------------------------------------------------------------------------------

void APassageHatch::Open(AActor* ByWho, bool bInstant)
{
	if (bOpen)
	{
		return;
	}
	bOpen = true;
	if (bRememberOpen)
	{
		if (UPassageSubsystem* Passages = GetPassageSubsystem())
		{
			Passages->MarkOpened(GetPersistentId());
		}
	}

	if (!bCoverGone)
	{
		AnimateCoverTo(1.f, bInstant);
	}
	if (!bInstant)
	{
		const FVector Where = Cover->GetComponentLocation();
		PlaySoundAt(OpenSound, Where);
		ReportNoise(Where, OpenNoiseLoudness, OpenNoiseRange, ByWho, TEXT("HatchOpen"));
		OnOpened.Broadcast(this, ByWho, false);
	}
	Publish(PassagesTags::Event_Passage_Opened, ByWho);
	NotifyChanged();
}

bool APassageHatch::KickOpen(AActor* ByWho)
{
	if (bOpen)
	{
		return false;
	}
	bLocked = false; // the screws give

	const FVector Where = Cover->GetComponentLocation();
	PlaySoundAt(KickSound, Where);
	ReportNoise(Where, KickNoiseLoudness, KickNoiseRange, ByWho, TEXT("HatchKick"));

	if (bDropCoverWhenKicked)
	{
		bCoverGone = true;
		SetActorTickEnabled(false);
		Cover->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		Cover->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); // never plugs the hole it came from
		Cover->SetSimulatePhysics(true);
		FVector Away = ByWho ? (Where - ByWho->GetActorLocation()) : GetActorForwardVector();
		Away = Away.GetSafeNormal();
		if (Away.IsNearlyZero())
		{
			Away = GetActorForwardVector();
		}
		Cover->AddImpulse(Away * KickImpulse, NAME_None, true);
	}

	bOpen = true;
	if (bRememberOpen)
	{
		if (UPassageSubsystem* Passages = GetPassageSubsystem())
		{
			Passages->MarkOpened(GetPersistentId());
		}
	}
	if (!bCoverGone)
	{
		AnimateCoverTo(1.f, false);
	}
	OnOpened.Broadcast(this, ByWho, true);
	Publish(PassagesTags::Event_Passage_Opened, ByWho, 1.f);
	NotifyChanged();
	return true;
}

void APassageHatch::Close()
{
	if (!bOpen || bCoverGone)
	{
		return;
	}
	bOpen = false;
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->MarkClosed(GetPersistentId());
	}
	AnimateCoverTo(0.f, false);
	PlaySoundAt(CloseSound, Cover->GetComponentLocation());
	NotifyChanged();
}

FVector APassageHatch::GetRoomSideLocation() const
{
	return RoomSidePoint->GetComponentLocation();
}

// --- Cover animation ----------------------------------------------------------------------------

void APassageHatch::AnimateCoverTo(float Target, bool bInstant)
{
	CoverTarget = Target;
	if (bInstant)
	{
		SetCoverAlpha(Target);
		SetActorTickEnabled(false);
	}
	else
	{
		SetActorTickEnabled(true);
	}
}

void APassageHatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bCoverGone)
	{
		SetActorTickEnabled(false);
		return;
	}
	const float Step = DeltaSeconds / OpenTime;
	const float Next = CoverAlpha < CoverTarget ? FMath::Min(CoverAlpha + Step, CoverTarget) : FMath::Max(CoverAlpha - Step, CoverTarget);
	SetCoverAlpha(Next);
	if (FMath::IsNearlyEqual(Next, CoverTarget))
	{
		SetActorTickEnabled(false);
	}
}

void APassageHatch::SetCoverAlpha(float Alpha)
{
	if (bCoverGone)
	{
		return;
	}
	CoverAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
	const FVector Location = CoverClosedTransform.GetLocation() + CoverOpenOffset * CoverAlpha;
	const FQuat Rotation = CoverClosedTransform.GetRotation() * FQuat::Slerp(FQuat::Identity, CoverOpenRotation.Quaternion(), CoverAlpha);
	Cover->SetRelativeLocationAndRotation(Location, Rotation);
}

// --- Handles ------------------------------------------------------------------------------------

EPassageHatchAccess APassageHatch::GetAccessFor(const UPassageHandleComponent* Handle) const
{
	if (!Handle)
	{
		return EPassageHatchAccess::None;
	}
	if (Handle->HandleId == PassageHatchHandles::Front)
	{
		return FrontAccess;
	}
	if (Handle->HandleId == PassageHatchHandles::Back)
	{
		return BackAccess;
	}
	return EPassageHatchAccess::None;
}

void APassageHatch::HandleUsed(UPassageHandleComponent* Handle, AActor* User)
{
	switch (GetAccessFor(Handle))
	{
	case EPassageHatchAccess::Open:
		if (bOpen)
		{
			Close();
		}
		else if (!bLocked)
		{
			Open(User);
		}
		break;
	case EPassageHatchAccess::Kick:
		if (!bOpen)
		{
			KickOpen(User);
		}
		break;
	case EPassageHatchAccess::Locked:
		if (!bOpen && !bLocked)
		{
			Open(User);
		}
		break;
	default:
		break;
	}
}

FText APassageHatch::GetHandlePrompt(const UPassageHandleComponent* Handle) const
{
	const EPassageHatchAccess Access = GetAccessFor(Handle);
	const FText Name = GetPassageName();

	if (bOpen)
	{
		return Access == EPassageHatchAccess::Open && !bCoverGone
			? FText::Format(GameText::Get(TEXT("Hatch.Prompt.Close"), LOCTEXT("Close", "Close {0}")), Name)
			: FText::GetEmpty();
	}

	switch (Access)
	{
	case EPassageHatchAccess::Kick:
		return FText::Format(GameText::Get(TEXT("Hatch.Prompt.Kick"), LOCTEXT("Kick", "Kick {0} out (noisy)")), Name);
	case EPassageHatchAccess::Open:
	case EPassageHatchAccess::Locked:
		if (!bLocked)
		{
			return FText::Format(GameText::Get(TEXT("Hatch.Prompt.Open"), LOCTEXT("Open", "Open {0}")), Name);
		}
		// Locked: let the lock component answer (unscrew, key). Without one, say why.
		return HasLockComponent()
			? FText::GetEmpty()
			: FText::Format(GameText::Get(TEXT("Hatch.Prompt.Locked"), LOCTEXT("Locked", "{0}: screwed shut from this side")), Name);
	default:
		return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
