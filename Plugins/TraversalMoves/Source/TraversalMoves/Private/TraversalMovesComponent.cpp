#include "TraversalMovesComponent.h"

#include "TraversalLadderVolume.h"
#include "TraversalMovesModule.h"
#include "TraversalMovesSubsystem.h"
#include "TraversalMovesTags.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"

namespace TraversalMovesComponentPrivate
{
	static TAutoConsoleVariable<bool> CVarDebug(TEXT("traversal.Debug"), false,
		TEXT("Traversal Moves: draw ledge traces, capsule tests and paths (1 = on)."));

	static const FName NoMantleTag(TEXT("NoMantle"));
	static const FName NoHangTag(TEXT("NoLedgeHang"));

	/** Shrinks test capsules a little so touching the floor or a wall is not "blocked". */
	constexpr float RadiusShrink = 1.0f;
	constexpr float HalfHeightShrink = 3.0f;

	/** Gap kept between the capsule bottom and the top it climbs onto (cm). */
	constexpr float FloorClearance = 2.0f;

	/** Vertical spacing of the wall traces (cm): thin catwalk decks are about 20 cm thick. */
	constexpr float WallTraceStep = 10.0f;

	/** Seconds the move input stays valid without a new event (the input sends one every frame while held). */
	constexpr uint64 InputStaleFrames = 2;

	/** Max speed used to keep a driven body on its path (cm/s). */
	constexpr float MaxPathCorrectionSpeed = 2500.0f;

	/** The hang snaps into place at this speed (cm/s). */
	constexpr float HangSnapSpeed = 600.0f;

	/** The ladder pulls the body onto its rung line at this speed (cm/s). */
	constexpr float LadderSnapSpeed = 300.0f;

	static FName MoveName(const FGameplayTag& Move)
	{
		FString Text = Move.GetTagName().ToString();
		int32 Dot = INDEX_NONE;
		if (Text.FindLastChar(TEXT('.'), Dot))
		{
			Text.RightChopInline(Dot + 1);
		}
		return FName(*Text);
	}

	static bool IsPressEvent(ETriggerEvent TriggerEvent)
	{
		return TriggerEvent == ETriggerEvent::Started || TriggerEvent == ETriggerEvent::Triggered;
	}

	static bool IsReleaseEvent(ETriggerEvent TriggerEvent)
	{
		return TriggerEvent == ETriggerEvent::Completed || TriggerEvent == ETriggerEvent::Canceled;
	}
}

// ============================================================================================
// Setup
// ============================================================================================

UTraversalMovesComponent::UTraversalMovesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	// Before the character movement (prerequisite added in BeginPlay): what is decided here moves
	// the body this very frame.
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	MoveInputTag = TraversalMovesTags::Action_Move;
	JumpInputTag = TraversalMovesTags::Action_Jump;
	CrouchInputTag = TraversalMovesTags::Action_Crouch;
	SprintInputTag = TraversalMovesTags::Action_Sprint;
	ProneInputTag = TraversalMovesTags::Action_Prone;
}

void UTraversalMovesComponent::BeginPlay()
{
	Super::BeginPlay();

	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	Character = OwnerCharacter;
	if (!OwnerCharacter || !OwnerCharacter->GetCharacterMovement())
	{
		UE_LOG(LogTraversalMoves, Warning, TEXT("Traversal Moves on %s: the owner is not a Character, nothing will happen."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	OwnerCharacter->LandedDelegate.AddDynamic(this, &UTraversalMovesComponent::HandleLanded);
	OwnerCharacter->MovementModeChangedDelegate.AddDynamic(this, &UTraversalMovesComponent::HandleMovementModeChanged);
	OwnerCharacter->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
	EnsureTickOrder();

	if (UTraversalMovesSubsystem* Subsystem = UTraversalMovesSubsystem::Get(this))
	{
		Subsystem->RegisterMover(this);
	}
}

void UTraversalMovesComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (State != ETraversalMoveState::None)
	{
		CancelMove();
	}
	if (ACharacter* OwnerCharacter = Character.Get())
	{
		OwnerCharacter->LandedDelegate.RemoveDynamic(this, &UTraversalMovesComponent::HandleLanded);
		OwnerCharacter->MovementModeChangedDelegate.RemoveDynamic(this, &UTraversalMovesComponent::HandleMovementModeChanged);
	}
	if (UTraversalMovesSubsystem* Subsystem = UTraversalMovesSubsystem::Get(this))
	{
		Subsystem->UnregisterMover(this);
	}
	NearbyLadders.Reset();
	Super::EndPlay(EndPlayReason);
}

void UTraversalMovesComponent::EnsureTickOrder()
{
	// Input arrives through the controller's tick: run after it, so a released key is seen this frame.
	const ACharacter* OwnerCharacter = Character.Get();
	AController* Controller = OwnerCharacter ? OwnerCharacter->GetController() : nullptr;
	if (Controller == TickController.Get())
	{
		return;
	}
	if (AController* Previous = TickController.Get())
	{
		RemoveTickPrerequisiteActor(Previous);
	}
	if (Controller)
	{
		AddTickPrerequisiteActor(Controller);
	}
	TickController = Controller;
}

// ============================================================================================
// Small helpers
// ============================================================================================

UCharacterMovementComponent* UTraversalMovesComponent::GetMovement() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	return OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;
}

UCapsuleComponent* UTraversalMovesComponent::GetCapsule() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	return OwnerCharacter ? OwnerCharacter->GetCapsuleComponent() : nullptr;
}

float UTraversalMovesComponent::Now() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetTimeSeconds() : 0.0f;
}

FVector2D UTraversalMovesComponent::GetMoveInput() const
{
	return GFrameCounter - MoveInputFrame <= TraversalMovesComponentPrivate::InputStaleFrames ? MoveInput : FVector2D::ZeroVector;
}

FVector UTraversalMovesComponent::GetMoveInputWorld() const
{
	const FVector2D Input = GetMoveInput();
	const ACharacter* OwnerCharacter = Character.Get();
	if (!OwnerCharacter || Input.IsNearlyZero(0.1f))
	{
		return FVector::ZeroVector;
	}
	const FRotator Yaw(0.0f, OwnerCharacter->GetControlRotation().Yaw, 0.0f);
	const FRotationMatrix Matrix(Yaw);
	return (Matrix.GetUnitAxis(EAxis::X) * Input.Y + Matrix.GetUnitAxis(EAxis::Y) * Input.X).GetSafeNormal2D();
}

FVector UTraversalMovesComponent::GetViewForwardFlat() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	if (!OwnerCharacter)
	{
		return FVector::ForwardVector;
	}
	return FRotator(0.0f, OwnerCharacter->GetControlRotation().Yaw, 0.0f).Vector();
}

bool UTraversalMovesComponent::IsDebugDrawing() const
{
	return bDrawDebug || TraversalMovesComponentPrivate::CVarDebug.GetValueOnGameThread();
}

float UTraversalMovesComponent::GetStandingHalfHeight() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	const UCapsuleComponent* Capsule = GetCapsule();
	if (!OwnerCharacter || !Capsule)
	{
		return 0.0f;
	}
	const ACharacter* Defaults = OwnerCharacter->GetClass()->GetDefaultObject<ACharacter>();
	const float Unscaled = Defaults && Defaults->GetCapsuleComponent() ? Defaults->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : Capsule->GetUnscaledCapsuleHalfHeight();
	return Unscaled * Capsule->GetShapeScale();
}

float UTraversalMovesComponent::GetCrouchedHalfHeightScaled() const
{
	const UCharacterMovementComponent* Movement = GetMovement();
	const UCapsuleComponent* Capsule = GetCapsule();
	return Movement && Capsule ? Movement->GetCrouchedHalfHeight() * Capsule->GetShapeScale() : 0.0f;
}

bool UTraversalMovesComponent::IsMoveSwitchedOn(const FGameplayTag& Move) const
{
	if (Move == TraversalMovesTags::Move_Mantle) return bEnableMantle;
	if (Move == TraversalMovesTags::Move_Vault) return bEnableVault;
	if (Move == TraversalMovesTags::Move_LedgeHang) return bEnableLedgeHang;
	if (Move == TraversalMovesTags::Move_Ladder) return bEnableLadders;
	if (Move == TraversalMovesTags::Move_Slide) return bEnableSlide;
	if (Move == TraversalMovesTags::Move_Prone) return bEnableProne;
	if (Move == TraversalMovesTags::Move_JumpAssist) return bEnableJumpAssist;
	return Move.IsValid();
}

bool UTraversalMovesComponent::IsMoveStillAllowed(const FGameplayTag& Move) const
{
	if (!IsMoveSwitchedOn(Move))
	{
		return false;
	}
	const UTraversalMovesSubsystem* Subsystem = UTraversalMovesSubsystem::Get(this);
	const AActor* Owner = GetOwner();
	return !Subsystem || !Owner || Subsystem->IsMoveAllowed(*this, Move, Owner->GetActorLocation());
}

bool UTraversalMovesComponent::CanStartMove(FGameplayTag Move) const
{
	// Gates are asked only when a move starts ("not now"); filters and rule volumes also stop a
	// running move (see TickComponent).
	return IsMoveStillAllowed(Move) && IActionGateInterface::CanActorPerform(GetOwner(), Move);
}

void UTraversalMovesComponent::ReportNoise(float Loudness, const FVector& Location) const
{
	UWorld* World = GetWorld();
	if (!bMakeNoise || Loudness <= 0.0f || !World)
	{
		return;
	}
	UAISense_Hearing::ReportNoiseEvent(World, Location, Loudness, GetOwner(), NoiseRange, TEXT("Traversal"));
}

