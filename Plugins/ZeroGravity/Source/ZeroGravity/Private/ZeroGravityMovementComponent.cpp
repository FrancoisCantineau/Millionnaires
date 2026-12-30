#include "ZeroGravityMovementComponent.h"

#include "ZeroGravityModule.h"
#include "ZeroGravitySubsystem.h"
#include "ZeroGravityTags.h"

#include "Components/CapsuleComponent.h"
#include "ContextComponent.h"
#include "Data/ContextStructData.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "NativeGameplayTags.h"

// Same names as the game's input tags: declaring them here too keeps the plugin independent.
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ZeroGravity_Action_Move, "Action.Move");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ZeroGravity_Action_Jump, "Action.Jump");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ZeroGravity_Action_Crouch, "Action.Crouch");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_ZeroGravity_Action_Sprint, "Action.Sprint");

namespace
{
	/** A clinging body's leap ends after this even if it hit nothing. */
	constexpr double MaxClingLeapSeconds = 3.0;

	/** Seconds between two checks of the area while nothing happens. */
	constexpr float IdleTickInterval = 0.1f;

	/** Two hard impacts closer than this count as one. */
	constexpr double ImpactCooldown = 0.4;

	bool IsHeld(ETriggerEvent TriggerEvent)
	{
		return TriggerEvent == ETriggerEvent::Started || TriggerEvent == ETriggerEvent::Triggered || TriggerEvent == ETriggerEvent::Ongoing;
	}
}

UZeroGravityMovementComponent::UZeroGravityMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	MoveInputTag = TAG_ZeroGravity_Action_Move;
	PushOffInputTag = TAG_ZeroGravity_Action_Jump;
	GrabInputTag = TAG_ZeroGravity_Action_Crouch;
	ThrustInputTag = TAG_ZeroGravity_Action_Sprint;
}

// ---- Setup ----

void UZeroGravityMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter || !OwnerCharacter->GetCharacterMovement())
	{
		UE_LOG(LogZeroGravity, Warning, TEXT("%s: Zero Gravity Movement only works on a Character."), *GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}
	Character = OwnerCharacter;
	ThrusterReserve = ThrusterCapacity;

	// Tick before the character movement (so the 3D input is in place when it moves)...
	OwnerCharacter->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
	// ...and after the controller (so the pawn's own flat move input of this frame is already there to replace).
	OwnerCharacter->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UZeroGravityMovementComponent::HandleControllerChanged);
	BindController(OwnerCharacter->GetController());

	OwnerCharacter->LandedDelegate.AddUniqueDynamic(this, &UZeroGravityMovementComponent::HandleLanded);
	if (UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent())
	{
		Capsule->OnComponentHit.AddUniqueDynamic(this, &UZeroGravityMovementComponent::HandleCapsuleHit);
	}

	SetComponentTickInterval(IdleTickInterval);
}

void UZeroGravityMovementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bDriving)
	{
		StopFloating(false);
	}
	if (ACharacter* OwnerCharacter = Character.Get())
	{
		OwnerCharacter->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UZeroGravityMovementComponent::HandleControllerChanged);
		OwnerCharacter->LandedDelegate.RemoveDynamic(this, &UZeroGravityMovementComponent::HandleLanded);
		if (UCapsuleComponent* Capsule = OwnerCharacter->GetCapsuleComponent())
		{
			Capsule->OnComponentHit.RemoveDynamic(this, &UZeroGravityMovementComponent::HandleCapsuleHit);
		}
	}
	BindController(nullptr);
	Super::EndPlay(EndPlayReason);
}

void UZeroGravityMovementComponent::BindController(AController* Controller)
{
	if (AController* Old = BoundController.Get())
	{
		PrimaryComponentTick.RemovePrerequisite(Old, Old->PrimaryActorTick);
	}
	BoundController = Controller;
	if (Controller)
	{
		PrimaryComponentTick.AddPrerequisite(Controller, Controller->PrimaryActorTick);
	}
}

void UZeroGravityMovementComponent::HandleControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	BindController(NewController);
}

UCharacterMovementComponent* UZeroGravityMovementComponent::GetMovement() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	return OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;
}

