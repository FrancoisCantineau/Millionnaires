#include "RemoteAbilities.h"

#include "InteractionInterface.h"
#include "RemoteAccessComponent.h"
#include "RemoteOperableComponent.h"
#include "RemoteOperationEvents.h"
#include "RemoteOperationSubsystem.h"
#include "RemoteOperationTags.h"
#include "RemoteOperatorComponent.h"

#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Perception/AISense_Hearing.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RemoteOperation"

namespace RemoteAbilityUtils
{
	/** Sphere sweep along the view, ignoring the machine. */
	static bool SweepView(const URemoteAbility* Ability, const FVector& Start, const FVector& Direction, float Reach, float Radius, FHitResult& OutHit)
	{
		UWorld* World = Ability->GetWorld();
		if (!World)
		{
			return false;
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RemoteAbility), false, Ability->GetMachinePawn());
		return World->SweepSingleByChannel(OutHit, Start, Start + Direction * Reach, FQuat::Identity, ECC_Visibility,
			FCollisionShape::MakeSphere(Radius), Params);
	}
}

// ---------------------------------------------------------------------------------------------
// Use
// ---------------------------------------------------------------------------------------------

URemoteAbility_Use::URemoteAbility_Use()
{
	Key = EKeys::LeftMouseButton;
	GamepadKey = EKeys::Gamepad_RightTrigger;
	Cooldown = 0.4f;
}

FText URemoteAbility_Use::GetDefaultLabel() const
{
	return GameText::Get(TEXT("RemoteOperation.Ability.Use"), LOCTEXT("Ability.Use", "Use"));
}

UObject* URemoteAbility_Use::FindTarget(FText& OutLabel) const
{
	FVector Location;
	FRotator Rotation;
	GetViewPoint(Location, Rotation);

	FHitResult Hit;
	if (!RemoteAbilityUtils::SweepView(this, Location, Rotation.Vector(), Reach, 6.0f, Hit))
	{
		return nullptr;
	}
	AActor* Actor = Hit.GetActor();
	if (!Actor)
	{
		return nullptr;
	}

	if (URemoteAccessComponent* Access = Actor->FindComponentByClass<URemoteAccessComponent>())
	{
		if (Access->bEnabled)
		{
			OutLabel = Access->GetLabel();
			return Access;
		}
		return nullptr;
	}

	if (!bAnyInteractable)
	{
		return nullptr;
	}

	UObject* Interactable = nullptr;
	UPrimitiveComponent* HitComponent = Hit.GetComponent();
	if (HitComponent && HitComponent->Implements<UInteractionInterface>())
	{
		Interactable = HitComponent;
	}
	else if (Actor->Implements<UInteractionInterface>())
	{
		Interactable = Actor;
	}
	else
	{
		const TArray<UActorComponent*> Components = Actor->GetComponentsByInterface(UInteractionInterface::StaticClass());
		Interactable = Components.Num() > 0 ? Components[0] : nullptr;
	}
	if (Interactable)
	{
		OutLabel = IInteractionInterface::Execute_GetInteractionDisplayName(Interactable);
	}
	return Interactable;
}

void URemoteAbility_Use::OnTick(float DeltaTime)
{
	FText Label;
	UObject* Target = FindTarget(Label);
	Focus = Target;
	FocusLabel = Target ? Label : FText::GetEmpty();
}

FText URemoteAbility_Use::GetStatusText() const
{
	return Focus.IsValid() ? FocusLabel : FText::GetEmpty();
}

void URemoteAbility_Use::OnPressed()
{
	FText Label;
	UObject* Target = FindTarget(Label);
	APawn* Pawn = GetMachinePawn();
	if (!Target || !Pawn)
	{
		bCommitThisPress = false;
		return;
	}

	AActor* TargetActor = nullptr;
	if (URemoteAccessComponent* Access = Cast<URemoteAccessComponent>(Target))
	{
		Access->Use(Pawn);
		TargetActor = Access->GetOwner();
	}
	else
	{
		IInteractionInterface::Execute_Interact(Target, Pawn);
		const UActorComponent* AsComponent = Cast<UActorComponent>(Target);
		TargetActor = AsComponent ? AsComponent->GetOwner() : Cast<AActor>(Target);
	}
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_Used, Pawn, TargetActor,
		TargetActor ? TargetActor->GetActorLocation() : Pawn->GetActorLocation());
}

// ---------------------------------------------------------------------------------------------
// Grab
// ---------------------------------------------------------------------------------------------

URemoteAbility_Grab::URemoteAbility_Grab()
{
	Key = EKeys::RightMouseButton;
	GamepadKey = EKeys::Gamepad_LeftTrigger;
	Cooldown = 0.3f;
}