void UTraversalMovesComponent::PlaySound(USoundBase* Sound) const
{
	const AActor* Owner = GetOwner();
	if (Sound && Owner)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Owner->GetActorLocation());
	}
}

void UTraversalMovesComponent::PublishMove(const FGameplayTag& Move, bool bStarted, bool bCompleted, FName EventName) const
{
	if (!Move.IsValid())
	{
		return;
	}
	if (EventName.IsNone())
	{
		EventName = TraversalMovesComponentPrivate::MoveName(Move);
	}
	ACharacter* OwnerCharacter = Character.Get();
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		const FGameplayTag EventTag = bStarted ? FGameplayTag(TraversalMovesTags::Event_Traversal_Started) : FGameplayTag(TraversalMovesTags::Event_Traversal_Finished);
		Bus->PublishEventWithDetails(EventTag,
			OwnerCharacter, FGameplayTagContainer(Move), bCompleted ? 1.0f : 0.0f, EventName, OwnerCharacter);
	}
	// Delegates are not const: the broadcast itself does not change this component.
	const_cast<UTraversalMovesComponent*>(this)->OnMoveChanged.Broadcast(Move, bStarted);
}

FGameplayTag UTraversalMovesComponent::GetMoveTagForState(ETraversalMoveState InState)
{
	switch (InState)
	{
	case ETraversalMoveState::Mantling: return TraversalMovesTags::Move_Mantle;
	case ETraversalMoveState::Vaulting: return TraversalMovesTags::Move_Vault;
	case ETraversalMoveState::Hanging: return TraversalMovesTags::Move_LedgeHang;
	case ETraversalMoveState::Ladder: return TraversalMovesTags::Move_Ladder;
	case ETraversalMoveState::Sliding: return TraversalMovesTags::Move_Slide;
	default: return FGameplayTag();
	}
}

void UTraversalMovesComponent::SetState(ETraversalMoveState NewState, bool bCompleted, FName EventName)
{
	if (NewState == State)
	{
		return;
	}
	const FGameplayTag OldTag = GetMoveTagForState(State);
	const FName OldName = StateEventName;
	State = NewState;
	StateEventName = EventName;
	if (NewState == ETraversalMoveState::None && PassThroughActors.Num() > 0)
	{
		SetPassThroughActors(TArray<AActor*>());
	}
	PublishMove(OldTag, false, bCompleted, OldName);
	PublishMove(GetMoveTagForState(NewState), true, true, EventName);
}

bool UTraversalMovesComponent::IsClimbing() const
{
	return State == ETraversalMoveState::Mantling || State == ETraversalMoveState::Vaulting
		|| State == ETraversalMoveState::Hanging || State == ETraversalMoveState::Ladder;
}

FGameplayTag UTraversalMovesComponent::GetCurrentMoveTag() const
{
	if (State != ETraversalMoveState::None)
	{
		return GetMoveTagForState(State);
	}
	return bProne ? TraversalMovesTags::Move_Prone : FGameplayTag();
}

bool UTraversalMovesComponent::GetMoveDestination(FVector& OutLocation) const
{
	switch (State)
	{
	case ETraversalMoveState::Mantling:
	case ETraversalMoveState::Vaulting:
		if (PathPoints.Num() > 0)
		{
			OutLocation = PathPoints.Last();
			return true;
		}
		return false;
	case ETraversalMoveState::Hanging:
	{
		const AActor* Owner = GetOwner();
		if (!Owner)
		{
			return false;
		}
		OutLocation = Owner->GetActorLocation() - HangWallNormal * 60.0f;
		OutLocation.Z = HangLedgeZ;
		return true;
	}
	case ETraversalMoveState::Ladder:
		if (const ATraversalLadderVolume* Ladder = CurrentLadder.Get())
		{
			const AActor* Owner = GetOwner();
			OutLocation = Owner ? Owner->GetActorLocation() : Ladder->GetActorLocation();
			OutLocation.Z = LadderLastVertical < 0.0f ? Ladder->GetBottomZ() : Ladder->GetTopZ();
			return true;
		}
		return false;
	default:
		return false;
	}
}

bool UTraversalMovesComponent::FitsAt(const FVector& Location, float HalfHeight, float Radius) const
{
	using namespace TraversalMovesComponentPrivate;
	const UWorld* World = GetWorld();
	const UCapsuleComponent* Capsule = GetCapsule();
	if (!World || !Capsule)
	{
		return false;
	}
	const FCollisionQueryParams Params = MakeQueryParams(SCENE_QUERY_STAT_NAME_ONLY(TraversalFits));
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(FMath::Max(1.0f, Radius - RadiusShrink), FMath::Max(1.0f, HalfHeight - HalfHeightShrink));
	const bool bBlocked = World->OverlapBlockingTestByChannel(Location, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Params,
		FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()));
	if (IsDebugDrawing())
	{
		DrawDebugCapsule(World, Location, HalfHeight, Radius, FQuat::Identity, bBlocked ? FColor::Red : FColor::Green, false, 1.5f);
	}
	return !bBlocked;
}

bool UTraversalMovesComponent::SweepClear(const FVector& Start, const FVector& End, float HalfHeight, float Radius) const
{
	using namespace TraversalMovesComponentPrivate;
	const UWorld* World = GetWorld();
	const UCapsuleComponent* Capsule = GetCapsule();
	if (!World || !Capsule)
	{
		return false;
	}
	const FCollisionQueryParams Params = MakeQueryParams(SCENE_QUERY_STAT_NAME_ONLY(TraversalSweep));
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(FMath::Max(1.0f, Radius - RadiusShrink), FMath::Max(1.0f, HalfHeight - HalfHeightShrink));
	const bool bBlocked = World->SweepTestByChannel(Start, End, FQuat::Identity, Capsule->GetCollisionObjectType(), Shape, Params,
		FCollisionResponseParams(Capsule->GetCollisionResponseToChannels()));
	if (IsDebugDrawing())
	{
		DrawDebugLine(World, Start, End, bBlocked ? FColor::Red : FColor::Cyan, false, 1.5f, 0, 1.5f);
	}
	return !bBlocked;
}

FCollisionQueryParams UTraversalMovesComponent::MakeQueryParams(FName StatName) const
{
	FCollisionQueryParams Params(StatName, false, GetOwner());
	for (const TWeakObjectPtr<AActor>& Weak : PassThroughActors)
	{
		if (const AActor* Actor = Weak.Get())
		{
			Params.AddIgnoredActor(Actor);
		}
	}
	return Params;
}

void UTraversalMovesComponent::SetPassThroughActors(const TArray<AActor*>& Actors)
{
	UCapsuleComponent* Capsule = GetCapsule();
	for (const TWeakObjectPtr<AActor>& Weak : PassThroughActors)
	{
		if (Capsule && Weak.IsValid())
		{
			Capsule->IgnoreActorWhenMoving(Weak.Get(), false);
		}
	}
	PassThroughActors.Reset();
	for (AActor* Actor : Actors)
	{
		if (Actor && Actor != GetOwner())
		{
			PassThroughActors.Add(Actor);
			if (Capsule)
			{
				Capsule->IgnoreActorWhenMoving(Actor, true);
			}
		}
	}
}

bool UTraversalMovesComponent::HasRefusalTag(const FHitResult& Hit, FName Tag)
{
	const AActor* Actor = Hit.GetActor();
	const UPrimitiveComponent* Component = Hit.GetComponent();
	return (Actor && Actor->ActorHasTag(Tag)) || (Component && Component->ComponentHasTag(Tag));
}

// ============================================================================================
// Ledge detection
// ============================================================================================