bool UZeroGravityMovementComponent::IsPlayerDriven() const
{
	const ACharacter* OwnerCharacter = Character.Get();
	return OwnerCharacter && OwnerCharacter->IsPlayerControlled();
}

bool UZeroGravityMovementComponent::IsBodyTakenByOthers() const
{
	const UCharacterMovementComponent* Movement = GetMovement();
	if (!Movement || Movement->MovementMode == MOVE_None || Movement->MovementMode == MOVE_Custom)
	{
		return true; // frozen, dead, disabled, or a custom movement of another feature
	}

	// A ladder, a duct, a quick-time challenge... pushed a context that routes the input elsewhere.
	const AActor* Owner = GetOwner();
	if (const UContextComponent* Contexts = Owner ? Owner->FindComponentByClass<UContextComponent>() : nullptr)
	{
		if (const FActiveContext* Top = Contexts->GetTopContext())
		{
			const UObject* Receiver = Top->InputReceiver.Get();
			if (Receiver && Receiver != Owner && Receiver != this)
			{
				return true;
			}
		}
	}
	return false;
}

// ---- Tick ----

void UZeroGravityMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	const UZeroGravitySubsystem* Subsystem = UZeroGravitySubsystem::Get(this);
	const float Scale = Subsystem ? Subsystem->GetGravityScaleAt(OwnerCharacter->GetActorLocation()) : 1.0f;
	const bool bNowWeightless = Scale <= ZeroGravity::WeightlessScale;

	const bool bTakenByOthers = IsBodyTakenByOthers();
	const bool bShouldFloat = bNowWeightless && Response == EZeroGravityResponse::Float && !bManuallySuspended && !bTakenByOthers;
	if (bShouldFloat)
	{
		if (!bDriving)
		{
			StartFloating();
		}
		FloatTick(DeltaTime);
	}
	else if (bDriving)
	{
		// Gravity is back: fall. Another feature took the body: leave its movement mode alone.
		StopFloating(!bTakenByOthers);
	}

	// Announced once floating started or stopped, so listeners can read IsFloating().
	SetWeightless(bNowWeightless);

	// Cling: the body keeps its weight (claws, magnetic boots) even if it leaves the floor,
	// except during a leap (PushOff), which flies straight until it hits something.
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	const double SinceLeap = Now - LastPushOffTime;
	// (The launch itself is applied by the movement component's next tick: give it a moment.)
	if (bClingLeaping && ((!Movement->IsFalling() && SinceLeap > 0.25) || !bWeightless || SinceLeap > MaxClingLeapSeconds))
	{
		bClingLeaping = false;
	}
	if (bWeightless && Response == EZeroGravityResponse::Cling && Movement->IsFalling() && !bClingLeaping)
	{
		const UWorld* World = GetWorld();
		const float WorldGravityZ = World ? World->GetGravityZ() : -980.0f;
		Movement->Velocity.Z += WorldGravityZ * (1.0f - Scale) * DeltaTime;
	}

	// Gravity came back while in the air: watch the fall for a hard landing.
	if (bAwaitingLanding)
	{
		if (Movement->IsFalling())
		{
			MaxFallSpeed = FMath::Max(MaxFallSpeed, static_cast<float>(-Movement->Velocity.Z));
		}
		else if (!bDriving)
		{
			bAwaitingLanding = false; // landed without a Landed event (already on the floor, or taken)
		}
	}

	const bool bBusy = bWeightless || bDriving || bAwaitingLanding;
	SetComponentTickInterval(bBusy ? 0.0f : IdleTickInterval);
}

void UZeroGravityMovementComponent::SetWeightless(bool bNewWeightless)
{
	if (bNewWeightless == bWeightless)
	{
		return;
	}
	bWeightless = bNewWeightless;
	OnWeightlessChanged.Broadcast(bWeightless);

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		AActor* Owner = GetOwner();
		const FName ResponseName = Response == EZeroGravityResponse::Cling ? FName(TEXT("Cling")) : FName(TEXT("Float"));
		Bus->PublishEventWithDetails(
			bWeightless ? ZeroGravityTags::Event_Gravity_Body_Weightless : ZeroGravityTags::Event_Gravity_Body_Grounded,
			Owner, FGameplayTagContainer(), 0.0f, ResponseName, Owner);
	}
}

