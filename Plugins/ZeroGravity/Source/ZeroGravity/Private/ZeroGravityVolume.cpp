#include "ZeroGravityVolume.h"

#include "ZeroGravityModule.h"
#include "ZeroGravityPropComponent.h"
#include "ZeroGravitySubsystem.h"

#include "Components/BrushComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

AZeroGravityVolume::AZeroGravityVolume(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// Wins over ordinary physics volumes, and no fluid friction: floating bodies keep their speed.
	Priority = 1;
	FluidFriction = 0.0f;
}

void AZeroGravityVolume::BeginPlay()
{
	Super::BeginPlay();

	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		Subsystem->RegisterVolume(this);
	}
	else
	{
		ApplyState(DefaultState, true);
	}
}

void AZeroGravityVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseAllBodies();
	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		Subsystem->UnregisterVolume(this);
	}
	Super::EndPlay(EndPlayReason);
}

float AZeroGravityVolume::GetGravityZ() const
{
	return Super::GetGravityZ() * CurrentScale;
}

bool AZeroGravityVolume::ContainsLocation(FVector Location) const
{
	return EncompassesPoint(Location, 0.0f, nullptr);
}

void AZeroGravityVolume::ApplyState(EZeroGravityState NewState, bool bInstant)
{
	if (bStateApplied && NewState == State)
	{
		return;
	}
	const EZeroGravityState OldState = State;
	State = NewState;
	bStateApplied = true;

	switch (State)
	{
	case EZeroGravityState::Normal:
		SetTargetScale(1.0f, bInstant ? 0.0f : RestoreRampSeconds);
		break;

	case EZeroGravityState::Off:
		SetTargetScale(0.0f, bInstant ? 0.0f : LossRampSeconds);
		break;

	case EZeroGravityState::Unstable:
	{
		// Starts with a failure, then alternates.
		const UWorld* World = GetWorld();
		const double Now = World ? World->GetTimeSeconds() : 0.0;
		bUnstableWeightlessPhase = true;
		bWarningSent = false;
		NextUnstableSwitchTime = Now + FMath::FRandRange(UnstableWeightlessSeconds.X, FMath::Max(UnstableWeightlessSeconds.X, UnstableWeightlessSeconds.Y));
		SetTargetScale(0.0f, bInstant ? 0.0f : LossRampSeconds);
		break;
	}
	}

	UE_LOG(LogZeroGravity, Log, TEXT("%s (%s): gravity %s -> %s"), *GetName(), *AreaTag.ToString(),
		*UEnum::GetValueAsString(OldState), *UEnum::GetValueAsString(State));

	RefreshTickEnabled();
}

void AZeroGravityVolume::SetTargetScale(float Target, float RampSeconds)
{
	TargetScale = FMath::Clamp(Target, 0.0f, 1.0f);
	if (RampSeconds <= KINDA_SMALL_NUMBER)
	{
		CurrentScale = TargetScale;
		RampRate = 0.0f;
		UpdateWeightless();
	}
	else
	{
		RampRate = 1.0f / RampSeconds;
	}
	RefreshTickEnabled();
}

void AZeroGravityVolume::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;

	if (RampRate > 0.0f && !FMath::IsNearlyEqual(CurrentScale, TargetScale))
	{
		CurrentScale = FMath::FInterpConstantTo(CurrentScale, TargetScale, DeltaSeconds, RampRate);
		if (FMath::IsNearlyEqual(CurrentScale, TargetScale))
		{
			CurrentScale = TargetScale;
			RampRate = 0.0f;
		}
		UpdateWeightless();
	}

	if (State == EZeroGravityState::Unstable)
	{
		UpdateUnstable(Now);
	}

	if (bWeightless && Now >= NextScanTime)
	{
		NextScanTime = Now + ObjectScanInterval;
		ScanBodies();
	}

	RefreshTickEnabled();
}

void AZeroGravityVolume::UpdateUnstable(double Now)
{
	UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this);

	if (bUnstableWeightlessPhase && !bWarningSent && Now >= NextUnstableSwitchTime - UnstableWarningSeconds)
	{
		bWarningSent = true;
		if (Subsystem)
		{
			Subsystem->NotifyWarning(this);
		}
	}

	if (Now < NextUnstableSwitchTime)
	{
		return;
	}

	bUnstableWeightlessPhase = !bUnstableWeightlessPhase;
	if (bUnstableWeightlessPhase)
	{
		bWarningSent = false;
		NextUnstableSwitchTime = Now + FMath::FRandRange(UnstableWeightlessSeconds.X, FMath::Max(UnstableWeightlessSeconds.X, UnstableWeightlessSeconds.Y));
		SetTargetScale(0.0f, LossRampSeconds);
	}
	else
	{
		// Gravity slams back: no ramp, whatever RestoreRampSeconds says. That is the danger of the state.
		NextUnstableSwitchTime = Now + FMath::FRandRange(UnstableGravitySeconds.X, FMath::Max(UnstableGravitySeconds.X, UnstableGravitySeconds.Y));
		SetTargetScale(1.0f, 0.0f);
	}
}