FTraversalLedge UTraversalMovesComponent::FindLedge(FVector Direction, bool bInAir) const
{
	using namespace TraversalMovesComponentPrivate;

	FTraversalLedge Ledge;
	const ACharacter* OwnerCharacter = Character.Get();
	const UCapsuleComponent* Capsule = GetCapsule();
	const UCharacterMovementComponent* Movement = GetMovement();
	const UWorld* World = GetWorld();
	if (!OwnerCharacter || !Capsule || !Movement || !World)
	{
		return Ledge;
	}

	const bool bDebug = IsDebugDrawing();
	const ECollisionChannel Channel = Capsule->GetCollisionObjectType();
	const FCollisionQueryParams Params = MakeQueryParams(SCENE_QUERY_STAT_NAME_ONLY(TraversalLedge));
	const FCollisionResponseParams Response(Capsule->GetCollisionResponseToChannels());

	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Location = OwnerCharacter->GetActorLocation();
	const float FeetZ = Location.Z - HalfHeight;

	FVector Forward = Direction.GetSafeNormal2D();
	if (Forward.IsNearlyZero())
	{
		Forward = GetViewForwardFlat();
	}

	const float MinHeight = bInAir ? 20.0f : MantleMinHeight;
	const float MaxHeight = bInAir ? HalfHeight * 2.0f + HangReachAbove : MantleMaxHeight;
	const float TraceLength = Radius + LedgeReach;

	// 1-3 may run again from higher up: a railing above a catwalk deck hides the deck's edge, the
	// railing's own top is then the hold.
	FHitResult WallHit;
	FHitResult TopHit;
	FVector WallNormal = FVector::ZeroVector;
	FVector Into = FVector::ZeroVector;
	FVector LipPoint = FVector::ZeroVector;
	float TopZ = 0.0f;
	float Height = 0.0f;
	float ScanFromZ = FeetZ + FMath::Max(5.0f, MinHeight * 0.5f);
	bool bFound = false;
	for (int32 Attempt = 0; Attempt < 3 && !bFound; ++Attempt)
	{
		// 1. A wall in front, lowest first (obstacles start from the floor; a catwalk edge is a thin face).
		bool bWall = false;
		for (float Z = ScanFromZ; Z <= FeetZ + MaxHeight; Z += WallTraceStep)
		{
			const FVector Start(Location.X, Location.Y, Z);
			const FVector End = Start + Forward * TraceLength;
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Start, End, Channel, Params, Response) && !Hit.bStartPenetrating)
			{
				const FVector Normal = Hit.ImpactNormal.GetSafeNormal2D();
				if (FMath::Abs(Hit.ImpactNormal.Z) < 0.5f && FVector::DotProduct(Normal, -Forward) > 0.5f)
				{
					WallHit = Hit;
					bWall = true;
					if (bDebug)
					{
						DrawDebugLine(World, Start, Hit.ImpactPoint, FColor::Orange, false, 1.5f);
					}
					break;
				}
			}
		}
		if (!bWall)
		{
			return Ledge;
		}

		WallNormal = WallHit.ImpactNormal.GetSafeNormal2D();
		Into = -WallNormal;

		// 2. The top: down from above, just behind the face (close first: a railing is a few cm thick).
		bool bTop = false;
		for (const float ProbeDepth : { 4.0f, 12.0f })
		{
			const FVector ProbeXY = WallHit.ImpactPoint + Into * ProbeDepth;
			const FVector TopStart(ProbeXY.X, ProbeXY.Y, FeetZ + MaxHeight + 5.0f);
			const FVector TopEnd(ProbeXY.X, ProbeXY.Y, WallHit.ImpactPoint.Z - 2.0f);
			if (World->LineTraceSingleByChannel(TopHit, TopStart, TopEnd, Channel, Params, Response) && !TopHit.bStartPenetrating)
			{
				bTop = true;
				if (bDebug)
				{
					DrawDebugLine(World, TopStart, TopHit.ImpactPoint, FColor::Yellow, false, 1.5f);
					DrawDebugSphere(World, TopHit.ImpactPoint, 6.0f, 8, FColor::Yellow, false, 1.5f);
				}
				break;
			}
		}
		if (!bTop)
		{
			return Ledge;
		}
		if (TopHit.ImpactNormal.Z < Movement->GetWalkableFloorZ())
		{
			return Ledge; // sloped or rounded top: nothing to stand or hold on
		}
		TopZ = TopHit.ImpactPoint.Z;
		Height = TopZ - FeetZ;
		if (Height < MinHeight || Height > MaxHeight)
		{
			return Ledge;
		}

		// 3. The lip itself: a horizontal trace just under the top gives the exact edge and its normal.
		LipPoint = FVector(WallHit.ImpactPoint.X, WallHit.ImpactPoint.Y, TopZ);
		{
			const FVector Start(Location.X, Location.Y, TopZ - 4.0f);
			FHitResult LipHit;
			if (World->LineTraceSingleByChannel(LipHit, Start, Start + Forward * (TraceLength + 20.0f), Channel, Params, Response)
				&& !LipHit.bStartPenetrating && FMath::Abs(LipHit.ImpactNormal.Z) < 0.5f)
			{
				LipPoint = FVector(LipHit.ImpactPoint.X, LipHit.ImpactPoint.Y, TopZ);
				const FVector LipNormal = LipHit.ImpactNormal.GetSafeNormal2D();
				if (FVector::DotProduct(LipNormal, -Forward) > 0.3f)
				{
					WallNormal = LipNormal;
					Into = -WallNormal;
				}
			}
		}

		// Open space just above the lip: else the "top" is a floor behind a thin wall, a shelf under
		// a ceiling, or a deck behind its railing (then look again from above it).
		const FVector AboveStart = LipPoint + WallNormal * 5.0f + FVector(0.0f, 0.0f, 12.0f);
		FHitResult AboveHit;
		if (World->LineTraceSingleByChannel(AboveHit, AboveStart, AboveStart + Into * 25.0f, Channel, Params, Response))
		{
			if (bDebug)
			{
				DrawDebugLine(World, AboveStart, AboveHit.ImpactPoint, FColor::Red, false, 1.5f);
			}
			ScanFromZ = TopZ + 5.0f;
			continue;
		}
		bFound = true;
	}
	if (!bFound)
	{
		return Ledge;
	}

	Ledge.bValid = true;
	Ledge.WallPoint = LipPoint;
	Ledge.WallNormal = WallNormal;
	Ledge.TopPoint = TopHit.ImpactPoint;
	Ledge.Height = Height;
	Ledge.Actor = TopHit.GetActor();
	Ledge.bCanHang = !HasRefusalTag(TopHit, NoHangTag) && !HasRefusalTag(WallHit, NoHangTag);
	const bool bRefusesMantle = HasRefusalTag(TopHit, NoMantleTag) || HasRefusalTag(WallHit, NoMantleTag);

	// 4. Room on top (standing, else crouched), with floor under the feet, and a clear path.
	const bool bCrouchedNow = OwnerCharacter->IsCrouched();
	const float StandHalf = bCrouchedNow ? HalfHeight : GetStandingHalfHeight();
	const float CrouchHalf = GetCrouchedHalfHeightScaled();
	const FVector StandXY = LipPoint + Into * (Radius + 4.0f);

	FHitResult FloorHit;
	const bool bFloorOnTop = World->LineTraceSingleByChannel(FloorHit, FVector(StandXY.X, StandXY.Y, TopZ + 10.0f),
		FVector(StandXY.X, StandXY.Y, TopZ - 20.0f), Channel, Params, Response)
		&& FloorHit.ImpactNormal.Z >= Movement->GetWalkableFloorZ();

	if (bFloorOnTop && !bRefusesMantle)
	{
		const float FloorZ = FloorHit.ImpactPoint.Z;
		float TargetHalf = 0.0f;
		if (FitsAt(FVector(StandXY.X, StandXY.Y, FloorZ + StandHalf + FloorClearance), StandHalf, Radius))
		{
			TargetHalf = StandHalf;
		}
		else if (!bCrouchedNow && Movement->CanEverCrouch() && CrouchHalf > 0.0f
			&& FitsAt(FVector(StandXY.X, StandXY.Y, FloorZ + CrouchHalf + FloorClearance), CrouchHalf, Radius))
		{
			TargetHalf = CrouchHalf;
			Ledge.bNeedsCrouch = true;
		}

		if (TargetHalf > 0.0f)
		{
			// Crouching on the floor keeps the feet (the centre goes down); in the air it keeps the centre.
			FVector PathStart = Location;
			if (Ledge.bNeedsCrouch && !bInAir)
			{
				PathStart.Z -= HalfHeight - TargetHalf;
			}
			const float PathHalf = Ledge.bNeedsCrouch ? TargetHalf : HalfHeight;
			const FVector Stand(StandXY.X, StandXY.Y, FloorZ + TargetHalf + FloorClearance);
			const FVector Rise(PathStart.X, PathStart.Y, FMath::Max(PathStart.Z, Stand.Z + (PathHalf - TargetHalf)));
			if (SweepClear(PathStart, Rise, PathHalf, Radius) && SweepClear(Rise, Stand, TargetHalf, Radius))
			{
				Ledge.bCanMantle = true;
				Ledge.StandLocation = Stand;
			}
		}
	}

	// 5. Vault: thin obstacle with floor behind it, never higher than VaultMaxHeight above the feet.
	if (!bRefusesMantle && !bCrouchedNow && Height <= FMath::Max(VaultMaxHeight, bInAir ? MaxHeight : 0.0f))
	{
		float Depth = -1.0f;
		for (float D = 10.0f; D <= VaultMaxDepth; D += 10.0f)
		{
			const FVector Point = LipPoint + Into * D;
			FHitResult Hit;
			const bool bTop = World->LineTraceSingleByChannel(Hit, FVector(Point.X, Point.Y, TopZ + 5.0f),
				FVector(Point.X, Point.Y, TopZ - 12.0f), Channel, Params, Response);
			if (!bTop)
			{
				Depth = D;
				break;
			}
		}
		if (Depth > 0.0f)
		{
			const FVector LandXY = LipPoint + Into * (Depth + Radius + 10.0f);
			FHitResult LandHit;
			if (World->LineTraceSingleByChannel(LandHit, FVector(LandXY.X, LandXY.Y, TopZ + 5.0f),
				FVector(LandXY.X, LandXY.Y, FeetZ - VaultMaxDrop), Channel, Params, Response)
				&& !LandHit.bStartPenetrating && LandHit.ImpactNormal.Z >= Movement->GetWalkableFloorZ())
			{
				const float OverZ = TopZ + HalfHeight + 6.0f;
				const FVector Land(LandXY.X, LandXY.Y, LandHit.ImpactPoint.Z + HalfHeight + FloorClearance);
				const FVector Up(Location.X, Location.Y, FMath::Max(Location.Z, OverZ));
				const FVector BeyondXY = LipPoint + Into * (Depth + Radius + 2.0f);
				const FVector Beyond(BeyondXY.X, BeyondXY.Y, Up.Z);
				if (FitsAt(Land, HalfHeight, Radius) && SweepClear(Location, Up, HalfHeight, Radius)
					&& SweepClear(Up, Beyond, HalfHeight, Radius) && SweepClear(Beyond, Land, HalfHeight, Radius))
				{
					Ledge.bCanVault = true;
					Ledge.VaultOverPoint = Up;
					Ledge.VaultBeyondPoint = Beyond;
					Ledge.VaultLandLocation = Land;
				}
			}
		}
	}

	return Ledge;
}

// ============================================================================================
// Mantle and vault: the body is driven along a short path (Falling, no gravity, no air control)
// ============================================================================================

