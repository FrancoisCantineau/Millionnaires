#include "RemoteOperableComponent.h"

#include "RemoteAbility.h"
#include "RemoteMachineInterface.h"
#include "RemoteOperationEvents.h"
#include "RemoteOperationModule.h"
#include "RemoteOperationSubsystem.h"
#include "RemoteOperationTags.h"
#include "RemoteOperatorComponent.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "InventoryTypes.h"
#include "ItemDefinition.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RemoteOperation"

namespace
{
	const FName BrainPauseReason(TEXT("RemoteOperation"));
}

URemoteOperableComponent::URemoteOperableComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.0f;
	Kind = FGameplayTag();
}

void URemoteOperableComponent::BeginPlay()
{
	Super::BeginPlay();

	Integrity = MaxIntegrity;
	Battery = FMath::Clamp(StartBattery, 0.0f, 1.0f);
	if (AActor* Owner = GetOwner())
	{
		DockTransform = Owner->GetActorTransform();
		Owner->OnTakeAnyDamage.AddDynamic(this, &URemoteOperableComponent::HandleTakeAnyDamage);
	}
	for (URemoteAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->Initialize(this);
		}
	}
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->RegisterMachine(this);
	}
	SetPowered(false);
}

void URemoteOperableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (URemoteOperatorComponent* Op = Operator.Get())
	{
		Op->Unplug(ERemoteUnlinkReason::Forced);
	}
	StopFeed();
	if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
	{
		Subsystem->UnregisterMachine(this);
	}
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------------------------
// Identity and state
// ---------------------------------------------------------------------------------------------

FName URemoteOperableComponent::GetMachineId() const
{
	if (!MachineId.IsNone())
	{
		return MachineId;
	}
	const AActor* Owner = GetOwner();
	return Owner ? Owner->GetFName() : NAME_None;
}

FText URemoteOperableComponent::GetMachineName() const
{
	if (!DisplayName.IsEmpty())
	{
		return DisplayName;
	}
	const AActor* Owner = GetOwner();
	return Owner ? FText::FromString(Owner->GetActorNameOrLabel()) : FText::GetEmpty();
}

APawn* URemoteOperableComponent::GetPawn() const
{
	return Cast<APawn>(GetOwner());
}

bool URemoteOperableComponent::IsDocked() const
{
	const AActor* Owner = GetOwner();
	return Owner && FVector::DistSquared(Owner->GetActorLocation(), DockTransform.GetLocation()) <= FMath::Square(DockRadius);
}

bool URemoteOperableComponent::IsAvailable() const
{
	return State == ERemoteMachineState::Idle && GetBattery() > 0.0f && GetPawn() != nullptr;
}

void URemoteOperableComponent::SetState(ERemoteMachineState NewState)
{
	if (NewState == State)
	{
		return;
	}
	const ERemoteMachineState Old = State;
	State = NewState;
	UE_LOG(LogRemoteOperation, Log, TEXT("%s: %s -> %s"), *GetMachineId().ToString(),
		*UEnum::GetValueAsString(Old), *UEnum::GetValueAsString(NewState));
	OnStateChanged.Broadcast(NewState, Old);
}

void URemoteOperableComponent::SetPowered(bool bPowered)
{
	AActor* Owner = GetOwner();
	if (Owner && Owner->Implements<URemoteMachineInterface>())
	{
		IRemoteMachineInterface::Execute_RemotePowerChanged(Owner, bPowered, State == ERemoteMachineState::Destroyed);
	}
}

void URemoteOperableComponent::SetBattery(float Value01)
{
	Battery = FMath::Clamp(Value01, 0.0f, 1.0f);
}

float URemoteOperableComponent::GetDrainRate() const
{
	float Rate = 1.0f;
	for (const URemoteAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Rate += Ability->GetExtraDrain();
		}
	}
	return Rate;
}

void URemoteOperableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (State == ERemoteMachineState::Linked)
	{
		for (URemoteAbility* Ability : Abilities)
		{
			if (Ability)
			{
				Ability->Tick(DeltaTime);
			}
		}
		if (BatterySeconds > 0.0f)
		{
			Battery = FMath::Max(0.0f, Battery - GetDrainRate() * DeltaTime / BatterySeconds);
			if (Battery <= 0.0f)
			{
				if (URemoteOperatorComponent* Op = Operator.Get())
				{
					Op->Unplug(ERemoteUnlinkReason::BatteryEmpty);
				}
				else
				{
					NotifyUnlinked(ERemoteUnlinkReason::BatteryEmpty);
				}
			}
		}
		return;
	}

	// Resting on its dock: charging.
	if (State != ERemoteMachineState::Destroyed && BatterySeconds > 0.0f && Battery < 1.0f && DockChargeRate > 0.0f && IsDocked())
	{
		Battery = FMath::Min(1.0f, Battery + DockChargeRate * DeltaTime / BatterySeconds);
		if (State == ERemoteMachineState::Lost && Battery > 0.0f)
		{
			SetState(ERemoteMachineState::Idle);
		}
	}
}

// ---------------------------------------------------------------------------------------------
// Link
// ---------------------------------------------------------------------------------------------

void URemoteOperableComponent::NotifyLinked(URemoteOperatorComponent* InOperator)
{
	APawn* Pawn = GetPawn();
	if (!Pawn)
	{
		return;
	}
	Operator = InOperator;
	SetState(ERemoteMachineState::Linked);

	// Movement components want a controller; an AI one is paused while we drive.
	if (!Pawn->GetController())
	{
		Pawn->SpawnDefaultController();
	}
	if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
	{
		AI->StopMovement();
		if (UBrainComponent* Brain = AI->GetBrainComponent())
		{
			Brain->PauseLogic(BrainPauseReason.ToString());
		}
	}

	SetPowered(true);
	StartFeed();
}

void URemoteOperableComponent::NotifyUnlinked(ERemoteUnlinkReason Reason)
{
	for (URemoteAbility* Ability : Abilities)
	{
		if (Ability)
		{
			Ability->Shutdown();
		}
	}
	StopFeed();
	Operator.Reset();
	Signal = 0.0f;

	if (APawn* Pawn = GetPawn())
	{
		if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
		{
			Movement->StopActiveMovement();
		}
		if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
		{
			if (UBrainComponent* Brain = AI->GetBrainComponent())
			{
				Brain->ResumeLogic(BrainPauseReason.ToString());
			}
		}
	}

	AActor* Owner = GetOwner();
	const FVector Location = Owner ? Owner->GetActorLocation() : FVector::ZeroVector;
	switch (Reason)
	{
	case ERemoteUnlinkReason::MachineDestroyed:
		SetState(ERemoteMachineState::Destroyed);
		break;
	case ERemoteUnlinkReason::BatteryEmpty:
		SetState(IsDocked() ? ERemoteMachineState::Idle : ERemoteMachineState::Lost);
		if (State == ERemoteMachineState::Lost)
		{
			RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_MachineLost, Owner, nullptr, Location);
		}
		break;
	default:
		SetState(ERemoteMachineState::Idle);
		break;
	}
	SetPowered(false);
}

// ---------------------------------------------------------------------------------------------
// Driving
// ---------------------------------------------------------------------------------------------

namespace
{
	void TurnPawn(APawn* Pawn, float Degrees)
	{
		if (FMath::IsNearlyZero(Degrees))
		{
			return;
		}
		AController* Controller = Pawn->GetController();
		if (Controller && Pawn->bUseControllerRotationYaw)
		{
			FRotator Rotation = Controller->GetControlRotation();
			Rotation.Yaw += Degrees;
			Controller->SetControlRotation(Rotation);
		}
		else
		{
			Pawn->AddActorWorldRotation(FRotator(0.0f, Degrees, 0.0f));
		}
	}
}

