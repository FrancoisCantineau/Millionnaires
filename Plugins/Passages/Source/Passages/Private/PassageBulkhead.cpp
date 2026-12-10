#include "PassageBulkhead.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "PassageHandleComponent.h"
#include "PassageSubsystem.h"
#include "PassagesTags.h"
#include "Text/GameTextSettings.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PassageBulkhead"

namespace PassageBulkheadHandles
{
	static const FName Crank(TEXT("Crank"));
}

APassageBulkhead::APassageBulkhead()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bNeedsPower = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Root);

	Leaf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Leaf"));
	Leaf->SetupAttachment(Root);
	Leaf->SetMobility(EComponentMobility::Movable);
	Leaf->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Leaf->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Leaf->SetCanEverAffectNavigation(false);

	Blocker = CreateDefaultSubobject<UBoxComponent>(TEXT("Blocker"));
	Blocker->SetupAttachment(Root);
	Blocker->InitBoxExtent(FVector(15.f, 150.f, 150.f));
	Blocker->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Blocker->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Blocker->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Doorway = CreateDefaultSubobject<UBoxComponent>(TEXT("Doorway"));
	Doorway->SetupAttachment(Root);
	Doorway->InitBoxExtent(FVector(120.f, 150.f, 120.f));
	Doorway->SetRelativeLocation(FVector(0.f, 0.f, 120.f));
	Doorway->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Doorway->SetCollisionResponseToAllChannels(ECR_Ignore);
	Doorway->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Doorway->SetGenerateOverlapEvents(true);
	Doorway->SetCanEverAffectNavigation(false);

	CrankFront = CreateDefaultSubobject<UPassageHandleComponent>(TEXT("CrankFront"));
	CrankFront->SetupAttachment(Root);
	CrankFront->HandleId = PassageBulkheadHandles::Crank;
	CrankFront->SetRelativeLocation(FVector(40.f, 180.f, 110.f));

	CrankBack = CreateDefaultSubobject<UPassageHandleComponent>(TEXT("CrankBack"));
	CrankBack->SetupAttachment(Root);
	CrankBack->HandleId = PassageBulkheadHandles::Crank;
	CrankBack->SetRelativeLocation(FVector(-40.f, 180.f, 110.f));

	Audio = CreateDefaultSubobject<UAudioComponent>(TEXT("Audio"));
	Audio->SetupAttachment(Root);
	Audio->bAutoActivate = false;
}

FText APassageBulkhead::GetDefaultPassageName() const
{
	return GameText::Get(TEXT("Bulkhead.DefaultName"), LOCTEXT("DefaultName", "the bulkhead"));
}

// --- Lifetime -----------------------------------------------------------------------------------

void APassageBulkhead::BeginPlay()
{
	// Before Super: registering (in Super) may already bring a power or seal change.
	LeafOpenLocation = Leaf->GetRelativeLocation();
	Super::BeginPlay();

	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->OnSealsChanged.AddDynamic(this, &APassageBulkhead::HandleSealsChanged);
	}

	// Already sealed when the level loads: shut at once, no klaxon.
	FGameplayTag Reason;
	if (ShouldBeSealed(Reason))
	{
		SealReason = Reason;
		GetWorldTimerManager().ClearTimer(WarningTimer);
		PlayLoop(nullptr);
		SetActorTickEnabled(false);
		SetLeafAlpha(1.f);
		SetBlocking(true);
		SetState(EPassageBulkheadState::Sealed);
	}
}