bool UTraversalMovesComponent::TryMantle()
{
	const UCharacterMovementComponent* Movement = GetMovement();
	if (State != ETraversalMoveState::None || bProne || !Movement || !Movement->IsMovingOnGround())
	{
		return false;
	}
	FVector Direction = GetMoveInputWorld();
	if (Direction.IsNearlyZero())
	{
		Direction = GetViewForwardFlat();
	}
	const FTraversalLedge Ledge = FindLedge(Direction, false);
	return Ledge.bValid && StartMantleFromLedge(Ledge, true, false);
}

bool UTraversalMovesComponent::StartMantleFromLedge(const FTraversalLedge& Ledge, bool bAllowVault, bool bFromHold)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!Ledge.bValid || !OwnerCharacter || !Movement)
	{
		return false;
	}

	const bool bMantleOk = Ledge.bCanMantle && CanStartMove(TraversalMovesTags::Move_Mantle);
	const bool bVaultOk = bAllowVault && Ledge.bCanVault && CanStartMove(TraversalMovesTags::Move_Vault);
	const float Speed2D = Movement->Velocity.Size2D();
	const bool bFast = bSprintHeld || Speed2D >= VaultMinSpeed;

	// From the floor, running: over the obstacle. Slow, or out of a hang: onto it, else over it
	// (a railing has no room on top).
	bool bVault = false;
	if (bVaultOk && (!bMantleOk || (bFast && !bFromHold && Ledge.Height <= VaultMaxHeight)))
	{
		bVault = true;
	}
	else if (!bMantleOk)
	{
		return false;
	}

	TArray<FVector> Points;
	const FVector Start = OwnerCharacter->GetActorLocation();
	if (bVault)
	{
		Points = { Start, Ledge.VaultOverPoint, Ledge.VaultBeyondPoint, Ledge.VaultLandLocation };
		const FVector Exit = (Ledge.VaultLandLocation - Ledge.VaultBeyondPoint).GetSafeNormal2D() * VaultExitSpeed;
		ReportNoise(VaultLoudness, Start);
		return StartPathMove(ETraversalMoveState::Vaulting, Points, VaultDuration, Exit, false);
	}

	// Crouch first if only a crouched body fits on top, then plan from where the capsule really is.
	bool bCrouchedForMantle = false;
	if (Ledge.bNeedsCrouch && !OwnerCharacter->IsCrouched())
	{
		OwnerCharacter->Crouch();
		Movement->Crouch(false);
		if (!OwnerCharacter->IsCrouched())
		{
			OwnerCharacter->UnCrouch();
			return false;
		}
		bCrouchedForMantle = true;
	}
	const FVector From = OwnerCharacter->GetActorLocation();
	const FVector Rise(From.X, From.Y, FMath::Max(From.Z, Ledge.StandLocation.Z));
	Points = { From, Rise, Ledge.StandLocation };

	const float HeightAlpha = FMath::Clamp((Ledge.Height - 100.0f) / FMath::Max(1.0f, MantleMaxHeight - 100.0f), 0.0f, 1.0f);
	const float Duration = FMath::Lerp(MantleDuration, MantleHighDuration, HeightAlpha);
	ReportNoise(MantleLoudness, From);
	PlaySound(MantleSound);
	return StartPathMove(ETraversalMoveState::Mantling, Points, Duration, FVector::ZeroVector, bCrouchedForMantle);
}

bool UTraversalMovesComponent::StartPathMove(ETraversalMoveState MoveState, const TArray<FVector>& Points, float Duration, const FVector& ExitVelocity, bool bCrouchAtEnd)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || Points.Num() < 2)
	{
		return false;
	}

	// Leave whatever held the body (hang, ladder) without letting it fall.
	if (State == ETraversalMoveState::Ladder)
	{
		CurrentLadder.Reset();
	}

	PathPoints = Points;
	PathLengths.Reset();
	PathTotalLength = 0.0f;
	for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
	{
		const float Length = FVector::Dist(PathPoints[Index - 1], PathPoints[Index]);
		PathLengths.Add(Length);
		PathTotalLength += Length;
	}
	PathDuration = FMath::Max(0.05f, Duration);
	PathTime = 0.0f;
	PathExitVelocity = ExitVelocity;
	bPathCrouchAtEnd = bCrouchAtEnd;

	if (!bPathSettingsSaved)
	{
		SavedGravityScale = Movement->GravityScale;
		SavedAirControl = Movement->AirControl;
		bPathSettingsSaved = true;
	}
	Movement->GravityScale = 0.0f;
	Movement->AirControl = 0.0f;

	OwnerCharacter->StopJumping();
	SetState(MoveState, true);
	Movement->Velocity = FVector::ZeroVector;
	Movement->SetMovementMode(MOVE_Falling);
	SuppressLandingUntil = Now() + PathDuration + 0.3f;

	if (IsDebugDrawing())
	{
		for (int32 Index = 1; Index < PathPoints.Num(); ++Index)
		{
			DrawDebugLine(GetWorld(), PathPoints[Index - 1], PathPoints[Index], FColor::Magenta, false, 2.0f, 0, 2.0f);
		}
	}
	return true;
}

FVector UTraversalMovesComponent::EvaluatePath(float Alpha) const
{
	if (PathPoints.Num() == 0)
	{
		return FVector::ZeroVector;
	}
	if (PathTotalLength <= KINDA_SMALL_NUMBER)
	{
		return PathPoints.Last();
	}
	float Distance = FMath::Clamp(Alpha, 0.0f, 1.0f) * PathTotalLength;
	for (int32 Index = 0; Index < PathLengths.Num(); ++Index)
	{
		const float Length = PathLengths[Index];
		if (Distance <= Length || Index == PathLengths.Num() - 1)
		{
			const float SegmentAlpha = Length > KINDA_SMALL_NUMBER ? FMath::Clamp(Distance / Length, 0.0f, 1.0f) : 1.0f;
			return FMath::Lerp(PathPoints[Index], PathPoints[Index + 1], SegmentAlpha);
		}
		Distance -= Length;
	}
	return PathPoints.Last();
}

void UTraversalMovesComponent::TickPathMove(float DeltaTime)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || DeltaTime <= 0.0f)
	{
		return;
	}

	const float Alpha = PathTime / PathDuration;
	// The movement landed us (end of a vault going down) or something else took the body.
	if (Movement->MovementMode != MOVE_Falling)
	{
		FinishPathMove(Alpha > 0.7f);
		return;
	}

	PathTime += DeltaTime;
	const float Eased = FMath::SmoothStep(0.0f, 1.0f, FMath::Clamp(PathTime / PathDuration, 0.0f, 1.0f));
	const FVector Target = EvaluatePath(Eased);
	const FVector Current = OwnerCharacter->GetActorLocation();

	if (PathTime >= PathDuration)
	{
		const bool bArrived = FVector::DistSquared(Current, PathPoints.Last()) < FMath::Square(6.0f);
		if (bArrived || PathTime >= PathDuration + 0.25f)
		{
			FinishPathMove(bArrived || FVector::DistSquared(Current, PathPoints.Last()) < FMath::Square(30.0f));
			return;
		}
	}

	// The movement component moves the capsule (sweeps, overlaps, volumes) at this velocity this frame.
	Movement->Velocity = ((Target - Current) / DeltaTime).GetClampedToMaxSize(TraversalMovesComponentPrivate::MaxPathCorrectionSpeed);
}

void UTraversalMovesComponent::FinishPathMove(bool bCompleted)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();

	SetState(ETraversalMoveState::None, bCompleted);
	SuppressLandingUntil = Now() + 0.2f;

	if (Movement && bPathSettingsSaved)
	{
		Movement->GravityScale = SavedGravityScale;
		Movement->AirControl = SavedAirControl;
		bPathSettingsSaved = false;
	}
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	if (Movement->MovementMode == MOVE_Falling)
	{
		// On top of the ledge, a couple of centimetres above it: walk at once rather than fall.
		FFindFloorResult Floor;
		Movement->FindFloor(OwnerCharacter->GetCapsuleComponent()->GetComponentLocation(), Floor, false);
		if (Floor.IsWalkableFloor() && Floor.FloorDist <= 10.0f)
		{
			Movement->SetMovementMode(MOVE_Walking);
		}
	}
	Movement->Velocity = Movement->IsMovingOnGround() ? FVector(PathExitVelocity.X, PathExitVelocity.Y, 0.0f) : PathExitVelocity;

	// Crouched only to fit: stand up as soon as there is room, unless Crouch is held.
	if (bPathCrouchAtEnd && !bCrouchHeld)
	{
		OwnerCharacter->UnCrouch();
	}
	bPathCrouchAtEnd = false;
	PathPoints.Reset();
	PathLengths.Reset();
}

// ============================================================================================
// Ledge hang
// ============================================================================================