void URemoteOperableComponent::DriveMove(FVector2D Input, bool bDirectView, float DeltaTime)
{
	APawn* Pawn = GetPawn();
	if (!Pawn || State != ERemoteMachineState::Linked)
	{
		return;
	}
	if (BatterySeconds > 0.0f && Battery < LowBattery)
	{
		Input *= LowBatterySpeed;
	}
	const bool bSteer = bDirectView && bSteerInDirectView;
	if (Pawn->Implements<URemoteMachineInterface>() && IRemoteMachineInterface::Execute_RemoteMove(Pawn, Input, bSteer, DeltaTime))
	{
		return;
	}

	// Generic: forward / right of the pawn on the horizontal plane.
	const FRotator Yaw(0.0f, Pawn->GetActorRotation().Yaw, 0.0f);
	const FVector Forward = Yaw.RotateVector(FVector::ForwardVector);
	const FVector Right = Yaw.RotateVector(FVector::RightVector);
	if (bSteer)
	{
		TurnPawn(Pawn, Input.X * SteerRate * DeltaTime);
		Pawn->AddMovementInput(Forward, Input.Y);
	}
	else
	{
		Pawn->AddMovementInput(Forward, Input.Y);
		Pawn->AddMovementInput(Right, Input.X);
	}
}

void URemoteOperableComponent::DriveLook(FVector2D DegreesInput)
{
	APawn* Pawn = GetPawn();
	if (!Pawn || State != ERemoteMachineState::Linked)
	{
		return;
	}
	if (Pawn->Implements<URemoteMachineInterface>() && IRemoteMachineInterface::Execute_RemoteLook(Pawn, DegreesInput))
	{
		return;
	}
	TurnPawn(Pawn, DegreesInput.X);
	CameraPitch = FMath::Clamp(CameraPitch + DegreesInput.Y, CameraPitchRange.X, CameraPitchRange.Y);
	if (UCameraComponent* Camera = FindFeedCamera())
	{
		const FRotator Relative = Camera->GetRelativeRotation();
		Camera->SetRelativeRotation(FRotator(CameraPitch, Relative.Yaw, Relative.Roll));
	}
}

void URemoteOperableComponent::DriveJump()
{
	APawn* Pawn = GetPawn();
	if (!Pawn || State != ERemoteMachineState::Linked)
	{
		return;
	}
	if (Pawn->Implements<URemoteMachineInterface>())
	{
		IRemoteMachineInterface::Execute_RemoteJump(Pawn);
	}
	else if (ACharacter* Character = Cast<ACharacter>(Pawn))
	{
		Character->Jump();
	}
}

void URemoteOperableComponent::PressAbility(int32 Index)
{
	if (State != ERemoteMachineState::Linked || !Abilities.IsValidIndex(Index) || !Abilities[Index])
	{
		return;
	}
	const URemoteOperatorComponent* Op = Operator.Get();
	if (Abilities[Index]->bScreenViewOnly && Op && Op->GetView() != ERemoteView::Screen)
	{
		return;
	}
	Abilities[Index]->Press();
}

void URemoteOperableComponent::ReleaseAbility(int32 Index)
{
	if (Abilities.IsValidIndex(Index) && Abilities[Index])
	{
		Abilities[Index]->Release();
	}
}

// ---------------------------------------------------------------------------------------------
// Camera feed
// ---------------------------------------------------------------------------------------------

UCameraComponent* URemoteOperableComponent::FindFeedCamera() const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return nullptr;
	}
	TInlineComponentArray<UCameraComponent*> Cameras(Owner);
	for (UCameraComponent* Camera : Cameras)
	{
		if (!FeedCameraTag.IsNone() && Camera->ComponentHasTag(FeedCameraTag))
		{
			return Camera;
		}
	}
	return Cameras.Num() > 0 ? Cameras[0] : nullptr;
}