void APassageBulkhead::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UPassageSubsystem* Passages = GetPassageSubsystem())
	{
		Passages->OnSealsChanged.RemoveDynamic(this, &APassageBulkhead::HandleSealsChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void APassageBulkhead::HandleSealsChanged()
{
	RefreshSeal();
}

// --- Orders -------------------------------------------------------------------------------------

bool APassageBulkhead::ShouldBeSealed(FGameplayTag& OutReason) const
{
	const UPassageSubsystem* Passages = GetPassageSubsystem();
	const bool bOrder = Passages && Passages->IsSealed(Zone, Floor, AcceptedSealReasons, OutReason);
	return (bOrder || bPowerSealed) && !bOverridden;
}

void APassageBulkhead::RefreshSeal()
{
	FGameplayTag Reason;
	const UPassageSubsystem* Passages = GetPassageSubsystem();
	const bool bOrder = (Passages && Passages->IsSealed(Zone, Floor, AcceptedSealReasons, Reason)) || bPowerSealed;
	if (!bOrder)
	{
		// The order is over: the next one will close it again, even after a crank.
		bOverridden = false;
	}

	if (bOrder && !bOverridden)
	{
		SealReason = Reason;
		if (State == EPassageBulkheadState::Open || State == EPassageBulkheadState::Opening)
		{
			StartWarning();
		}
		return;
	}

	switch (State)
	{
	case EPassageBulkheadState::Warning:
		GetWorldTimerManager().ClearTimer(WarningTimer);
		PlayLoop(nullptr);
		SetState(EPassageBulkheadState::Open);
		break;
	case EPassageBulkheadState::Closing:
	case EPassageBulkheadState::Sealed:
		if (IsPowered())
		{
			StartOpening();
		}
		// Without power it stays shut; OnPowerChanged calls RefreshSeal again.
		break;
	default:
		break;
	}
}

bool APassageBulkhead::RemoteOpen()
{
	if (!IsPowered())
	{
		return false;
	}
	if (State == EPassageBulkheadState::Open || State == EPassageBulkheadState::Opening)
	{
		return true;
	}
	bOverridden = true;
	if (State == EPassageBulkheadState::Warning)
	{
		GetWorldTimerManager().ClearTimer(WarningTimer);
		PlayLoop(nullptr);
		SetState(EPassageBulkheadState::Open);
		return true;
	}
	if (State == EPassageBulkheadState::Cranking)
	{
		StopCranking(true);
		return true;
	}
	StartOpening();
	return true;
}

void APassageBulkhead::OnPowerChanged(bool bHasPower)
{
	if (bSealOnPowerLoss)
	{
		bPowerSealed = !bHasPower;
	}
	RefreshSeal();
}

// --- Movement -----------------------------------------------------------------------------------

void APassageBulkhead::StartWarning()
{
	SetState(EPassageBulkheadState::Warning);
	PlayLoop(WarningSound);
	Publish(PassagesTags::Event_Passage_Sealed, nullptr);
	if (WarningTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(WarningTimer, this, &APassageBulkhead::StartClosing, WarningTime, false);
	}
	else
	{
		StartClosing();
	}
}

void APassageBulkhead::StartClosing()
{
	SetState(EPassageBulkheadState::Closing);
	PlayLoop(MoveSound);
	SetActorTickEnabled(true);
}

void APassageBulkhead::StartOpening()
{
	GetWorldTimerManager().ClearTimer(WarningTimer);
	SetState(EPassageBulkheadState::Opening);
	PlayLoop(MoveSound);
	SetActorTickEnabled(true);
	Publish(PassagesTags::Event_Passage_Unsealed, nullptr);
}

void APassageBulkhead::FinishClosed()
{
	SetLeafAlpha(1.f);
	SetBlocking(true);
	PlayLoop(nullptr);
	const FVector Where = Blocker->GetComponentLocation();
	PlaySoundAt(SlamSound, Where);
	ReportNoise(Where, SlamNoiseLoudness, SlamNoiseRange, nullptr, TEXT("BulkheadSlam"));
	SetState(EPassageBulkheadState::Sealed);
	SetActorTickEnabled(false);
}

void APassageBulkhead::FinishOpened()
{
	SetLeafAlpha(0.f);
	SetBlocking(false);
	PlayLoop(nullptr);
	SetState(EPassageBulkheadState::Open);
	SetActorTickEnabled(false);
}

void APassageBulkhead::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	switch (State)
	{
	case EPassageBulkheadState::Closing:
	{
		float Next = LeafAlpha + DeltaSeconds / CloseTime;
		if (bWaitForClearDoorway && Next >= HoldAlpha && IsDoorwayOccupied())
		{
			// Someone is under it: hang there, groaning, until they are through.
			Next = FMath::Min(Next, FMath::Max(LeafAlpha, HoldAlpha));
		}
		SetLeafAlpha(Next);
		if (Next >= 1.f)
		{
			FinishClosed();
		}
		break;
	}
	case EPassageBulkheadState::Opening:
	{
		const float Next = LeafAlpha - DeltaSeconds / OpenTime;
		SetLeafAlpha(FMath::Max(Next, 0.f));
		if (LeafAlpha <= 0.4f)
		{
			SetBlocking(false);
		}
		if (Next <= 0.f)
		{
			FinishOpened();
		}
		break;
	}
	case EPassageBulkheadState::Cranking:
	{
		AActor* Who = Cranker.Get();
		if (!Who || FVector::Dist(Who->GetActorLocation(), Blocker->GetComponentLocation()) > CrankMaxDistance)
		{
			StopCranking(false);
			break;
		}
		CrankTime += DeltaSeconds;
		CrankNoiseClock -= DeltaSeconds;
		if (CrankNoiseClock <= 0.f)
		{
			CrankNoiseClock = 1.f;
			ReportNoise(Blocker->GetComponentLocation(), CrankNoiseLoudness, CrankNoiseRange, Who, TEXT("BulkheadCrank"));
		}
		SetLeafAlpha(1.f - FMath::Clamp(CrankTime / CrankSeconds, 0.f, 1.f));
		if (CrankTime >= CrankSeconds)
		{
			StopCranking(true);
		}
		break;
	}
	case EPassageBulkheadState::Sealed:
		// A crank given up half way: the leaf drops back.
		if (LeafAlpha < 1.f)
		{
			SetLeafAlpha(FMath::Min(1.f, LeafAlpha + DeltaSeconds * 2.f));
			if (LeafAlpha >= 1.f)
			{
				PlaySoundAt(SlamSound, Blocker->GetComponentLocation());
				SetActorTickEnabled(false);
			}
		}
		else
		{
			SetActorTickEnabled(false);
		}
		break;
	default:
		SetActorTickEnabled(false);
		break;
	}
}

// --- Crank --------------------------------------------------------------------------------------

void APassageBulkhead::HandleUsed(UPassageHandleComponent* Handle, AActor* User)
{
	if (!Handle || Handle->HandleId != PassageBulkheadHandles::Crank || !User)
	{
		return;
	}
	if (State != EPassageBulkheadState::Sealed || !bCanCrank)
	{
		return;
	}
	Cranker = User;
	// Picks up where a previous attempt left the leaf.
	CrankTime = (1.f - LeafAlpha) * CrankSeconds;
	CrankNoiseClock = 0.f;
	SetState(EPassageBulkheadState::Cranking);
	PlayLoop(CrankSound);
	SetActorTickEnabled(true);
	Publish(PassagesTags::Event_Passage_Cranking, User);
}

void APassageBulkhead::StopCranking(bool bDone)
{
	AActor* Who = Cranker.Get();
	Cranker.Reset();
	PlayLoop(nullptr);
	if (bDone)
	{
		bOverridden = true;
		FinishOpened();
		Publish(PassagesTags::Event_Passage_Unsealed, Who);
	}
	else
	{
		SetState(EPassageBulkheadState::Sealed);
		SetActorTickEnabled(true); // the leaf drops back
	}
}

FText APassageBulkhead::GetHandlePrompt(const UPassageHandleComponent* Handle) const
{
	if (!Handle || Handle->HandleId != PassageBulkheadHandles::Crank)
	{
		return FText::GetEmpty();
	}
	const FText Name = GetPassageName();
	if (State == EPassageBulkheadState::Cranking)
	{
		return FText::Format(GameText::Get(TEXT("Bulkhead.Prompt.Cranking"), LOCTEXT("Cranking", "Cranking {0}...")), Name);
	}
	if (State == EPassageBulkheadState::Sealed)
	{
		return bCanCrank
			? FText::Format(GameText::Get(TEXT("Bulkhead.Prompt.Crank"), LOCTEXT("Crank", "Crank {0} open (noisy)")), Name)
			: FText::Format(GameText::Get(TEXT("Bulkhead.Prompt.Sealed"), LOCTEXT("Sealed", "{0}: sealed")), Name);
	}
	return FText::GetEmpty();
}

// --- Helpers ------------------------------------------------------------------------------------

void APassageBulkhead::SetState(EPassageBulkheadState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	OnStateChanged.Broadcast(this, NewState);
	BP_OnStateChanged(NewState);
	NotifyChanged();
}

void APassageBulkhead::SetLeafAlpha(float Alpha)
{
	LeafAlpha = FMath::Clamp(Alpha, 0.f, 1.f);
	Leaf->SetRelativeLocation(LeafOpenLocation + LeafClosedOffset * LeafAlpha);
}

void APassageBulkhead::SetBlocking(bool bBlock)
{
	Blocker->SetCollisionEnabled(bBlock ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void APassageBulkhead::PlayLoop(USoundBase* Sound)
{
	if (Sound)
	{
		Audio->SetSound(Sound);
		Audio->Play();
	}
	else
	{
		Audio->Stop();
	}
}

bool APassageBulkhead::IsDoorwayOccupied() const
{
	TArray<AActor*> Pawns;
	Doorway->GetOverlappingActors(Pawns, APawn::StaticClass());
	return Pawns.Num() > 0;
}

#undef LOCTEXT_NAMESPACE