bool UTraversalMovesComponent::TryStartHang(bool bExplicit)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || State != ETraversalMoveState::None || bProne || !Movement->IsFalling())
	{
		return false;
	}
	if (Now() < RegrabAllowedTime || Movement->Velocity.Z > HangMaxUpSpeed)
	{
		return false;
	}

	FVector Direction = GetMoveInputWorld();
	if (Direction.IsNearlyZero())
	{
		if (bAirMovesNeedInput && !bExplicit)
		{
			return false;
		}
		Direction = GetViewForwardFlat();
	}

	const FTraversalLedge Ledge = FindLedge(Direction, true);
	if (!Ledge.bValid)
	{
		return false;
	}

	// Within easy reach: straight on top.
	if (Ledge.Height <= AirMantleMaxHeight && (Ledge.bCanMantle || Ledge.bCanVault) && StartMantleFromLedge(Ledge, true, true))
	{
		return true;
	}

	if (!Ledge.bCanHang || !CanStartMove(TraversalMovesTags::Move_LedgeHang))
	{
		return false;
	}

	const UCapsuleComponent* Capsule = GetCapsule();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float TopZ = Ledge.TopPoint.Z;
	// The hands need the lip between the chest and the raised hands.
	if (TopZ < OwnerCharacter->GetActorLocation().Z)
	{
		return false;
	}
	const FVector HangXY = Ledge.WallPoint + Ledge.WallNormal * (Radius + 2.0f);
	const FVector HangLocation(HangXY.X, HangXY.Y, TopZ - HangHeadBelowLedge - HalfHeight);
	if (!FitsAt(HangLocation, HalfHeight, Radius) || !SweepClear(OwnerCharacter->GetActorLocation(), HangLocation, HalfHeight, Radius))
	{
		return false;
	}

	HangWallNormal = Ledge.WallNormal;
	HangLedgeZ = TopZ;
	HangTarget = HangLocation;
	HangStartTime = Now();
	HangActor = Ledge.Actor.Get();
	bGripWarned = false;
	bHangInputReleased = false;
	ClimbIntentTime = 0.0f;

	OwnerCharacter->StopJumping();
	SetState(ETraversalMoveState::Hanging, true);
	Movement->Velocity = FVector::ZeroVector;
	Movement->SetMovementMode(MOVE_Custom, 0);
	ReportNoise(HangGrabLoudness, HangLocation);
	PlaySound(HangGrabSound);
	return true;
}

void UTraversalMovesComponent::TickHang(float DeltaTime)
{
	using namespace TraversalMovesComponentPrivate;

	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	const UWorld* World = GetWorld();
	if (!OwnerCharacter || !Movement || !World || DeltaTime <= 0.0f)
	{
		return;
	}
	// The thing we held was destroyed (falling debris, broken catwalk).
	if (HangActor.IsStale())
	{
		LeaveHang(false);
		return;
	}

	if (HangMaxTime > 0.0f)
	{
		const float Left = HangMaxTime - (Now() - HangStartTime);
		if (Left <= 2.0f && !bGripWarned)
		{
			bGripWarned = true;
			if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
			{
				Bus->PublishEventWithDetails(TraversalMovesTags::Event_Traversal_GripSlipping, OwnerCharacter,
					FGameplayTagContainer(TraversalMovesTags::Move_LedgeHang), FMath::Max(0.0f, Left), TEXT("LedgeHang"), OwnerCharacter);
			}
		}
		if (Left <= 0.0f)
		{
			LeaveHang(false);
			return;
		}
	}

	// Forward still held from the jump does not climb: release it first.
	const FVector2D Input = GetMoveInput();
	if (Input.Y < 0.3f)
	{
		bHangInputReleased = true;
	}
	if (Input.Y < -0.6f)
	{
		LeaveHang(false);
		return;
	}
	if (Input.Y > 0.6f && bHangInputReleased)
	{
		ClimbIntentTime += DeltaTime;
		if (ClimbIntentTime >= 0.15f)
		{
			ClimbIntentTime = 0.0f;
			ClimbFromHang();
			return;
		}
	}
	else
	{
		ClimbIntentTime = 0.0f;
	}

	const UCapsuleComponent* Capsule = GetCapsule();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Location = OwnerCharacter->GetActorLocation();
	FVector Desired = HangTarget;

	// Shimmy: probe the ledge where the hands would go.
	if (FMath::Abs(Input.X) > 0.2f && ShimmySpeed > 0.0f)
	{
		const FVector Right = FVector::CrossProduct(FVector::UpVector, -HangWallNormal).GetSafeNormal();
		const FVector Candidate = HangTarget + Right * (Input.X * ShimmySpeed * DeltaTime);
		const ECollisionChannel Channel = Capsule->GetCollisionObjectType();
		const FCollisionQueryParams Params = MakeQueryParams(SCENE_QUERY_STAT_NAME_ONLY(TraversalShimmy));
		const FCollisionResponseParams Response(Capsule->GetCollisionResponseToChannels());

		const FVector WallStart(Candidate.X, Candidate.Y, HangLedgeZ - 5.0f);
		FHitResult WallHit;
		if (World->LineTraceSingleByChannel(WallHit, WallStart, WallStart - HangWallNormal * (Radius + 25.0f), Channel, Params, Response)
			&& !WallHit.bStartPenetrating && FMath::Abs(WallHit.ImpactNormal.Z) < 0.5f && !HasRefusalTag(WallHit, NoHangTag))
		{
			const FVector NewNormal = WallHit.ImpactNormal.GetSafeNormal2D();
			const FVector Probe = WallHit.ImpactPoint - NewNormal * 12.0f;
			FHitResult TopHit;
			if (FVector::DotProduct(NewNormal, HangWallNormal) > 0.7f
				&& World->LineTraceSingleByChannel(TopHit, FVector(Probe.X, Probe.Y, HangLedgeZ + 25.0f), FVector(Probe.X, Probe.Y, HangLedgeZ - 25.0f), Channel, Params, Response)
				&& !TopHit.bStartPenetrating && TopHit.ImpactNormal.Z >= Movement->GetWalkableFloorZ() && !HasRefusalTag(TopHit, NoHangTag))
			{
				const FVector NewXY = WallHit.ImpactPoint + NewNormal * (Radius + 2.0f);
				Desired = FVector(NewXY.X, NewXY.Y, TopHit.ImpactPoint.Z - HangHeadBelowLedge - HalfHeight);
				HangWallNormal = NewNormal;
				HangLedgeZ = TopHit.ImpactPoint.Z;
				HangActor = TopHit.GetActor();
			}
		}
	}

	// Move toward the hold (snap in, or shimmy), swept so walls and pipes stop the body.
	const FVector Delta = (Desired - Location).GetClampedToMaxSize(HangSnapSpeed * DeltaTime);
	if (!Delta.IsNearlyZero(0.01f))
	{
		FHitResult Hit;
		Movement->SafeMoveUpdatedComponent(Delta, OwnerCharacter->GetActorQuat(), true, Hit);
		if (Hit.IsValidBlockingHit())
		{
			static_cast<UMovementComponent*>(Movement)->SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
		}
	}
	const FVector Moved = OwnerCharacter->GetActorLocation() - Location;
	HangTarget = Desired;
	// A blocked shimmy keeps the hands where the body actually is.
	if (FVector::DistSquared2D(OwnerCharacter->GetActorLocation(), Desired) > FMath::Square(Radius))
	{
		HangTarget = OwnerCharacter->GetActorLocation();
	}
	Movement->Velocity = Moved / DeltaTime;
}

void UTraversalMovesComponent::ClimbFromHang()
{
	if (State != ETraversalMoveState::Hanging)
	{
		return;
	}
	const FTraversalLedge Ledge = FindLedge(-HangWallNormal, true);
	if (Ledge.bValid)
	{
		// A failed climb (no room on top) keeps hanging.
		StartMantleFromLedge(Ledge, true, true);
	}
}

void UTraversalMovesComponent::LeaveHang(bool bLeap)
{
	UCharacterMovementComponent* Movement = GetMovement();
	if (State != ETraversalMoveState::Hanging)
	{
		return;
	}
	SetState(ETraversalMoveState::None, bLeap);
	RegrabAllowedTime = Now() + RegrabDelay;
	HangActor.Reset();
	if (!Movement)
	{
		return;
	}
	Movement->SetMovementMode(MOVE_Falling);
	if (bLeap)
	{
		Movement->Velocity = GetViewForwardFlat() * LeapSpeed + FVector::UpVector * LeapUpSpeed;
		ReportNoise(HangGrabLoudness, GetOwner()->GetActorLocation());
	}
	else
	{
		Movement->Velocity = HangWallNormal * 60.0f;
	}
}

// ============================================================================================
// Ladders
// ============================================================================================

void UTraversalMovesComponent::NotifyLadderOverlap(ATraversalLadderVolume* Ladder, bool bInside)
{
	if (!Ladder)
	{
		return;
	}
	NearbyLadders.RemoveAll([](const TWeakObjectPtr<ATraversalLadderVolume>& Entry) { return !Entry.IsValid(); });
	if (bInside)
	{
		NearbyLadders.AddUnique(Ladder);
		return;
	}
	NearbyLadders.Remove(Ladder);
	if (State == ETraversalMoveState::Ladder && CurrentLadder.Get() == Ladder)
	{
		LeaveLadder(false);
	}
}