void URemoteOperableComponent::GetViewPoint(FVector& OutLocation, FRotator& OutRotation, float& OutFOV) const
{
	OutFOV = 90.0f;
	if (const UCameraComponent* Camera = FindFeedCamera())
	{
		OutLocation = Camera->GetComponentLocation();
		OutRotation = Camera->GetComponentRotation();
		OutFOV = Camera->FieldOfView;
		return;
	}
	if (const AActor* Owner = GetOwner())
	{
		Owner->GetActorEyesViewPoint(OutLocation, OutRotation);
		return;
	}
	OutLocation = FVector::ZeroVector;
	OutRotation = FRotator::ZeroRotator;
}

void URemoteOperableComponent::StartFeed()
{
	UCameraComponent* Camera = bHasCamera ? FindFeedCamera() : nullptr;
	if (!Camera)
	{
		return;
	}
	if (!FeedTarget)
	{
		FeedTarget = UKismetRenderingLibrary::CreateRenderTarget2D(this, FMath::Max(64, FeedStyle.Width), FMath::Max(48, FeedStyle.Height), RTF_RGBA8);
	}
	if (!FeedCapture)
	{
		FeedCapture = NewObject<USceneCaptureComponent2D>(GetOwner());
		FeedCapture->SetupAttachment(Camera);
		FeedCapture->bCaptureEveryFrame = false;
		FeedCapture->bCaptureOnMovement = false;
		FeedCapture->bAlwaysPersistRenderingState = true;
		FeedCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		FeedCapture->RegisterComponent();
	}
	FeedCapture->FOVAngle = Camera->FieldOfView;
	FeedCapture->TextureTarget = FeedTarget;
}

void URemoteOperableComponent::StopFeed()
{
	if (FeedCapture)
	{
		FeedCapture->DestroyComponent();
		FeedCapture = nullptr;
	}
}

UTextureRenderTarget2D* URemoteOperableComponent::GetFeedTexture() const
{
	return (bHasCamera && FeedCapture) ? FeedTarget.Get() : nullptr;
}

void URemoteOperableComponent::CaptureFeedNow()
{
	if (FeedCapture && FeedTarget)
	{
		FeedCapture->CaptureScene();
	}
}

// ---------------------------------------------------------------------------------------------
// Damage, recovery, repair
// ---------------------------------------------------------------------------------------------

void URemoteOperableComponent::HandleTakeAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	ApplyHit(Damage, DamageCauser);
}

void URemoteOperableComponent::ApplyHit(float Amount, AActor* Causer)
{
	if (MaxIntegrity <= 0.0f || Amount <= 0.0f || State == ERemoteMachineState::Destroyed)
	{
		return;
	}
	Integrity = FMath::Max(0.0f, Integrity - Amount);
	OnDamaged.Broadcast(Integrity);
	if (Integrity > 0.0f)
	{
		return;
	}

	AActor* Owner = GetOwner();
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_MachineDestroyed, Owner, Causer,
		Owner ? Owner->GetActorLocation() : FVector::ZeroVector);
	if (URemoteOperatorComponent* Op = Operator.Get())
	{
		Op->Unplug(ERemoteUnlinkReason::MachineDestroyed);
	}
	else
	{
		SetState(ERemoteMachineState::Destroyed);
		SetPowered(false);
	}
}

void URemoteOperableComponent::Recover(AActor* By)
{
	AActor* Owner = GetOwner();
	if (!Owner || State == ERemoteMachineState::Linked)
	{
		return;
	}
	if (APawn* Pawn = GetPawn())
	{
		if (UPawnMovementComponent* Movement = Pawn->GetMovementComponent())
		{
			Movement->StopMovementImmediately();
		}
	}
	Owner->SetActorTransform(DockTransform, false, nullptr, ETeleportType::TeleportPhysics);
	if (State == ERemoteMachineState::Lost)
	{
		SetState(ERemoteMachineState::Idle);
	}
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_MachineRecovered, Owner, By, Owner->GetActorLocation());
}