FText URemoteAbility_Grab::GetDefaultLabel() const
{
	return Held.IsValid()
		? GameText::Get(TEXT("RemoteOperation.Ability.Drop"), LOCTEXT("Ability.Drop", "Drop"))
		: GameText::Get(TEXT("RemoteOperation.Ability.Grab"), LOCTEXT("Ability.Grab", "Grab"));
}

FText URemoteAbility_Grab::GetStatusText() const
{
	if (const AActor* Actor = Held.Get())
	{
		return FText::Format(GameText::Get(TEXT("RemoteOperation.Grab.Holding"), LOCTEXT("Grab.Holding", "Holding {0}")),
			FText::FromString(Actor->GetActorNameOrLabel()));
	}
	return FText::GetEmpty();
}

AActor* URemoteAbility_Grab::FindGrabbable() const
{
	FVector Location;
	FRotator Rotation;
	GetViewPoint(Location, Rotation);

	FHitResult Hit;
	if (!RemoteAbilityUtils::SweepView(this, Location, Rotation.Vector(), Reach, 10.0f, Hit))
	{
		return nullptr;
	}
	AActor* Actor = Hit.GetActor();
	if (!Actor || Actor->IsA<APawn>())
	{
		return nullptr;
	}
	if (!GrabbableTag.IsNone() && Actor->ActorHasTag(GrabbableTag))
	{
		return Actor;
	}
	const UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Actor->GetRootComponent());
	if (Root && Root->IsSimulatingPhysics() && Root->GetMass() <= MaxMass)
	{
		return Actor;
	}
	return nullptr;
}

void URemoteAbility_Grab::OnPressed()
{
	if (Held.IsValid())
	{
		Drop();
		return;
	}

	APawn* Pawn = GetMachinePawn();
	AActor* Target = FindGrabbable();
	if (!Pawn || !Target)
	{
		bCommitThisPress = false;
		return;
	}

	UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Target->GetRootComponent());
	if (Root)
	{
		bHeldWasSimulating = Root->IsSimulatingPhysics();
		HeldCollision = Root->GetCollisionEnabled();
		Root->SetSimulatePhysics(false);
		// Carried objects never block the machine's own movement.
		Root->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Target->AttachToComponent(Pawn->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	Target->SetActorRelativeLocation(HoldOffset);
	Held = Target;
	HeldPrimitive = Root;
}

void URemoteAbility_Grab::Drop()
{
	AActor* Actor = Held.Get();
	Held.Reset();
	if (!Actor)
	{
		return;
	}
	Actor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	if (UPrimitiveComponent* Root = HeldPrimitive.Get())
	{
		Root->SetCollisionEnabled(HeldCollision);
		Root->SetSimulatePhysics(bHeldWasSimulating);
	}
	HeldPrimitive.Reset();
}

void URemoteAbility_Grab::OnShutdown()
{
	// A machine that loses its driver opens its claws: what it held falls where it is.
	Drop();
}

// ---------------------------------------------------------------------------------------------
// Lamp
// ---------------------------------------------------------------------------------------------

URemoteAbility_Lamp::URemoteAbility_Lamp()
{
	Key = EKeys::F;
	GamepadKey = EKeys::Gamepad_DPad_Up;
}

FText URemoteAbility_Lamp::GetDefaultLabel() const
{
	return GameText::Get(TEXT("RemoteOperation.Ability.Lamp"), LOCTEXT("Ability.Lamp", "Lamp"));
}

void URemoteAbility_Lamp::SetLampOn(bool bInOn)
{
	bOn = bInOn;
	const APawn* Pawn = GetMachinePawn();
	if (!Pawn)
	{
		return;
	}
	TInlineComponentArray<ULightComponent*> Lights(Pawn);
	for (ULightComponent* Light : Lights)
	{
		if (Light && (LightComponentTag.IsNone() || Light->ComponentHasTag(LightComponentTag)))
		{
			Light->SetVisibility(bOn);
		}
	}
}

void URemoteAbility_Lamp::OnPressed()
{
	SetLampOn(!bOn);
}

void URemoteAbility_Lamp::OnShutdown()
{
	const URemoteOperableComponent* M = GetMachine();
	const bool bDead = M && (M->GetBattery() <= 0.0f || M->GetState() == ERemoteMachineState::Destroyed);
	if (bOn && (!bStaysOnWhenUnlinked || bDead))
	{
		SetLampOn(false);
	}
}

// ---------------------------------------------------------------------------------------------
// Scan
// ---------------------------------------------------------------------------------------------

URemoteAbility_Scan::URemoteAbility_Scan()
{
	Key = EKeys::R;
	GamepadKey = EKeys::Gamepad_FaceButton_Left;
	Cooldown = 5.0f;
	BatteryCost = 4.0f;
	bScreenViewOnly = true;
}

FText URemoteAbility_Scan::GetDefaultLabel() const
{
	return GameText::Get(TEXT("RemoteOperation.Ability.Scan"), LOCTEXT("Ability.Scan", "Scan"));
}

FText URemoteAbility_Scan::GetStatusText() const
{
	const UWorld* World = GetWorld();
	if (!World || LastFound < 0 || World->GetTimeSeconds() - LastScanTime > 3.0)
	{
		return FText::GetEmpty();
	}
	return LastFound == 0
		? GameText::Get(TEXT("RemoteOperation.Scan.Nothing"), LOCTEXT("Scan.Nothing", "No contact"))
		: FText::Format(GameText::Get(TEXT("RemoteOperation.Scan.Found"), LOCTEXT("Scan.Found", "{0} contact(s)")), FText::AsNumber(LastFound));
}

void URemoteAbility_Scan::OnPressed()
{
	UWorld* World = GetWorld();
	APawn* Pawn = GetMachinePawn();
	URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this);
	if (!World || !Pawn || !Subsystem)
	{
		bCommitThisPress = false;
		return;
	}

	FVector Location;
	FRotator Rotation;
	GetViewPoint(Location, Rotation);
	const FVector Forward = Rotation.Vector();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(HalfAngle));

	const URemoteOperableComponent* M = GetMachine();
	const AActor* Body = (M && M->GetOperator()) ? M->GetOperator()->GetOwner() : nullptr;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(RemoteScan), false, Pawn);
	int32 Found = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor == Pawn || Actor == Body)
		{
			continue;
		}
		const APawn* AsPawn = Cast<APawn>(Actor);
		const bool bScannable = !ScannableTag.IsNone() && Actor->ActorHasTag(ScannableTag);
		if ((!AsPawn || AsPawn->IsPlayerControlled()) && !bScannable)
		{
			continue;
		}
		// Other remote machines are not contacts.
		if (Actor->FindComponentByClass<URemoteOperableComponent>())
		{
			continue;
		}

		const FVector Target = Actor->GetActorLocation();
		const FVector ToTarget = Target - Location;
		const float Distance = ToTarget.Size();
		if (Distance > Range || Distance < KINDA_SMALL_NUMBER || FVector::DotProduct(ToTarget / Distance, Forward) < CosHalf)
		{
			continue;
		}
		FHitResult Hit;
		if (World->LineTraceSingleByChannel(Hit, Location, Target, ECC_Visibility, Params) && Hit.GetActor() != Actor)
		{
			continue;
		}

		Subsystem->AddMark(Actor, MarkDuration, AsPawn != nullptr);
		RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_Marked, Pawn, Actor, Target);
		++Found;
	}

	LastFound = Found;
	LastScanTime = World->GetTimeSeconds();
	if (ScanSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ScanSound, Pawn->GetActorLocation());
	}
}