bool UTraversalMovesComponent::TryGrabLadder()
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || NearbyLadders.Num() == 0 || State != ETraversalMoveState::None || bProne)
	{
		return false;
	}
	if (Now() < RegrabAllowedTime || (!Movement->IsMovingOnGround() && !Movement->IsFalling()))
	{
		return false;
	}
	const FVector2D Input = GetMoveInput();
	if (Input.Y < 0.5f)
	{
		return false;
	}

	const FVector ViewFlat = GetViewForwardFlat();
	const float GrabCos = FMath::Cos(FMath::DegreesToRadians(LadderGrabAngle));
	const UCapsuleComponent* Capsule = GetCapsule();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Location = OwnerCharacter->GetActorLocation();

	// A copy: swinging onto the rungs from the top moves the body, which can add or remove nearby ladders.
	const TArray<TWeakObjectPtr<ATraversalLadderVolume>> Candidates = NearbyLadders;
	for (const TWeakObjectPtr<ATraversalLadderVolume>& Weak : Candidates)
	{
		ATraversalLadderVolume* Ladder = Weak.Get();
		if (!Ladder || !Ladder->bEnabled)
		{
			continue;
		}
		const FVector Side = Ladder->GetClimbSideDirection();
		const float SideDistance = FVector::DotProduct(Location - Ladder->GetRungPlanePoint(), Side);
		const bool bFacingRungs = FVector::DotProduct(ViewFlat, -Side) >= GrabCos;
		const bool bFacingHole = FVector::DotProduct(ViewFlat, Side) >= GrabCos;

		bool bFromTop = false;
		if (SideDistance >= 0.0f && bFacingRungs)
		{
			// Walking (or jumping) into the rungs.
		}
		else if (SideDistance < Radius && bFacingHole && Movement->IsMovingOnGround()
			&& Location.Z - HalfHeight > Ladder->GetBottomZ() + HalfHeight)
		{
			// On the upper floor, stepping into the hole: swing onto the rungs.
			bFromTop = true;
		}
		else
		{
			continue;
		}

		if (!CanStartMove(TraversalMovesTags::Move_Ladder))
		{
			return false;
		}

		const float Lateral = FMath::Clamp(Ladder->GetLateralOffset(Location), -FMath::Max(0.0f, Ladder->GetHalfWidth() - Radius * 0.5f), FMath::Max(0.0f, Ladder->GetHalfWidth() - Radius * 0.5f));
		const FVector LineXY = Ladder->GetRungPlanePoint() + Side * (Radius + LadderGap) + Ladder->GetLateralDirection() * (Lateral - Ladder->GetLateralOffset(Ladder->GetRungPlanePoint()));
		if (bFromTop)
		{
			TArray<AActor*> Meshes;
			for (const TObjectPtr<AActor>& Mesh : Ladder->PassThroughActors)
			{
				Meshes.Add(Mesh.Get());
			}
			SetPassThroughActors(Meshes);
			// Over the edge without a sweep (ladder rails often stick out above the floor).
			const FVector Target(LineXY.X, LineXY.Y, FMath::Min(Location.Z - 20.0f, Ladder->GetTopZ() - HalfHeight));
			if (!FitsAt(Target, HalfHeight, Radius))
			{
				SetPassThroughActors(TArray<AActor*>());
				continue;
			}
			OwnerCharacter->SetActorLocation(Target, false, nullptr, ETeleportType::TeleportPhysics);
		}

		TArray<AActor*> LadderMeshes;
		for (const TObjectPtr<AActor>& Mesh : Ladder->PassThroughActors)
		{
			LadderMeshes.Add(Mesh.Get());
		}
		SetPassThroughActors(LadderMeshes);
		CurrentLadder = Ladder;
		LadderRungDistance = 0.0f;
		LadderLastVertical = bFromTop ? -1.0f : 1.0f;
		OwnerCharacter->StopJumping();
		SetState(ETraversalMoveState::Ladder, true, Ladder->EventName);
		Movement->Velocity = FVector::ZeroVector;
		Movement->SetMovementMode(MOVE_Custom, 0);
		ReportNoise(LadderRungLoudness * Ladder->NoiseMultiplier, OwnerCharacter->GetActorLocation());
		return true;
	}
	return false;
}

float UTraversalMovesComponent::GetLadderVerticalInput() const
{
	const FVector2D Input = GetMoveInput();
	const ATraversalLadderVolume* Ladder = CurrentLadder.Get();
	const ACharacter* OwnerCharacter = Character.Get();
	if (!Ladder || !OwnerCharacter || FMath::Abs(Input.Y) < 0.1f)
	{
		return 0.0f;
	}
	const bool bFacingRungs = FVector::DotProduct(GetViewForwardFlat(), -Ladder->GetClimbSideDirection()) >= 0.0f;
	const float Pitch = FRotator::NormalizeAxis(OwnerCharacter->GetControlRotation().Pitch);
	// Facing the rungs, forward climbs unless looking well down; facing away, forward goes down.
	const float Sign = bFacingRungs ? (Pitch < -LadderLookDownAngle ? -1.0f : 1.0f) : -1.0f;
	return FMath::Clamp(Input.Y * Sign, -1.0f, 1.0f);
}

void UTraversalMovesComponent::TickLadder(float DeltaTime)
{
	using namespace TraversalMovesComponentPrivate;

	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	ATraversalLadderVolume* Ladder = CurrentLadder.Get();
	if (!OwnerCharacter || !Movement || DeltaTime <= 0.0f)
	{
		return;
	}
	if (!Ladder || !Ladder->bEnabled)
	{
		LeaveLadder(false);
		return;
	}

	const UCapsuleComponent* Capsule = GetCapsule();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Location = OwnerCharacter->GetActorLocation();
	const FVector Side = Ladder->GetClimbSideDirection();
	const FVector LateralDir = Ladder->GetLateralDirection();

	float Vertical = GetLadderVerticalInput() * LadderClimbSpeed * Ladder->ClimbSpeedMultiplier;
	if (bCrouchHeld && Ladder->bAllowSlideDown)
	{
		Vertical = -LadderSlideSpeed;
	}
	// The centre never goes above the box: a ladder ending under a closed hatch stops there.
	if (Vertical > 0.0f && Location.Z + Vertical * DeltaTime > Ladder->GetTopZ())
	{
		Vertical = FMath::Max(0.0f, (Ladder->GetTopZ() - Location.Z) / DeltaTime);
	}
	if (!FMath::IsNearlyZero(Vertical))
	{
		LadderLastVertical = Vertical;
	}

	// Top: climb onto the floor behind the rungs.
	if (Vertical > 0.0f && Ladder->bTopExit)
	{
		const FTraversalLedge Ledge = FindLedge(-Side, true);
		if (Ledge.bValid && Ledge.Height <= AirMantleMaxHeight && (Ledge.bCanMantle || Ledge.bCanVault))
		{
			// Onto the landing, or over its railing.
			if (StartMantleFromLedge(Ledge, true, true))
			{
				RegrabAllowedTime = Now() + RegrabDelay;
				return;
			}
		}
	}

	// Keep on the rung line (and within the ladder's width), move along it.
	const float MaxLateral = FMath::Max(0.0f, Ladder->GetHalfWidth() - Radius * 0.5f);
	const float CentreLateral = Ladder->GetLateralOffset(Ladder->GetRungPlanePoint());
	float Lateral = Ladder->GetLateralOffset(Location) - CentreLateral;
	Lateral = FMath::Clamp(Lateral + GetMoveInput().X * LadderLateralSpeed * DeltaTime, -MaxLateral, MaxLateral);
	const FVector Line = Ladder->GetRungPlanePoint() + Side * (Radius + LadderGap) + LateralDir * Lateral;
	const FVector Snap = FVector(Line.X - Location.X, Line.Y - Location.Y, 0.0f).GetClampedToMaxSize(LadderSnapSpeed * DeltaTime);
	const FVector Delta = Snap + FVector(0.0f, 0.0f, Vertical * DeltaTime);

	FHitResult Hit;
	if (!Delta.IsNearlyZero(0.01f))
	{
		Movement->SafeMoveUpdatedComponent(Delta, OwnerCharacter->GetActorQuat(), true, Hit);
		if (Hit.IsValidBlockingHit())
		{
			static_cast<UMovementComponent*>(Movement)->SlideAlongSurface(Delta, 1.0f - Hit.Time, Hit.Normal, Hit, true);
		}
	}
	const FVector NewLocation = OwnerCharacter->GetActorLocation();
	const float MovedZ = NewLocation.Z - Location.Z;
	Movement->Velocity = (NewLocation - Location) / DeltaTime;

	// One clank per rung.
	LadderRungDistance += FMath::Abs(MovedZ);
	if (LadderRungDistance >= Ladder->RungSpacing)
	{
		LadderRungDistance = FMath::Fmod(LadderRungDistance, Ladder->RungSpacing);
		const float Loudness = LadderRungLoudness * Ladder->NoiseMultiplier * (Vertical < -LadderClimbSpeed * 1.5f ? 2.0f : 1.0f);
		ReportNoise(Loudness, NewLocation);
		if (Ladder->RungSounds.Num() > 0)
		{
			PlaySound(Ladder->RungSounds[FMath::RandRange(0, Ladder->RungSounds.Num() - 1)]);
		}
	}

	// Bottom: feet on the floor while going down = step off.
	if (Vertical < 0.0f)
	{
		FFindFloorResult Floor;
		Movement->FindFloor(Capsule->GetComponentLocation(), Floor, false);
		if (Floor.IsWalkableFloor() && Floor.FloorDist <= 5.0f)
		{
			LeaveLadder(false);
			Movement->SetMovementMode(MOVE_Walking);
		}
	}
}

void UTraversalMovesComponent::LeaveLadder(bool bJumpOff)
{
	UCharacterMovementComponent* Movement = GetMovement();
	const ATraversalLadderVolume* Ladder = CurrentLadder.Get();
	if (State != ETraversalMoveState::Ladder)
	{
		return;
	}
	const FVector Side = Ladder ? Ladder->GetClimbSideDirection() : -GetViewForwardFlat();
	CurrentLadder.Reset();
	SetState(ETraversalMoveState::None, true);
	RegrabAllowedTime = Now() + RegrabDelay;
	if (!Movement)
	{
		return;
	}
	Movement->SetMovementMode(MOVE_Falling);
	Movement->Velocity = bJumpOff ? Side * LadderJumpOffSpeed + FVector::UpVector * 200.0f : Side * 30.0f;
}

// ============================================================================================
// Slide
// ============================================================================================