void AZeroGravityVolume::UpdateWeightless()
{
	const bool bNowWeightless = CurrentScale <= ZeroGravity::WeightlessScale;
	if (bNowWeightless == bWeightless)
	{
		return;
	}
	bWeightless = bNowWeightless;

	if (bWeightless)
	{
		NextScanTime = 0.0;
		ScanBodies();
	}
	else
	{
		ReleaseAllBodies();
	}

	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		Subsystem->NotifyWeightlessChanged(this, bWeightless);
	}
}

void AZeroGravityVolume::ScanBodies()
{
	UWorld* World = GetWorld();
	const UBrushComponent* Brush = GetBrushComponent();
	if (!World || !Brush)
	{
		return;
	}

	// Bodies that left the volume (or were destroyed) get their gravity back.
	for (int32 Index = DriftingBodies.Num() - 1; Index >= 0; --Index)
	{
		UPrimitiveComponent* Component = DriftingBodies[Index].Component.Get();
		if (!Component)
		{
			DriftingBodies.RemoveAtSwap(Index);
		}
		else if (!ContainsLocation(Component->GetComponentLocation()))
		{
			ReleaseBody(DriftingBodies[Index]);
			DriftingBodies.RemoveAtSwap(Index);
		}
	}

	// Props that only move without gravity start simulating.
	if (UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this))
	{
		TArray<UZeroGravityPropComponent*> Props;
		Subsystem->GetPropsInside(this, Props);
		for (UZeroGravityPropComponent* Prop : Props)
		{
			Prop->Release();
		}
	}

	// Every simulating body inside (props, items, ragdolls) drifts.
	const FBoxSphereBounds Bounds = Brush->Bounds;
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_Destructible);
	ObjectParams.AddObjectTypesToQuery(ECC_Vehicle);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ZeroGravityScan), false, this);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Bounds.Origin, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeBox(Bounds.BoxExtent), QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Component = Overlap.GetComponent();
		if (!Component || !Component->IsSimulatingPhysics())
		{
			continue;
		}
		const bool bTracked = DriftingBodies.ContainsByPredicate([Component](const FZeroGravityDriftingBody& Body)
		{
			return Body.Component.Get() == Component;
		});
		if (bTracked || !ContainsLocation(Component->GetComponentLocation()))
		{
			continue;
		}
		SetBodyAdrift(Component);
	}
}

void AZeroGravityVolume::SetBodyAdrift(UPrimitiveComponent* Component)
{
	FZeroGravityDriftingBody& Body = DriftingBodies.AddDefaulted_GetRef();
	Body.Component = Component;
	Body.bGravityWasEnabled = Component->IsGravityEnabled();
	Body.LinearDamping = Component->GetLinearDamping();
	Body.AngularDamping = Component->GetAngularDamping();

	Component->SetEnableGravity(false);
	Component->SetLinearDamping(ObjectLinearDamping);
	Component->SetAngularDamping(ObjectAngularDamping);
	Component->WakeAllRigidBodies();

	// A small, mostly upward nudge and a slow spin: things visibly lift off instead of freezing.
	const FVector Direction = (FMath::VRand() + FVector(0.0, 0.0, 1.5)).GetSafeNormal();
	Component->SetAllPhysicsLinearVelocity(Direction * ObjectDriftSpeed * FMath::FRandRange(0.4f, 1.0f), true);
	Component->SetAllPhysicsAngularVelocityInDegrees(FMath::VRand() * ObjectSpinSpeed * FMath::FRandRange(0.3f, 1.0f), true);
}

void AZeroGravityVolume::ReleaseBody(const FZeroGravityDriftingBody& Body) const
{
	UPrimitiveComponent* Component = Body.Component.Get();
	if (!Component)
	{
		return;
	}
	Component->SetEnableGravity(Body.bGravityWasEnabled);
	Component->SetLinearDamping(Body.LinearDamping);
	Component->SetAngularDamping(Body.AngularDamping);
	Component->WakeAllRigidBodies();
}

void AZeroGravityVolume::ReleaseAllBodies()
{
	for (const FZeroGravityDriftingBody& Body : DriftingBodies)
	{
		ReleaseBody(Body);
	}
	DriftingBodies.Reset();
}

void AZeroGravityVolume::RefreshTickEnabled()
{
	const bool bRamping = RampRate > 0.0f;
	const bool bNeedsTick = bRamping || bWeightless || State == EZeroGravityState::Unstable;
	if (IsActorTickEnabled() != bNeedsTick)
	{
		SetActorTickEnabled(bNeedsTick);
	}
}