// ---------------------------------------------------------------------------------------------
// Lure
// ---------------------------------------------------------------------------------------------

URemoteAbility_Lure::URemoteAbility_Lure()
{
	Key = EKeys::G;
	GamepadKey = EKeys::Gamepad_DPad_Down;
	Cooldown = 4.0f;
	BatteryCost = 2.0f;
}

FText URemoteAbility_Lure::GetDefaultLabel() const
{
	return GameText::Get(TEXT("RemoteOperation.Ability.Lure"), LOCTEXT("Ability.Lure", "Lure"));
}

void URemoteAbility_Lure::OnPressed()
{
	APawn* Pawn = GetMachinePawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		bCommitThisPress = false;
		return;
	}
	const FVector Location = Pawn->GetActorLocation();
	UAISense_Hearing::ReportNoiseEvent(World, Location, Loudness, Pawn, MaxRange, NoiseTag);
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, Location);
	}
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_Noise, Pawn, Pawn, Location, Loudness, NoiseTag);
}

// ---------------------------------------------------------------------------------------------
// Hop
// ---------------------------------------------------------------------------------------------

URemoteAbility_Hop::URemoteAbility_Hop()
{
	Key = EKeys::SpaceBar;
	GamepadKey = EKeys::Gamepad_FaceButton_Bottom;
	Cooldown = 0.5f;
}

FText URemoteAbility_Hop::GetDefaultLabel() const
{
	return GameText::Get(TEXT("RemoteOperation.Ability.Hop"), LOCTEXT("Ability.Hop", "Hop"));
}

void URemoteAbility_Hop::OnPressed()
{
	URemoteOperableComponent* M = GetMachine();
	if (!M)
	{
		bCommitThisPress = false;
		return;
	}
	M->DriveJump();
}

#undef LOCTEXT_NAMESPACE