bool UTraversalMovesComponent::TrySlide()
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || State != ETraversalMoveState::None || bProne || !Movement->IsMovingOnGround())
	{
		return false;
	}
	const float Speed = Movement->Velocity.Size2D();
	if (Now() < SlideAllowedTime || Speed < SlideMinStartSpeed || !Movement->CanEverCrouch()
		|| !CanStartMove(TraversalMovesTags::Move_Slide))
	{
		return false;
	}

	SlideSavedGroundFriction = Movement->GroundFriction;
	SlideSavedBraking = Movement->BrakingDecelerationWalking;
	SlideSavedMaxAcceleration = Movement->MaxAcceleration;
	SlideSavedBrakingFriction = Movement->BrakingFriction;
	// No friction or braking: the speed above the crouch limit is kept and only steered
	// (the movement never speeds a body up beyond its max speed, but does not slow it either).
	Movement->GroundFriction = 0.0f;
	Movement->BrakingDecelerationWalking = 0.0f;
	Movement->MaxAcceleration = SlideSteering;
	Movement->BrakingFriction = 0.0f;
	SlideSpeed = FMath::Min(Speed + SlideStartBoost, SlideMaxSpeed);
	Movement->Velocity = Movement->Velocity.GetSafeNormal2D() * SlideSpeed;

	OwnerCharacter->Crouch();
	SetState(ETraversalMoveState::Sliding, true);
	ReportNoise(SlideLoudness, OwnerCharacter->GetActorLocation());
	PlaySound(SlideSound);
	return true;
}

void UTraversalMovesComponent::TickSlide(float DeltaTime)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement || DeltaTime <= 0.0f)
	{
		return;
	}
	// Off an edge: keep the momentum in the air. Crouch released: the character stands up.
	if (!Movement->IsMovingOnGround() || !bCrouchHeld)
	{
		StopSlide(true);
		return;
	}

	FVector Velocity2D(Movement->Velocity.X, Movement->Velocity.Y, 0.0f);
	const FVector Direction = Velocity2D.GetSafeNormal();
	if (Direction.IsNearlyZero())
	{
		StopSlide(true);
		return;
	}
	// A wall or a crate slowed the body down: the slide follows.
	SlideSpeed = FMath::Min(SlideSpeed, Velocity2D.Size() + 50.0f);

	FVector FloorNormal = FVector::UpVector;
	if (Movement->CurrentFloor.bBlockingHit)
	{
		FloorNormal = Movement->CurrentFloor.HitResult.ImpactNormal;
	}
	const FVector Gravity(0.0f, 0.0f, Movement->GetGravityZ());
	const FVector AlongSlope = Gravity - FloorNormal * FVector::DotProduct(Gravity, FloorNormal);
	SlideSpeed += FVector::DotProduct(AlongSlope, Direction) * SlideSlopeFactor * DeltaTime;
	SlideSpeed -= SlideFriction * DeltaTime;
	SlideSpeed = FMath::Clamp(SlideSpeed, 0.0f, SlideMaxSpeed);

	if (SlideSpeed <= SlideEndSpeed)
	{
		StopSlide(true);
		return;
	}
	Movement->Velocity = Direction * SlideSpeed;
}

void UTraversalMovesComponent::StopSlide(bool bCompleted)
{
	UCharacterMovementComponent* Movement = GetMovement();
	if (State != ETraversalMoveState::Sliding)
	{
		return;
	}
	SetState(ETraversalMoveState::None, bCompleted);
	SlideAllowedTime = Now() + SlideCooldown;
	if (!Movement)
	{
		return;
	}
	// Put back only what nobody changed meanwhile.
	if (FMath::IsNearlyZero(Movement->GroundFriction))
	{
		Movement->GroundFriction = SlideSavedGroundFriction;
	}
	if (FMath::IsNearlyZero(Movement->BrakingDecelerationWalking))
	{
		Movement->BrakingDecelerationWalking = SlideSavedBraking;
	}
	if (FMath::IsNearlyZero(Movement->BrakingFriction))
	{
		Movement->BrakingFriction = SlideSavedBrakingFriction;
	}
	if (FMath::IsNearlyEqual(Movement->MaxAcceleration, SlideSteering))
	{
		Movement->MaxAcceleration = SlideSavedMaxAcceleration;
	}
}

// ============================================================================================
// Prone
// ============================================================================================

bool UTraversalMovesComponent::ResizeCrouchedCapsule(float NewUnscaledHalfHeight)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	UCapsuleComponent* Capsule = GetCapsule();
	if (!OwnerCharacter || !Movement || !Capsule)
	{
		return false;
	}
	NewUnscaledHalfHeight = FMath::Max(NewUnscaledHalfHeight, Capsule->GetUnscaledCapsuleRadius());
	if (!OwnerCharacter->IsCrouched())
	{
		Movement->SetCrouchedHalfHeight(NewUnscaledHalfHeight);
		return true;
	}

	const float Scale = Capsule->GetShapeScale();
	const float OldHalf = Capsule->GetScaledCapsuleHalfHeight();
	const float NewHalf = NewUnscaledHalfHeight * Scale;
	// Feet stay where they are.
	const FVector NewLocation = OwnerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, NewHalf - OldHalf);
	if (NewHalf > OldHalf && !FitsAt(NewLocation, NewHalf, Capsule->GetScaledCapsuleRadius()))
	{
		return false;
	}

	Capsule->SetCapsuleSize(Capsule->GetUnscaledCapsuleRadius(), NewUnscaledHalfHeight, true);
	Movement->SetCrouchedHalfHeight(NewUnscaledHalfHeight);

	// Same mesh offset as a normal crouch to that height (feet on the floor). It only sets the
	// relative location: the move below brings the mesh along.
	const float DefaultHalf = GetStandingHalfHeight() / FMath::Max(Scale, KINDA_SMALL_NUMBER);
	OwnerCharacter->OnStartCrouch(DefaultHalf - NewUnscaledHalfHeight, (DefaultHalf - NewUnscaledHalfHeight) * Scale);
	OwnerCharacter->SetActorLocation(NewLocation, false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

void UTraversalMovesComponent::ApplyProneMeshDrop()
{
	ACharacter* OwnerCharacter = Character.Get();
	const UCapsuleComponent* Capsule = GetCapsule();
	USkeletalMeshComponent* Mesh = OwnerCharacter ? OwnerCharacter->GetMesh() : nullptr;
	if (!bProne || !Mesh || !Capsule || ProneMeshDrop <= 0.0f)
	{
		return;
	}
	const float ProneHalf = FMath::Max(ProneHalfHeight, Capsule->GetUnscaledCapsuleRadius());
	// Only at the prone size (a duct may have its own crouch height and mesh drop meanwhile).
	if (!FMath::IsNearlyEqual(Capsule->GetUnscaledCapsuleHalfHeight(), ProneHalf, 0.5f))
	{
		return;
	}
	const ACharacter* Defaults = OwnerCharacter->GetClass()->GetDefaultObject<ACharacter>();
	const float DefaultMeshZ = Defaults && Defaults->GetMesh() ? Defaults->GetMesh()->GetRelativeLocation().Z : 0.0f;
	const float DefaultHalf = GetStandingHalfHeight() / FMath::Max(Capsule->GetShapeScale(), KINDA_SMALL_NUMBER);
	const float Expected = DefaultMeshZ + (DefaultHalf - ProneHalf) - ProneMeshDrop;
	FVector Relative = Mesh->GetRelativeLocation();
	if (!FMath::IsNearlyEqual(Relative.Z, Expected, 0.5f))
	{
		Relative.Z = Expected;
		Mesh->SetRelativeLocation(Relative);
	}
}

bool UTraversalMovesComponent::SetProne(bool bInProne, bool bToCrouch)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return false;
	}

	if (bInProne)
	{
		if (bProne)
		{
			return true;
		}
		if (State != ETraversalMoveState::None || !Movement->IsMovingOnGround() || !Movement->CanEverCrouch()
			|| !CanStartMove(TraversalMovesTags::Move_Prone))
		{
			return false;
		}
		ProneSavedCrouchedHalfHeight = Movement->GetCrouchedHalfHeight();
		ProneSavedCrouchedSpeed = Movement->MaxWalkSpeedCrouched;
		if (OwnerCharacter->IsCrouched())
		{
			if (!ResizeCrouchedCapsule(ProneHalfHeight))
			{
				return false;
			}
		}
		else
		{
			Movement->SetCrouchedHalfHeight(FMath::Max(ProneHalfHeight, GetCapsule()->GetUnscaledCapsuleRadius()));
			OwnerCharacter->Crouch();
			Movement->Crouch(false);
			if (!OwnerCharacter->IsCrouched())
			{
				Movement->SetCrouchedHalfHeight(ProneSavedCrouchedHalfHeight);
				return false;
			}
		}
		Movement->MaxWalkSpeedCrouched = ProneSpeed;
		bProne = true;
		ApplyProneMeshDrop();
		PublishMove(TraversalMovesTags::Move_Prone, true, true, NAME_None);
		return true;
	}

	if (!bProne)
	{
		return true;
	}
	// Getting up asks the gates too: a duct keeps you down.
	if (!IActionGateInterface::CanActorPerform(GetOwner(), TraversalMovesTags::Move_Prone))
	{
		return false;
	}
	if (!ResizeCrouchedCapsule(ProneSavedCrouchedHalfHeight))
	{
		return false; // no room even crouched (under a bed): stay down
	}
	if (FMath::IsNearlyEqual(Movement->MaxWalkSpeedCrouched, ProneSpeed))
	{
		Movement->MaxWalkSpeedCrouched = ProneSavedCrouchedSpeed;
	}
	bProne = false;
	if (!bToCrouch && !bCrouchHeld)
	{
		OwnerCharacter->UnCrouch(); // stands as soon as there is room
	}
	PublishMove(TraversalMovesTags::Move_Prone, false, true, NAME_None);
	return true;
}