void UZeroGravityMovementComponent::StartFloating()
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	Saved.MaxFlySpeed = Movement->MaxFlySpeed;
	Saved.MaxAcceleration = Movement->MaxAcceleration;
	Saved.BrakingDecelerationFlying = Movement->BrakingDecelerationFlying;
	Saved.BrakingFriction = Movement->BrakingFriction;
	Saved.bUseSeparateBrakingFriction = Movement->bUseSeparateBrakingFriction;

	if (OwnerCharacter->IsCrouched())
	{
		OwnerCharacter->UnCrouch();
	}

	const bool bWasOnGround = Movement->IsMovingOnGround();
	Movement->SetMovementMode(MOVE_Flying);

	// No friction, no braking: what moves keeps moving. AI bodies get a little braking so their
	// path following does not overshoot every corner.
	const bool bPlayer = IsPlayerDriven();
	Movement->MaxFlySpeed = MaxSpeed;
	Movement->bUseSeparateBrakingFriction = true;
	Movement->BrakingFriction = 0.0f;
	Movement->BrakingDecelerationFlying = bPlayer ? 0.0f : AIBrakingDeceleration;
	Movement->MaxAcceleration = bPlayer ? FreeAcceleration : AIAcceleration;

	if (bWasOnGround)
	{
		Movement->Velocity.Z += LiftOffSpeed;
	}

	bDriving = true;
	bAwaitingLanding = false;
	bHasPendingBounce = false;
	MoveInput = FVector2D::ZeroVector;
}

void UZeroGravityMovementComponent::StopFloating(bool bLetFall)
{
	UCharacterMovementComponent* Movement = GetMovement();
	bDriving = false;
	bTouchingSurface = false;
	bHasPendingBounce = false;
	if (!Movement)
	{
		return;
	}

	Movement->MaxFlySpeed = Saved.MaxFlySpeed;
	Movement->MaxAcceleration = Saved.MaxAcceleration;
	Movement->BrakingDecelerationFlying = Saved.BrakingDecelerationFlying;
	Movement->BrakingFriction = Saved.BrakingFriction;
	Movement->bUseSeparateBrakingFriction = Saved.bUseSeparateBrakingFriction;

	if (bLetFall && Movement->MovementMode == MOVE_Flying)
	{
		Movement->SetMovementMode(MOVE_Falling);
		bAwaitingLanding = true;
		MaxFallSpeed = FMath::Max(0.0f, static_cast<float>(-Movement->Velocity.Z));
	}
}

void UZeroGravityMovementComponent::FloatTick(float DeltaTime)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	if (!OwnerCharacter || !Movement)
	{
		return;
	}

	// Something put the body back on its feet (a revive, a script): float again.
	if (Movement->MovementMode != MOVE_Flying)
	{
		Movement->SetMovementMode(MOVE_Flying);
	}

	if (bHasPendingBounce)
	{
		Movement->Velocity = PendingBounceVelocity;
		bHasPendingBounce = false;
	}

	UpdateSurface();

	if (!IsPlayerDriven())
	{
		return; // AI: its path following steers, with the low acceleration set in StartFloating
	}

	// The pawn added its own flat move input this frame (walking): replace it with a 3D one.
	OwnerCharacter->ConsumeMovementInputVector();

	const FVector2D Input = (GFrameCounter - MoveInputFrame <= 1) ? MoveInput : FVector2D::ZeroVector;
	const FRotationMatrix View(OwnerCharacter->GetControlRotation());
	FVector Wish = View.GetUnitAxis(EAxis::X) * Input.Y + View.GetUnitAxis(EAxis::Y) * Input.X;
	Wish = Wish.GetClampedToMaxSize(1.0f);

	float Acceleration = FreeAcceleration;
	const bool bThrusting = bHasThrusters && bThrustHeld && ThrusterReserve > 0.0f;

	if (bTouchingSurface)
	{
		Acceleration = SurfaceAcceleration;
		ThrusterReserve = FMath::Min(ThrusterCapacity, ThrusterReserve + ThrusterRefillRate * DeltaTime);
	}
	else if (bThrusting && !Wish.IsNearlyZero())
	{
		Acceleration = FMath::Max(Acceleration, ThrusterAcceleration);
		ThrusterReserve -= DeltaTime;
	}

	auto Brake = [Movement, DeltaTime](float Deceleration)
	{
		const float Speed = static_cast<float>(Movement->Velocity.Size());
		if (Speed > KINDA_SMALL_NUMBER)
		{
			Movement->Velocity *= FMath::Max(0.0f, Speed - Deceleration * DeltaTime) / Speed;
		}
	};

	// Sprint with no direction: the jets stabilise.
	if (bThrusting && Wish.IsNearlyZero() && !bTouchingSurface && !Movement->Velocity.IsNearlyZero(1.0f))
	{
		Brake(ThrusterAcceleration);
		ThrusterReserve -= DeltaTime;
	}

	// Grab: brake hard against the surface and hold on.
	if (bGrabHeld && bTouchingSurface)
	{
		Brake(GrabBrakeDeceleration);
		Wish = FVector::ZeroVector;
	}

	ThrusterReserve = FMath::Max(0.0f, ThrusterReserve);
	Movement->MaxAcceleration = Acceleration;
	if (!Wish.IsNearlyZero())
	{
		OwnerCharacter->AddMovementInput(Wish, 1.0f, true);
	}
}