FRemoteMachineSaveData URemoteOperableComponent::GetSaveData() const
{
	FRemoteMachineSaveData Data;
	Data.State = State == ERemoteMachineState::Linked ? ERemoteMachineState::Idle : State;
	Data.Battery = Battery;
	Data.Integrity = Integrity;
	Data.Dock = DockTransform;
	return Data;
}

void URemoteOperableComponent::RestoreSaveData(const FRemoteMachineSaveData& Data)
{
	if (URemoteOperatorComponent* Op = Operator.Get())
	{
		Op->Unplug(ERemoteUnlinkReason::Forced);
	}
	Battery = FMath::Clamp(Data.Battery, 0.0f, 1.0f);
	Integrity = FMath::Clamp(Data.Integrity, 0.0f, MaxIntegrity);
	DockTransform = Data.Dock;
	SetState(Data.State == ERemoteMachineState::Linked ? ERemoteMachineState::Idle : Data.State);
	SetPowered(false);
}

void URemoteOperableComponent::Repair()
{
	Integrity = MaxIntegrity;
	if (State == ERemoteMachineState::Destroyed)
	{
		SetState((GetBattery() <= 0.0f && !IsDocked()) ? ERemoteMachineState::Lost : ERemoteMachineState::Idle);
		SetPowered(false);
	}
}

UItemDefinition* URemoteOperableComponent::FindRepairItem(const AActor* Actor) const
{
	if (!Actor || !RepairItemCategory.IsValid())
	{
		return nullptr;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->Categories.HasTag(RepairItemCategory))
			{
				return Slot.ItemDef;
			}
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------------------------
// Interaction (walking up to the machine)
// ---------------------------------------------------------------------------------------------

void URemoteOperableComponent::Interact_Implementation(AActor* Interactor)
{
	if (!Interactor)
	{
		return;
	}
	switch (State)
	{
	case ERemoteMachineState::Destroyed:
		if (UItemDefinition* Item = FindRepairItem(Interactor))
		{
			for (UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Interactor))
			{
				if (Inventory->RemoveItem(Item, 1) > 0)
				{
					Repair();
					break;
				}
			}
		}
		return;

	case ERemoteMachineState::Lost:
		Recover(Interactor);
		return;

	case ERemoteMachineState::Idle:
		if (bHasOwnPort)
		{
			if (URemoteOperatorComponent* Op = Interactor->FindComponentByClass<URemoteOperatorComponent>())
			{
				FText Why;
				Op->PlugIntoMachine(this, Why);
			}
		}
		else if (!IsDocked())
		{
			Recover(Interactor);
		}
		return;

	default:
		return;
	}
}

FText URemoteOperableComponent::GetInteractionDisplayName_Implementation() const
{
	const FText Name = GetMachineName();
	switch (State)
	{
	case ERemoteMachineState::Destroyed:
		return RepairItemCategory.IsValid()
			? FText::Format(GameText::Get(TEXT("RemoteOperation.Prompt.Repair"), LOCTEXT("Prompt.Repair", "Repair {0}")), Name)
			: FText::Format(GameText::Get(TEXT("RemoteOperation.Prompt.Wreck"), LOCTEXT("Prompt.Wreck", "{0} (destroyed)")), Name);
	case ERemoteMachineState::Lost:
		return FText::Format(GameText::Get(TEXT("RemoteOperation.Prompt.Recover"), LOCTEXT("Prompt.Recover", "Recover {0}")), Name);
	case ERemoteMachineState::Idle:
		if (bHasOwnPort)
		{
			return FText::Format(GameText::Get(TEXT("RemoteOperation.Prompt.PlugMachine"), LOCTEXT("Prompt.PlugMachine", "Plug the controller into {0}")), Name);
		}
		if (!IsDocked())
		{
			return FText::Format(GameText::Get(TEXT("RemoteOperation.Prompt.Recover"), LOCTEXT("Prompt.Recover", "Recover {0}")), Name);
		}
		return Name;
	default:
		return Name;
	}
}

#undef LOCTEXT_NAMESPACE