void UTraversalMovesComponent::TickProne()
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!bProne || !OwnerCharacter || !Movement)
	{
		return;
	}
	// A released Crouch key never stands a prone body up.
	if (!Movement->bWantsToCrouch)
	{
		OwnerCharacter->Crouch();
	}
	ApplyProneMeshDrop();
}

// ============================================================================================
// Air: coyote time, jump buffer, catches, landings
// ============================================================================================

void UTraversalMovesComponent::TickAir(float DeltaTime)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	const bool bFalling = Movement->IsFalling();
	if (bFalling && State == ETraversalMoveState::None)
	{
		LastFallSpeed = FMath::Max(0.0f, -Movement->Velocity.Z);
	}
	// Walked off an edge (not a jump): a short grace period to still jump.
	if (bFalling && !bWasFalling && State == ETraversalMoveState::None
		&& OwnerCharacter->JumpCurrentCount == 0 && Movement->Velocity.Z <= 10.0f)
	{
		CoyoteUntil = Now() + CoyoteTime;
	}
	bWasFalling = bFalling;

	if (bJumpQueued)
	{
		bJumpQueued = false;
		if (Movement->IsMovingOnGround() && State == ETraversalMoveState::None && !bProne)
		{
			OwnerCharacter->Jump();
		}
	}

	if (bFalling && State == ETraversalMoveState::None && !bProne)
	{
		TryStartHang(false);
	}
	(void)DeltaTime;
}

void UTraversalMovesComponent::HandleJumpPressed()
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	switch (State)
	{
	case ETraversalMoveState::Hanging:
		if (FVector::DotProduct(GetViewForwardFlat(), HangWallNormal) > 0.3f)
		{
			LeaveHang(true);
		}
		else
		{
			ClimbFromHang();
		}
		return;
	case ETraversalMoveState::Ladder:
		LeaveLadder(true);
		return;
	case ETraversalMoveState::Sliding:
		// Jump out of a slide, keeping the speed (a crouched character cannot jump: stand first).
		StopSlide(true);
		Movement->UnCrouch(false);
		OwnerCharacter->UnCrouch();
		if (!OwnerCharacter->IsCrouched())
		{
			OwnerCharacter->Jump();
		}
		return;
	case ETraversalMoveState::Mantling:
	case ETraversalMoveState::Vaulting:
		return;
	default:
		break;
	}

	if (bProne)
	{
		SetProne(false);
		return;
	}

	if (Movement->IsMovingOnGround())
	{
		if (TryMantle())
		{
			OwnerCharacter->StopJumping();
		}
		return;
	}

	if (Movement->IsFalling())
	{
		if (bEnableJumpAssist && Now() <= CoyoteUntil && OwnerCharacter->JumpCurrentCount == 0
			&& CanStartMove(TraversalMovesTags::Move_JumpAssist))
		{
			CoyoteUntil = -100.0f;
			OwnerCharacter->LaunchCharacter(FVector(0.0f, 0.0f, Movement->JumpZVelocity), false, true);
			OwnerCharacter->JumpCurrentCount = 1;
			return;
		}
		if (TryStartHang(true))
		{
			return;
		}
		if (bEnableJumpAssist)
		{
			JumpBufferedUntil = Now() + JumpBufferTime;
		}
	}
}

void UTraversalMovesComponent::HandleLanded(const FHitResult& Hit)
{
	const UCharacterMovementComponent* Movement = GetMovement();
	const float Speed = FMath::Max(LastFallSpeed, Movement ? -Movement->Velocity.Z : 0.0f);
	LastFallSpeed = 0.0f;
	CoyoteUntil = -100.0f;

	if (State != ETraversalMoveState::None || Now() < SuppressLandingUntil)
	{
		return; // the end of a vault or mantle, not a fall
	}

	if (Now() <= JumpBufferedUntil && CanStartMove(TraversalMovesTags::Move_JumpAssist))
	{
		bJumpQueued = true;
	}
	JumpBufferedUntil = -100.0f;

	if (Speed < HardLandingSpeed)
	{
		return;
	}
	const bool bRolled = bCrouchHeld || Now() - LastCrouchPressTime <= RollWindow;
	const float Effective = bRolled ? Speed * (1.0f - RollReduction) : Speed;
	const FVector Where = Hit.ImpactPoint;
	ReportNoise(HardLandingLoudness * (bRolled ? 0.5f : 1.0f), Where);
	if (bRolled)
	{
		PlaySound(RollSound);
	}
	OnHardLanding.Broadcast(Effective, bRolled);
	ACharacter* OwnerCharacter = Character.Get();
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		Bus->PublishEventWithDetails(TraversalMovesTags::Event_Traversal_HardLanding, OwnerCharacter, FGameplayTagContainer(),
			Effective, bRolled ? FName(TEXT("Roll")) : FName(TEXT("Landing")), OwnerCharacter);
	}
}

void UTraversalMovesComponent::HandleMovementModeChanged(ACharacter* InCharacter, EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	const UCharacterMovementComponent* Movement = GetMovement();
	if (!Movement)
	{
		return;
	}
	const EMovementMode Mode = Movement->MovementMode;
	// Someone else took the body (zero gravity, death, a cutscene): let go without touching it.
	const bool bHeld = State == ETraversalMoveState::Hanging || State == ETraversalMoveState::Ladder;
	if (bHeld && Mode != MOVE_Custom)
	{
		CurrentLadder.Reset();
		HangActor.Reset();
		SetState(ETraversalMoveState::None, false);
		RegrabAllowedTime = Now() + RegrabDelay;
	}
	else if ((State == ETraversalMoveState::Mantling || State == ETraversalMoveState::Vaulting)
		&& Mode != MOVE_Falling && Mode != MOVE_Walking && Mode != MOVE_NavWalking)
	{
		FinishPathMove(false);
	}
}

// ============================================================================================
// Input, gate, tick
// ============================================================================================

void UTraversalMovesComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	using namespace TraversalMovesComponentPrivate;

	if (!Tag.IsValid() || !Character.IsValid())
	{
		return;
	}

	if (Tag == MoveInputTag)
	{
		MoveInput = IsReleaseEvent(TriggerEvent) ? FVector2D::ZeroVector : Value.Get<FVector2D>();
		MoveInputFrame = GFrameCounter;
		return;
	}
	if (Tag == JumpInputTag)
	{
		if (JumpPress.IsNewPress(TriggerEvent))
		{
			HandleJumpPressed();
		}
		return;
	}
	if (Tag == CrouchInputTag)
	{
		if (IsReleaseEvent(TriggerEvent))
		{
			bCrouchHeld = false;
			return;
		}
		if (!IsPressEvent(TriggerEvent))
		{
			return;
		}
		bCrouchHeld = true;
		if (!CrouchPress.IsNewPress(TriggerEvent))
		{
			return;
		}
		LastCrouchPressTime = Now();
		if (bProne)
		{
			SetProne(false, true);
		}
		else if (State == ETraversalMoveState::Hanging)
		{
			LeaveHang(false);
		}
		else if (State == ETraversalMoveState::None)
		{
			TrySlide();
		}
		return;
	}
	if (Tag == SprintInputTag)
	{
		const bool bWasHeld = bSprintHeld;
		bSprintHeld = !IsReleaseEvent(TriggerEvent);
		if (bSprintHeld && !bWasHeld && bProne)
		{
			SetProne(false);
		}
		return;
	}
	if (Tag == ProneInputTag)
	{
		if (PronePress.IsNewPress(TriggerEvent))
		{
			SetProne(!bProne);
		}
	}
}

bool UTraversalMovesComponent::CanPerformAction(const FGameplayTag& ActionTag) const
{
	if (!ActionTag.IsValid())
	{
		return true;
	}
	if (IsClimbing() && ActionTag.MatchesAny(BlockedActionsWhileClimbing))
	{
		return false;
	}
	if (bProne && ActionTag.MatchesAny(BlockedActionsWhileProne))
	{
		return false;
	}
	return true;
}

void UTraversalMovesComponent::CancelMove()
{
	switch (State)
	{
	case ETraversalMoveState::Mantling:
	case ETraversalMoveState::Vaulting:
		FinishPathMove(false);
		if (UCharacterMovementComponent* Movement = GetMovement())
		{
			if (Movement->MovementMode == MOVE_Falling)
			{
				Movement->Velocity = FVector::ZeroVector;
			}
		}
		break;
	case ETraversalMoveState::Hanging:
		LeaveHang(false);
		break;
	case ETraversalMoveState::Ladder:
		LeaveLadder(false);
		break;
	case ETraversalMoveState::Sliding:
		StopSlide(false);
		break;
	default:
		break;
	}
}

void UTraversalMovesComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!Character.IsValid())
	{
		return;
	}
	EnsureTickOrder();

	// Filters and rule volumes also stop a running move (gravity lost on a ladder...).
	const FGameplayTag RunningMove = GetMoveTagForState(State);
	if (RunningMove.IsValid() && !IsMoveStillAllowed(RunningMove))
	{
		CancelMove();
	}
	if (bProne && !IsMoveStillAllowed(TraversalMovesTags::Move_Prone))
	{
		SetProne(false);
	}

	switch (State)
	{
	case ETraversalMoveState::Mantling:
	case ETraversalMoveState::Vaulting:
		TickPathMove(DeltaTime);
		break;
	case ETraversalMoveState::Hanging:
		TickHang(DeltaTime);
		break;
	case ETraversalMoveState::Ladder:
		TickLadder(DeltaTime);
		break;
	case ETraversalMoveState::Sliding:
		TickSlide(DeltaTime);
		break;
	default:
		TryGrabLadder();
		break;
	}

	TickProne();
	TickAir(DeltaTime);
}