void UZeroGravityMovementComponent::UpdateSurface()
{
	bTouchingSurface = false;

	ACharacter* OwnerCharacter = Character.Get();
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = OwnerCharacter ? OwnerCharacter->GetCapsuleComponent() : nullptr;
	if (!World || !Capsule)
	{
		return;
	}

	const FVector Center = Capsule->GetComponentLocation();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector Look = OwnerCharacter->GetControlRotation().Vector();

	struct FProbe { FVector Direction; float Length; };
	const FProbe Probes[] =
	{
		{ FVector::UpVector, HalfHeight + SurfaceReach },
		{ -FVector::UpVector, HalfHeight + SurfaceReach },
		{ FVector::ForwardVector, Radius + SurfaceReach },
		{ -FVector::ForwardVector, Radius + SurfaceReach },
		{ FVector::RightVector, Radius + SurfaceReach },
		{ -FVector::RightVector, Radius + SurfaceReach },
		{ Look, FMath::Max(Radius, HalfHeight) + SurfaceReach },
	};

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ZeroGravitySurface), false, OwnerCharacter);
	FCollisionResponseParams ResponseParams;
	Capsule->InitSweepCollisionParams(Params, ResponseParams);
	const ECollisionChannel Channel = Capsule->GetCollisionObjectType();

	float BestDistance = TNumericLimits<float>::Max();
	for (const FProbe& Probe : Probes)
	{
		FHitResult Hit;
		if (!World->LineTraceSingleByChannel(Hit, Center, Center + Probe.Direction * Probe.Length, Channel, Params, ResponseParams))
		{
			continue;
		}
		// Other bodies and drifting objects are no handhold.
		const UPrimitiveComponent* HitComponent = Hit.GetComponent();
		if (Cast<APawn>(Hit.GetActor()) || (HitComponent && HitComponent->IsSimulatingPhysics()))
		{
			continue;
		}
		if (Hit.Distance < BestDistance)
		{
			BestDistance = Hit.Distance;
			SurfaceNormal = Hit.ImpactNormal;
			bTouchingSurface = true;
		}
	}
}

// ---- Actions ----

void UZeroGravityMovementComponent::TryPushOff()
{
	ACharacter* OwnerCharacter = Character.Get();
	const UWorld* World = GetWorld();
	if (!bDriving || !OwnerCharacter || !World)
	{
		return;
	}

	UpdateSurface();
	if (!bTouchingSurface || World->GetTimeSeconds() - LastPushOffTime < PushOffCooldown)
	{
		return;
	}

	// Toward where you look; facing the surface, you push away from it (mirror of the look).
	const FVector Look = OwnerCharacter->GetControlRotation().Vector();
	const float Facing = static_cast<float>(FVector::DotProduct(Look, SurfaceNormal));
	FVector Direction = Look;
	if (Facing < -0.1f)
	{
		Direction = (Look - 2.0f * Facing * SurfaceNormal).GetSafeNormal();
	}
	PushOff(Direction, PushOffSpeed);
}

void UZeroGravityMovementComponent::PushOff(FVector Direction, float Speed)
{
	ACharacter* OwnerCharacter = Character.Get();
	UCharacterMovementComponent* Movement = GetMovement();
	const FVector Dir = Direction.GetSafeNormal();
	if (!OwnerCharacter || !Movement || Dir.IsNearlyZero())
	{
		return;
	}

	if (bDriving)
	{
		Movement->Velocity = Dir * Speed;
		bHasPendingBounce = false;
	}
	else
	{
		OwnerCharacter->LaunchCharacter(Dir * Speed, true, true);
		bClingLeaping = bWeightless && Response == EZeroGravityResponse::Cling;
	}

	if (const UWorld* World = GetWorld())
	{
		LastPushOffTime = World->GetTimeSeconds();
	}
}

bool UZeroGravityMovementComponent::AddFloatingVelocity(FVector Delta)
{
	UCharacterMovementComponent* Movement = GetMovement();
	if (!bDriving || !Movement)
	{
		return false;
	}
	Movement->Velocity += Delta;
	if (bHasPendingBounce)
	{
		PendingBounceVelocity += Delta;
	}
	return true;
}

float UZeroGravityMovementComponent::GetThrusterPercent() const
{
	return ThrusterCapacity > 0.0f ? FMath::Clamp(ThrusterReserve / ThrusterCapacity, 0.0f, 1.0f) : 0.0f;
}

// ---- Input ----

void UZeroGravityMovementComponent::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	if (!Tag.IsValid())
	{
		return;
	}

	if (Tag == MoveInputTag)
	{
		MoveInput = IsHeld(TriggerEvent) ? Value.Get<FVector2D>() : FVector2D::ZeroVector;
		MoveInputFrame = GFrameCounter;
	}
	else if (Tag == PushOffInputTag)
	{
		if (PushOffPress.IsNewPress(TriggerEvent))
		{
			TryPushOff();
		}
	}
	else if (Tag == GrabInputTag)
	{
		bGrabHeld = IsHeld(TriggerEvent);
	}
	else if (Tag == ThrustInputTag)
	{
		bThrustHeld = IsHeld(TriggerEvent);
	}
}

// ---- Impacts ----

void UZeroGravityMovementComponent::HandleCapsuleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bClingLeaping)
	{
		bClingLeaping = false; // the leap ends on the first thing it hits: weight again
	}

	const UCharacterMovementComponent* Movement = GetMovement();
	if (!bDriving || !Movement)
	{
		return;
	}

	const FVector Velocity = Movement->Velocity;
	const FVector Normal = Hit.Normal;
	const float IntoSpeed = static_cast<float>(-FVector::DotProduct(Velocity, Normal));
	if (IntoSpeed <= BounceMinSpeed)
	{
		return; // slides along
	}

	if (IntoSpeed >= HardImpactSpeed)
	{
		ReportImpact(IntoSpeed);
	}

	// The movement component recomputes its velocity from the move at the end of its tick:
	// the bounce is applied at our next tick.
	PendingBounceVelocity = Velocity + (1.0f + BounceRestitution) * IntoSpeed * Normal;
	bHasPendingBounce = true;
}

void UZeroGravityMovementComponent::HandleLanded(const FHitResult& Hit)
{
	if (!bAwaitingLanding)
	{
		return;
	}
	bAwaitingLanding = false;

	const UCharacterMovementComponent* Movement = GetMovement();
	const float LandingSpeed = FMath::Max(MaxFallSpeed, Movement ? static_cast<float>(-Movement->Velocity.Z) : 0.0f);
	MaxFallSpeed = 0.0f;
	if (LandingSpeed >= HardImpactSpeed)
	{
		ReportImpact(LandingSpeed);
	}
}

void UZeroGravityMovementComponent::ReportImpact(float Speed)
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	if (Now - LastImpactTime < ImpactCooldown)
	{
		return;
	}
	LastImpactTime = Now;

	OnImpact.Broadcast(Speed);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		AActor* Owner = GetOwner();
		Bus->PublishEventWithDetails(ZeroGravityTags::Event_Gravity_Impact, Owner, FGameplayTagContainer(), Speed, NAME_None, Owner);
	}
}
