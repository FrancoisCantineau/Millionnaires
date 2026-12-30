#include "RemoteOperatorComponent.h"

#include "RemoteAbility.h"
#include "RemoteHeldController.h"
#include "RemoteLinkPortComponent.h"
#include "RemoteOperableComponent.h"
#include "RemoteOperationEvents.h"
#include "RemoteOperationModule.h"
#include "RemoteOperationSubsystem.h"
#include "RemoteOperationTags.h"

#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Input/PlayerDevice.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InventoryComponent.h"
#include "InventoryFunctionLibrary.h"
#include "InventoryTypes.h"
#include "ItemDefinition.h"
#include "HAL/IConsoleManager.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "RemoteOperation"

namespace
{
	TAutoConsoleVariable<bool> CVarIgnoreController(TEXT("remote.IgnoreController"), false,
		TEXT("Ports no longer ask for a controller item (testing without the item)."));
}

URemoteOperatorComponent::URemoteOperatorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	HeldControllerClass = ARemoteHeldController::StaticClass();
	TagsWhileOperating.Add(TEXT("Remote.Operating"));
}

void URemoteOperatorComponent::BeginPlay()
{
	Super::BeginPlay();
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &URemoteOperatorComponent::HandleBodyDamage);
	}
}

void URemoteOperatorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsOperating())
	{
		EndLink(ERemoteUnlinkReason::Forced, false);
	}
	Super::EndPlay(EndPlayReason);
}

APlayerController* URemoteOperatorComponent::GetPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
}

bool URemoteOperatorComponent::HasControllerItem(const AActor* Actor, FGameplayTag Category)
{
	if (CVarIgnoreController.GetValueOnGameThread())
	{
		return true;
	}
	if (!Actor || !Category.IsValid())
	{
		return false;
	}
	for (const UInventoryComponent* Inventory : UInventoryFunctionLibrary::GetActorInventories(Actor))
	{
		for (const FInventorySlot& Slot : Inventory->GetSlots())
		{
			if (!Slot.IsEmpty() && Slot.ItemDef->Categories.HasTag(Category))
			{
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------------------------
// Plugging
// ---------------------------------------------------------------------------------------------

bool URemoteOperatorComponent::PlugInto(URemoteLinkPortComponent* InPort, FText& OutWhy)
{
	if (!InPort || !InPort->bPowered)
	{
		OutWhy = GameText::Get(TEXT("RemoteOperation.Why.NoPower"), LOCTEXT("Why.NoPower", "No power"));
		return false;
	}
	if (InPort->bRequiresController && !HasControllerItem(GetOwner(), InPort->ControllerItemCategory))
	{
		OutWhy = GameText::Get(TEXT("RemoteOperation.Why.NoController"), LOCTEXT("Why.NoController", "A controller is needed"));
		return false;
	}
	const TArray<URemoteOperableComponent*> Linkable = InPort->GetLinkableMachines();
	if (Linkable.Num() == 0)
	{
		OutWhy = GameText::Get(TEXT("RemoteOperation.Why.NoMachine"), LOCTEXT("Why.NoMachine", "No machine answers"));
		return false;
	}
	return Link(Linkable[0], InPort, false, false, OutWhy);
}

bool URemoteOperatorComponent::PlugIntoMachine(URemoteOperableComponent* InMachine, FText& OutWhy)
{
	if (!InMachine || !InMachine->bHasOwnPort)
	{
		return false;
	}
	if (!HasControllerItem(GetOwner(), RemoteOperationTags::Item_Tool_RemoteController))
	{
		OutWhy = GameText::Get(TEXT("RemoteOperation.Why.NoController"), LOCTEXT("Why.NoController", "A controller is needed"));
		return false;
	}
	return Link(InMachine, nullptr, true, false, OutWhy);
}

bool URemoteOperatorComponent::DebugLink(URemoteOperableComponent* InMachine)
{
	FText Why;
	if (InMachine && InMachine->GetState() != ERemoteMachineState::Destroyed && InMachine->GetBattery() <= 0.0f)
	{
		InMachine->SetBattery(1.0f); // debug: a dead battery is not what we want to test
	}
	return Link(InMachine, nullptr, false, true, Why);
}

bool URemoteOperatorComponent::Link(URemoteOperableComponent* NewMachine, URemoteLinkPortComponent* NewPort, bool bCable, bool bDebug, FText& OutWhy)
{
	if (!NewMachine || !NewMachine->IsAvailable())
	{
		OutWhy = GameText::Get(TEXT("RemoteOperation.Why.Unavailable"), LOCTEXT("Why.Unavailable", "The machine does not answer"));
		return false;
	}
	APlayerController* PC = GetPlayerController();
	if (!PC)
	{
		return false;
	}

	const bool bWasOperating = IsOperating();
	if (bWasOperating)
	{
		EndLink(ERemoteUnlinkReason::Switched, true);
	}

	Machine = NewMachine;
	Port = NewPort;
	bCableToMachine = bCable;
	bDebugLink = bDebug;
	NoSignalTime = 0.0f;
	SignalTimer = 0.0f;
	FeedTimer = 0.0f;
	MoveInput = FVector2D::ZeroVector;

	NewMachine->NotifyLinked(this);
	UpdateSignal();

	if (!bWasOperating)
	{
		PluggedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		BuildDefaultInput();
		PushInput();
		SpawnHeldController();
		if (AActor* Owner = GetOwner())
		{
			for (const FName& Tag : TagsWhileOperating)
			{
				Owner->Tags.AddUnique(Tag);
			}
		}
		SetComponentTickEnabled(true);
	}

	const URemoteLinkPortComponent* P = Port.Get();
	const bool bCanScreen = P && P->HasScreen() && P->GetViewCamera() && NewMachine->bHasCamera;
	View = bCanScreen ? PreferredView : ERemoteView::Direct;

	RefreshMappings();
	StartFeed();
	ApplyView(false);
	AttachHeldController();

	UE_LOG(LogRemoteOperation, Log, TEXT("%s drives %s (%s)"), *GetNameSafe(GetOwner()), *NewMachine->GetMachineId().ToString(),
		bDebug ? TEXT("debug") : (bCable ? TEXT("cable") : *GetNameSafe(P ? P->GetOwner() : nullptr)));
	OnLinked.Broadcast(NewMachine);
	PublishLinkEvent(true, NewMachine, ERemoteUnlinkReason::Player);
	return true;
}

void URemoteOperatorComponent::Unplug(ERemoteUnlinkReason Reason)
{
	if (IsOperating())
	{
		EndLink(Reason, false);
	}
}

void URemoteOperatorComponent::EndLink(ERemoteUnlinkReason Reason, bool bKeepInput)
{
	URemoteOperableComponent* Old = Machine.Get();
	Machine.Reset();
	MoveInput = FVector2D::ZeroVector;
	if (Old)
	{
		Old->NotifyUnlinked(Reason);
	}

	if (!bKeepInput)
	{
		APlayerController* PC = InputController.Get();
		StopFeed();
		PopInput();
		DestroyHeldController();
		if (AActor* Owner = GetOwner())
		{
			for (const FName& Tag : TagsWhileOperating)
			{
				Owner->Tags.Remove(Tag);
			}
		}
		// A player who left this body already looks through another one.
		if (PC && PC == GetPlayerController())
		{
			if (PC->GetViewTarget() != GetOwner())
			{
				PC->SetViewTargetWithBlend(GetOwner(), Reason == ERemoteUnlinkReason::BodyHit ? 0.0f : ViewBlendTime);
			}
		}
		Port.Reset();
		bCableToMachine = false;
		bDebugLink = false;
		View = ERemoteView::Direct;
		SetComponentTickEnabled(false);
	}

	UE_LOG(LogRemoteOperation, Log, TEXT("%s stops driving %s: %s"), *GetNameSafe(GetOwner()),
		Old ? *Old->GetMachineId().ToString() : TEXT("?"), *UEnum::GetValueAsString(Reason));
	OnUnlinked.Broadcast(Old, Reason);
	PublishLinkEvent(false, Old, Reason);
}

void URemoteOperatorComponent::PublishLinkEvent(bool bLinked, URemoteOperableComponent* Target, ERemoteUnlinkReason Reason)
{
	AActor* MachineActor = Target ? Target->GetOwner() : nullptr;
	const FVector Location = MachineActor ? MachineActor->GetActorLocation() : FVector::ZeroVector;
	if (bLinked)
	{
		RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_Linked, MachineActor, GetOwner(), Location);
		return;
	}
	// "ERemoteUnlinkReason::BodyHit" -> "BodyHit"
	FString ReasonName = UEnum::GetValueAsString(Reason);
	int32 Colon = INDEX_NONE;
	if (ReasonName.FindLastChar(TEXT(':'), Colon))
	{
		ReasonName = ReasonName.Mid(Colon + 1);
	}
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_Unlinked, MachineActor, GetOwner(), Location, 0.0f, FName(*ReasonName));
}

bool URemoteOperatorComponent::SwitchMachine()
{
	URemoteLinkPortComponent* P = Port.Get();
	URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this);
	if (!P || !Subsystem || !IsOperating())
	{
		return false;
	}
	const TArray<URemoteOperableComponent*> Candidates = P->GetCandidateMachines();
	const int32 Current = Candidates.IndexOfByKey(Machine.Get());
	const TArray<const AActor*> Ignored = { GetOwner() };
	for (int32 Step = 1; Step < Candidates.Num(); ++Step)
	{
		URemoteOperableComponent* Next = Candidates[(FMath::Max(Current, 0) + Step) % Candidates.Num()];
		if (Next && Next->IsAvailable() && Subsystem->ComputeSignal(Next, P, Ignored) > 0.0f)
		{
			FText Why;
			return Link(Next, P, false, false, Why);
		}
	}
	return false;
}

void URemoteOperatorComponent::NotifyBodyHit(float Damage, AActor* Causer)
{
	if (!IsOperating() || Damage <= BodyHitThreshold)
	{
		return;
	}
	URemoteOperableComponent* M = Machine.Get();
	AActor* MachineActor = M ? M->GetOwner() : nullptr;
	RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_BodyHit, MachineActor, GetOwner(),
		GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector, Damage);
	Unplug(ERemoteUnlinkReason::BodyHit);
}

void URemoteOperatorComponent::HandleBodyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	NotifyBodyHit(Damage, DamageCauser);
}

// ---------------------------------------------------------------------------------------------
// View
// ---------------------------------------------------------------------------------------------

void URemoteOperatorComponent::SetView(ERemoteView NewView)
{
	if (!IsOperating())
	{
		return;
	}
	const URemoteLinkPortComponent* P = Port.Get();
	if (NewView == ERemoteView::Screen && !(P && P->HasScreen() && P->GetViewCamera()))
	{
		NewView = ERemoteView::Direct;
	}
	if (NewView == View)
	{
		return;
	}
	View = NewView;
	MoveInput = FVector2D::ZeroVector;
	RefreshMappings();
	ApplyView(false);
	AttachHeldController();
	OnViewChanged.Broadcast(View);
}

void URemoteOperatorComponent::ToggleView()
{
	SetView(View == ERemoteView::Screen ? ERemoteView::Direct : ERemoteView::Screen);
}

void URemoteOperatorComponent::ApplyView(bool bInstant)
{
	APlayerController* PC = GetPlayerController();
	if (!PC)
	{
		return;
	}
	const URemoteLinkPortComponent* P = Port.Get();
	AActor* Target = (View == ERemoteView::Screen && P) ? P->GetOwner() : GetOwner();
	if (Target && PC->GetViewTarget() != Target)
	{
		PC->SetViewTargetWithBlend(Target, bInstant ? 0.0f : ViewBlendTime);
	}
}

// ---------------------------------------------------------------------------------------------
// Held controller
// ---------------------------------------------------------------------------------------------

void URemoteOperatorComponent::SpawnHeldController()
{
	UWorld* World = GetWorld();
	if (!World || !HeldControllerClass || HeldController)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = GetOwner();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	HeldController = World->SpawnActor<ARemoteHeldController>(HeldControllerClass, GetOwner()->GetActorTransform(), Params);
}

void URemoteOperatorComponent::DestroyHeldController()
{
	if (HeldController)
	{
		HeldController->Destroy();
		HeldController = nullptr;
	}
}

void URemoteOperatorComponent::AttachHeldController()
{
	if (!HeldController)
	{
		return;
	}
	const URemoteLinkPortComponent* P = Port.Get();
	USceneComponent* Parent = nullptr;
	if (View == ERemoteView::Screen && P && P->GetViewCamera())
	{
		Parent = P->GetViewCamera();
	}
	else if (const AActor* Owner = GetOwner())
	{
		Parent = Owner->FindComponentByClass<UCameraComponent>();
		if (!Parent)
		{
			Parent = Owner->GetRootComponent();
		}
	}
	if (Parent)
	{
		HeldController->AttachToComponent(Parent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		HeldController->SetActorRelativeLocation(HeldOffset);
		// Top of the controller tilted towards the eyes.
		HeldController->SetActorRelativeRotation(FRotator(40.0f, 0.0f, 0.0f));
	}

	USceneComponent* CableEnd = nullptr;
	if (bCableToMachine)
	{
		const URemoteOperableComponent* M = Machine.Get();
		CableEnd = (M && M->GetOwner()) ? M->GetOwner()->GetRootComponent() : nullptr;
	}
	else if (URemoteLinkPortComponent* PortComponent = Port.Get())
	{
		CableEnd = PortComponent;
	}
	HeldController->AttachCableTo(CableEnd);
}

// ---------------------------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------------------------

namespace RemoteInput
{
	static UInputAction* MakeAction(UObject* Outer, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer);
		Action->ValueType = Type;
		return Action;
	}

	/** False if Walk has no key in From. */
	static bool CopyWalkKeys(UInputMappingContext* Context, UInputAction* Move, const UInputMappingContext* From, const UInputAction* Walk)
	{
		if (!From || !Walk)
		{
			return false;
		}
		bool bAny = false;
		for (const FEnhancedActionKeyMapping& Source : From->GetMappings())
		{
			if (Source.Action != Walk || !Source.Key.IsValid())
			{
				continue;
			}
			FEnhancedActionKeyMapping& Copy = Context->MapKey(Move, Source.Key);
			for (const TObjectPtr<UInputModifier>& Modifier : Source.Modifiers)
			{
				if (Modifier)
				{
					Copy.Modifiers.Add(DuplicateObject<UInputModifier>(Modifier, Context));
				}
			}
			bAny = true;
		}
		return bAny;
	}

	static void MapMove(UInputMappingContext* Context, UInputAction* Move)
	{
		// W / S on Y (swizzle), S and A negated: the usual WASD to 2D axis.
		FEnhancedActionKeyMapping& W = Context->MapKey(Move, EKeys::W);
		W.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));

		FEnhancedActionKeyMapping& S = Context->MapKey(Move, EKeys::S);
		S.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		S.Modifiers.Add(NewObject<UInputModifierNegate>(Context));

		FEnhancedActionKeyMapping& A = Context->MapKey(Move, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(Context));

		Context->MapKey(Move, EKeys::D);
		Context->MapKey(Move, EKeys::Gamepad_Left2D);
	}
}

UInputAction* URemoteOperatorComponent::GetMoveAction() const { return MoveAction ? MoveAction.Get() : RuntimeMove.Get(); }
UInputAction* URemoteOperatorComponent::GetLookAction() const { return LookAction ? LookAction.Get() : RuntimeLook.Get(); }
UInputAction* URemoteOperatorComponent::GetToggleAction() const { return ToggleViewAction ? ToggleViewAction.Get() : RuntimeToggle.Get(); }
UInputAction* URemoteOperatorComponent::GetSwitchAction() const { return SwitchMachineAction ? SwitchMachineAction.Get() : RuntimeSwitch.Get(); }
UInputAction* URemoteOperatorComponent::GetUnplugAction() const { return UnplugAction ? UnplugAction.Get() : RuntimeUnplug.Get(); }

void URemoteOperatorComponent::BuildDefaultInput()
{
	if (!RuntimeMove)
	{
		RuntimeMove = RemoteInput::MakeAction(this, EInputActionValueType::Axis2D);
		RuntimeLook = RemoteInput::MakeAction(this, EInputActionValueType::Axis2D);
		RuntimeStickLook = RemoteInput::MakeAction(this, EInputActionValueType::Axis2D);
		RuntimeToggle = RemoteInput::MakeAction(this, EInputActionValueType::Boolean);
		RuntimeSwitch = RemoteInput::MakeAction(this, EInputActionValueType::Boolean);
		RuntimeUnplug = RemoteInput::MakeAction(this, EInputActionValueType::Boolean);
	}

	// The keys each time: the player may have changed them in a menu.

	auto Build = [this](bool bWithLook)
	{
		UInputMappingContext* Context = NewObject<UInputMappingContext>(this);
		if (!RemoteInput::CopyWalkKeys(Context, GetMoveAction(), WalkMapping, WalkAction))
		{
			RemoteInput::MapMove(Context, GetMoveAction());
		}
		if (bWithLook)
		{
			Context->MapKey(GetLookAction(), EKeys::Mouse2D);
			Context->MapKey(RuntimeStickLook, EKeys::Gamepad_Right2D);
		}
		Context->MapKey(GetToggleAction(), ToggleViewKey);
		Context->MapKey(GetToggleAction(), EKeys::Gamepad_FaceButton_Top);
		Context->MapKey(GetSwitchAction(), SwitchMachineKey);
		Context->MapKey(GetSwitchAction(), EKeys::Gamepad_RightShoulder);
		Context->MapKey(GetUnplugAction(), UnplugKey);
		Context->MapKey(GetUnplugAction(), EKeys::Gamepad_FaceButton_Right);
		return Context;
	};
	RuntimeScreenMapping = Build(true);
	RuntimeDirectMapping = Build(false);
}

void URemoteOperatorComponent::PushInput()
{
	APlayerController* PC = GetPlayerController();
	if (!PC || DriveInput)
	{
		return;
	}
	DriveInput = NewObject<UEnhancedInputComponent>(GetOwner());
	DriveInput->Priority = InputPriority;
	PC->PushInputComponent(DriveInput);
	InputController = PC;
}

void URemoteOperatorComponent::PopInput()
{
	APlayerController* PC = InputController.Get();
	InputController.Reset();
	if (DriveInput)
	{
		DriveInput->ClearActionBindings();
		if (PC)
		{
			PC->PopInputComponent(DriveInput);
		}
		DriveInput = nullptr;
	}
	if (PC)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (AddedMapping)
			{
				Input->RemoveMappingContext(AddedMapping);
			}
			if (AddedAbilityMapping)
			{
				Input->RemoveMappingContext(AddedAbilityMapping);
			}
		}
	}
	AddedMapping = nullptr;
	AddedAbilityMapping = nullptr;
}

void URemoteOperatorComponent::RefreshMappings()
{
	APlayerController* PC = GetPlayerController();
	UEnhancedInputLocalPlayerSubsystem* Input = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	if (!Input)
	{
		return;
	}
	if (AddedMapping)
	{
		Input->RemoveMappingContext(AddedMapping);
		AddedMapping = nullptr;
	}
	if (AddedAbilityMapping)
	{
		Input->RemoveMappingContext(AddedAbilityMapping);
		AddedAbilityMapping = nullptr;
	}

	// Abilities of the current machine: their own actions, or one built per ability.
	AbilityActions.Reset();
	AbilityMapping = NewObject<UInputMappingContext>(this);
	if (const URemoteOperableComponent* M = Machine.Get())
	{
		for (const URemoteAbility* Ability : M->Abilities)
		{
			UInputAction* Action = nullptr;
			if (Ability)
			{
				Action = Ability->InputAction ? Ability->InputAction.Get() : RemoteInput::MakeAction(this, EInputActionValueType::Boolean);
				if (!Ability->InputAction)
				{
					if (Ability->Key.IsValid())
					{
						AbilityMapping->MapKey(Action, Ability->Key);
					}
					if (Ability->GamepadKey.IsValid())
					{
						AbilityMapping->MapKey(Action, Ability->GamepadKey);
					}
				}
			}
			AbilityActions.Add(Action);
		}
	}

	UInputMappingContext* Main = View == ERemoteView::Screen
		? (ScreenMapping ? ScreenMapping.Get() : RuntimeScreenMapping.Get())
		: (DirectMapping ? DirectMapping.Get() : RuntimeDirectMapping.Get());
	if (Main)
	{
		Input->AddMappingContext(Main, InputPriority);
		AddedMapping = Main;
	}
	Input->AddMappingContext(AbilityMapping, InputPriority);
	AddedAbilityMapping = AbilityMapping;

	BindActions();
}

void URemoteOperatorComponent::BindActions()
{
	if (!DriveInput)
	{
		return;
	}
	DriveInput->ClearActionBindings();
	if (UInputAction* MoveIA = GetMoveAction())
	{
		DriveInput->BindAction(MoveIA, ETriggerEvent::Triggered, this, &URemoteOperatorComponent::OnMove);
		DriveInput->BindAction(MoveIA, ETriggerEvent::Completed, this, &URemoteOperatorComponent::OnMoveReleased);
	}
	if (UInputAction* LookIA = GetLookAction())
	{
		DriveInput->BindAction(LookIA, ETriggerEvent::Triggered, this, &URemoteOperatorComponent::OnLook);
	}
	if (RuntimeStickLook)
	{
		DriveInput->BindAction(RuntimeStickLook, ETriggerEvent::Triggered, this, &URemoteOperatorComponent::OnStickLook);
	}
	if (UInputAction* ToggleIA = GetToggleAction())
	{
		DriveInput->BindAction(ToggleIA, ETriggerEvent::Started, this, &URemoteOperatorComponent::OnToggleView);
	}
	if (UInputAction* SwitchIA = GetSwitchAction())
	{
		DriveInput->BindAction(SwitchIA, ETriggerEvent::Started, this, &URemoteOperatorComponent::OnSwitch);
	}
	if (UInputAction* UnplugIA = GetUnplugAction())
	{
		DriveInput->BindAction(UnplugIA, ETriggerEvent::Started, this, &URemoteOperatorComponent::OnUnplug);
	}
	for (UInputAction* Action : AbilityActions)
	{
		if (Action)
		{
			DriveInput->BindAction(Action, ETriggerEvent::Started, this, &URemoteOperatorComponent::OnAbilityPressed);
			DriveInput->BindAction(Action, ETriggerEvent::Completed, this, &URemoteOperatorComponent::OnAbilityReleased);
		}
	}
}

void URemoteOperatorComponent::OnMove(const FInputActionValue& Value)
{
	MoveInput = Value.Get<FVector2D>().GetClampedToMaxSize(1.0f);
}

void URemoteOperatorComponent::OnMoveReleased(const FInputActionValue& Value)
{
	MoveInput = FVector2D::ZeroVector;
}

void URemoteOperatorComponent::OnLook(const FInputActionValue& Value)
{
	if (URemoteOperableComponent* M = Machine.Get())
	{
		FVector2D Degrees = Value.Get<FVector2D>() * LookSensitivity;
		Degrees.Y *= bInvertLookY ? -1.0f : 1.0f;
		M->DriveLook(Degrees);
	}
}

void URemoteOperatorComponent::OnStickLook(const FInputActionValue& Value)
{
	URemoteOperableComponent* M = Machine.Get();
	const UWorld* World = GetWorld();
	if (M && World)
	{
		FVector2D Degrees = Value.Get<FVector2D>() * StickLookRate * World->GetDeltaSeconds();
		Degrees.Y *= bInvertLookY ? -1.0f : 1.0f;
		M->DriveLook(Degrees);
	}
}

void URemoteOperatorComponent::OnToggleView(const FInputActionValue& Value)
{
	ToggleView();
}

void URemoteOperatorComponent::OnSwitch(const FInputActionValue& Value)
{
	SwitchMachine();
}

void URemoteOperatorComponent::OnUnplug(const FInputActionValue& Value)
{
	// The interact key that plugged the controller in is often the unplug key, still held.
	const UWorld* World = GetWorld();
	if (World && World->GetTimeSeconds() - PluggedAt < 0.5)
	{
		return;
	}
	Unplug(ERemoteUnlinkReason::Player);
}

int32 URemoteOperatorComponent::FindAbilityIndex(const UInputAction* Action) const
{
	for (int32 Index = 0; Index < AbilityActions.Num(); ++Index)
	{
		if (AbilityActions[Index] && AbilityActions[Index] == Action)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void URemoteOperatorComponent::OnAbilityPressed(const FInputActionInstance& Instance)
{
	URemoteOperableComponent* M = Machine.Get();
	const int32 Index = FindAbilityIndex(Instance.GetSourceAction());
	if (M && Index != INDEX_NONE)
	{
		M->PressAbility(Index);
		if (HeldController)
		{
			HeldController->OnButtonPressed();
		}
	}
}

void URemoteOperatorComponent::OnAbilityReleased(const FInputActionInstance& Instance)
{
	URemoteOperableComponent* M = Machine.Get();
	const int32 Index = FindAbilityIndex(Instance.GetSourceAction());
	if (M && Index != INDEX_NONE)
	{
		M->ReleaseAbility(Index);
	}
}

// ---------------------------------------------------------------------------------------------
// Tick: drive, signal, feed
// ---------------------------------------------------------------------------------------------

void URemoteOperatorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	URemoteOperableComponent* M = Machine.Get();
	if (!M)
	{
		if (IsOperating() || DriveInput)
		{
			EndLink(ERemoteUnlinkReason::Forced, false);
		}
		return;
	}
	if (M->GetState() != ERemoteMachineState::Linked || (InputController.IsValid() && GetPlayerController() != InputController.Get()))
	{
		Unplug(ERemoteUnlinkReason::Forced);
		return;
	}

	M->DriveMove(MoveInput, View == ERemoteView::Direct, DeltaTime);
	if (HeldController)
	{
		HeldController->SetStickInput(MoveInput);
	}

	SignalTimer += DeltaTime;
	if (SignalTimer >= 0.2f)
	{
		SignalTimer = 0.0f;
		UpdateSignal();
		if (!IsOperating())
		{
			return; // cable came off
		}
	}

	if (M->GetSignal() <= 0.0f)
	{
		NoSignalTime += DeltaTime;
		if (NoSignalTime >= M->NoSignalGrace)
		{
			AActor* MachineActor = M->GetOwner();
			RemoteOperationEvents::Publish(this, RemoteOperationTags::Event_Remote_SignalLost, MachineActor, GetOwner(),
				MachineActor ? MachineActor->GetActorLocation() : FVector::ZeroVector);
			Unplug(ERemoteUnlinkReason::SignalLost);
			return;
		}
	}
	else
	{
		NoSignalTime = 0.0f;
	}

	FeedTimer += DeltaTime;
	if (FeedCanvas && FeedTimer >= 1.0f / FMath::Max(1.0f, M->FeedStyle.FramesPerSecond))
	{
		FeedTimer = 0.0f;
		RefreshFeed();
	}
}

void URemoteOperatorComponent::UpdateSignal()
{
	URemoteOperableComponent* M = Machine.Get();
	if (!M)
	{
		return;
	}
	float Signal = 1.0f;
	if (bCableToMachine)
	{
		const AActor* Owner = GetOwner();
		const AActor* MachineActor = M->GetOwner();
		if (Owner && MachineActor && FVector::Dist(Owner->GetActorLocation(), MachineActor->GetActorLocation()) > M->CableLength)
		{
			// The cable came off.
			Unplug(ERemoteUnlinkReason::Forced);
			return;
		}
	}
	else if (!bDebugLink)
	{
		Signal = ComputeSignal();
	}
	M->SetSignal(Signal);
}

float URemoteOperatorComponent::ComputeSignal() const
{
	const URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this);
	const URemoteOperableComponent* M = Machine.Get();
	if (!Subsystem || !M)
	{
		return 0.0f;
	}
	const TArray<const AActor*> Ignored = { GetOwner() };
	return Subsystem->ComputeSignal(M, Port.Get(), Ignored);
}

void URemoteOperatorComponent::StartFeed()
{
	URemoteLinkPortComponent* P = Port.Get();
	const URemoteOperableComponent* M = Machine.Get();
	if (!P || !P->HasScreen() || !M)
	{
		return;
	}
	const int32 Width = FMath::Max(64, M->FeedStyle.Width);
	const int32 Height = FMath::Max(48, M->FeedStyle.Height);
	if (!FeedCanvas)
	{
		FeedCanvas = Cast<UCanvasRenderTarget2D>(UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this, UCanvasRenderTarget2D::StaticClass(), Width, Height));
		if (FeedCanvas)
		{
			FeedCanvas->OnCanvasRenderTargetUpdate.AddDynamic(this, &URemoteOperatorComponent::DrawFeed);
		}
	}
	else if (FeedCanvas->SizeX != Width || FeedCanvas->SizeY != Height)
	{
		FeedCanvas->ResizeTarget(Width, Height);
	}
	if (FeedCanvas)
	{
		P->ShowOnScreen(FeedCanvas);
		RefreshFeed();
	}
}

void URemoteOperatorComponent::StopFeed()
{
	if (URemoteLinkPortComponent* P = Port.Get())
	{
		P->ShowOnScreen(nullptr);
	}
}

void URemoteOperatorComponent::RefreshFeed()
{
	URemoteOperableComponent* M = Machine.Get();
	if (!FeedCanvas || !M || !Port.IsValid())
	{
		return;
	}
	M->CaptureFeedNow();
	FeedCanvas->UpdateResource();
}

// ---------------------------------------------------------------------------------------------
// The picture on the screen
// ---------------------------------------------------------------------------------------------

namespace RemoteFeedDraw
{
	static void Rect(UCanvas* Canvas, float X, float Y, float W, float H, const FLinearColor& Color)
	{
		Canvas->K2_DrawTexture(nullptr, FVector2D(X, Y), FVector2D(W, H), FVector2D::ZeroVector, FVector2D::UnitVector, Color, BLEND_Translucent);
	}

	static void Text(UCanvas* Canvas, const UFont* Font, const FString& String, float X, float Y, float Scale, const FLinearColor& Color, bool bRightAlign = false, bool bCentre = false)
	{
		if (!Font || String.IsEmpty())
		{
			return;
		}
		float Width = 0.0f;
		float Height = 0.0f;
		Canvas->TextSize(Font, String, Width, Height, Scale, Scale);
		if (bRightAlign)
		{
			X -= Width;
		}
		else if (bCentre)
		{
			X -= Width * 0.5f;
		}
		Canvas->SetDrawColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f).ToFColor(true));
		Canvas->DrawText(Font, String, X + 1.0f, Y + 1.0f, Scale, Scale);
		Canvas->SetDrawColor(Color.ToFColor(true));
		Canvas->DrawText(Font, String, X, Y, Scale, Scale);
	}

	static void Brackets(UCanvas* Canvas, float CX, float CY, float Half, float Arm, const FLinearColor& Color)
	{
		const float L = CX - Half, R = CX + Half, T = CY - Half, B = CY + Half;
		Canvas->K2_DrawLine(FVector2D(L, T), FVector2D(L + Arm, T), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(L, T), FVector2D(L, T + Arm), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(R, T), FVector2D(R - Arm, T), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(R, T), FVector2D(R, T + Arm), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(L, B), FVector2D(L + Arm, B), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(L, B), FVector2D(L, B - Arm), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(R, B), FVector2D(R - Arm, B), 2.0f, Color);
		Canvas->K2_DrawLine(FVector2D(R, B), FVector2D(R, B - Arm), 2.0f, Color);
	}

	static FString KeyName(const URemoteAbility* Ability)
	{
		const FKey& Key = Ability->GamepadKey.IsValid() && (PlayerDevice::IsUsingGamepad() || !Ability->Key.IsValid()) ? Ability->GamepadKey : Ability->Key;
		return Key.IsValid() ? PlayerDevice::GetKeyName(Key).ToString().ToUpper() : FString(TEXT("?"));
	}
}

void URemoteOperatorComponent::DrawFeed(UCanvas* Canvas, int32 Width, int32 Height)
{
	URemoteOperableComponent* M = Machine.Get();
	const UWorld* World = GetWorld();
	if (!Canvas || !World)
	{
		return;
	}
	const float W = float(Width);
	const float H = float(Height);

	// Screen idle (no machine): black.
	Canvas->K2_DrawTexture(nullptr, FVector2D::ZeroVector, FVector2D(W, H), FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor::Black, BLEND_Opaque);
	if (!M)
	{
		return;
	}

	const FRemoteFeedStyle& Style = M->FeedStyle;
	const float Signal = M->GetSignal();
	const double Now = World->GetTimeSeconds();
	const bool bBlink = FMath::Fmod(Now, 1.0) < 0.55;
	const UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
	const float TextScale = Style.TextScale * H / 480.0f;
	const float Margin = 14.0f * H / 480.0f;
	const float Line = 22.0f * TextScale;

	// 1. Camera picture (shaky when the signal is poor).
	UTexture* Picture = M->GetFeedTexture();
	if (Picture && Signal > 0.05f)
	{
		const float Shake = Signal < 0.5f ? FMath::FRandRange(-8.0f, 8.0f) * (0.5f - Signal) : 0.0f;
		Canvas->K2_DrawTexture(Picture, FVector2D(Shake, 0.0f), FVector2D(W, H), FVector2D::ZeroVector, FVector2D::UnitVector, Style.Tint, BLEND_Opaque);
	}

	// 2. Static: specks, and torn bands when the signal is weak. A machine without camera shows snow.
	const float Static = FMath::Clamp(Picture ? Style.BaseStatic + FMath::Pow(1.0f - Signal, 1.6f) : 0.45f, 0.0f, 1.0f);
	const int32 Specks = FMath::RoundToInt(Static * 900.0f);
	for (int32 Index = 0; Index < Specks; ++Index)
	{
		const float Grey = FMath::FRand();
		RemoteFeedDraw::Rect(Canvas, FMath::FRand() * W, FMath::FRand() * H, 1.0f + FMath::FRand() * 2.0f, 1.0f + FMath::FRand(),
			FLinearColor(Grey, Grey, Grey, 0.35f + 0.5f * Static));
	}
	if (Signal < 0.6f)
	{
		const int32 Bands = FMath::RoundToInt((0.6f - Signal) * 10.0f);
		for (int32 Index = 0; Index < Bands; ++Index)
		{
			const float Grey = FMath::FRandRange(0.2f, 0.9f);
			RemoteFeedDraw::Rect(Canvas, 0.0f, FMath::FRand() * H, W, FMath::FRandRange(1.0f, 6.0f), FLinearColor(Grey, Grey, Grey, 0.25f));
		}
	}

	// 3. Scanlines.
	if (Style.ScanlineSpacing > 0 && Style.ScanlineOpacity > 0.0f)
	{
		for (float Y = 0.0f; Y < H; Y += float(Style.ScanlineSpacing))
		{
			RemoteFeedDraw::Rect(Canvas, 0.0f, Y, W, 1.0f, FLinearColor(0.0f, 0.0f, 0.0f, Style.ScanlineOpacity));
		}
	}

	// 4. Marks from scans, projected through the machine's camera.
	FVector ViewLocation;
	FRotator ViewRotation;
	float FOV = 90.0f;
	M->GetViewPoint(ViewLocation, ViewRotation, FOV);
	if (Picture && Signal > 0.05f)
	{
		if (URemoteOperationSubsystem* Subsystem = URemoteOperationSubsystem::Get(this))
		{
			const float Focal = (W * 0.5f) / FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(FOV, 10.0f, 170.0f) * 0.5f));
			for (const FRemoteMark& Mark : Subsystem->GetMarks())
			{
				const AActor* Actor = Mark.Actor.Get();
				if (!Actor)
				{
					continue;
				}
				const FVector Local = ViewRotation.UnrotateVector(Actor->GetActorLocation() - ViewLocation);
				if (Local.X < 10.0f)
				{
					continue;
				}
				const float SX = W * 0.5f + Local.Y / Local.X * Focal;
				const float SY = H * 0.5f - Local.Z / Local.X * Focal;
				if (SX < -40.0f || SX > W + 40.0f || SY < -40.0f || SY > H + 40.0f)
				{
					continue;
				}
				const float Half = FMath::Clamp(4000.0f / Local.X, 10.0f, 60.0f) * H / 480.0f;
				const FLinearColor Color = Mark.bThreat ? Style.WarningColor : Style.OsdColor;
				RemoteFeedDraw::Brackets(Canvas, SX, SY, Half, Half * 0.5f, Color);
				RemoteFeedDraw::Text(Canvas, Font, FString::Printf(TEXT("%.0f m"), Local.Size() / 100.0f), SX, SY + Half + 2.0f, TextScale * 0.8f, Color, false, true);
			}
		}
	}

	// 5. On-screen display.
	const FLinearColor Osd = Style.OsdColor;
	const FLinearColor Warn = Style.WarningColor;

	RemoteFeedDraw::Text(Canvas, Font, M->GetMachineName().ToString().ToUpper(), Margin, Margin, TextScale, Osd);
	const int32 Seconds = FMath::FloorToInt(Now);
	const FString Clock = FString::Printf(TEXT("REC  %02d:%02d:%02d"), (Seconds / 3600) % 24, (Seconds / 60) % 60, Seconds % 60);
	RemoteFeedDraw::Text(Canvas, Font, Clock, W - Margin, Margin, TextScale, Osd, true);
	if (bBlink && Font)
	{
		float ClockW = 0.0f;
		float ClockH = 0.0f;
		Canvas->TextSize(Font, Clock, ClockW, ClockH, TextScale, TextScale);
		const float Dot = ClockH * 0.45f;
		RemoteFeedDraw::Rect(Canvas, W - Margin - ClockW - Dot * 1.8f, Margin + (ClockH - Dot) * 0.5f, Dot, Dot, Warn);
	}

	// Crosshair.
	if (Picture)
	{
		const float C = 10.0f * H / 480.0f;
		Canvas->K2_DrawLine(FVector2D(W * 0.5f - C, H * 0.5f), FVector2D(W * 0.5f - C * 0.4f, H * 0.5f), 1.0f, Osd);
		Canvas->K2_DrawLine(FVector2D(W * 0.5f + C * 0.4f, H * 0.5f), FVector2D(W * 0.5f + C, H * 0.5f), 1.0f, Osd);
		Canvas->K2_DrawLine(FVector2D(W * 0.5f, H * 0.5f - C), FVector2D(W * 0.5f, H * 0.5f - C * 0.4f), 1.0f, Osd);
		Canvas->K2_DrawLine(FVector2D(W * 0.5f, H * 0.5f + C * 0.4f), FVector2D(W * 0.5f, H * 0.5f + C), 1.0f, Osd);
	}

	// Battery and signal (bottom left).
	const float Battery = M->GetBattery();
	const bool bLowBattery = M->BatterySeconds > 0.0f && Battery < M->LowBattery;
	float Y = H - Margin - Line * 2.0f;
	RemoteFeedDraw::Text(Canvas, Font, FString::Printf(TEXT("BAT %3d%%"), FMath::RoundToInt(Battery * 100.0f)), Margin, Y, TextScale, bLowBattery ? Warn : Osd);
	const float BarX = Margin + 110.0f * TextScale;
	const float BarW = 90.0f * TextScale;
	RemoteFeedDraw::Rect(Canvas, BarX, Y + Line * 0.25f, BarW, Line * 0.45f, FLinearColor(Osd.R, Osd.G, Osd.B, 0.2f));
	RemoteFeedDraw::Rect(Canvas, BarX, Y + Line * 0.25f, BarW * Battery, Line * 0.45f, bLowBattery ? Warn : Osd);

	Y += Line;
	RemoteFeedDraw::Text(Canvas, Font, TEXT("SIG"), Margin, Y, TextScale, Signal < 0.35f ? Warn : Osd);
	const int32 Bars = FMath::CeilToInt(Signal * 4.0f - KINDA_SMALL_NUMBER);
	for (int32 Bar = 0; Bar < 4; ++Bar)
	{
		const float BH = Line * (0.25f + 0.18f * Bar);
		const FLinearColor Color = Bar < Bars ? (Signal < 0.35f ? Warn : Osd) : FLinearColor(Osd.R, Osd.G, Osd.B, 0.2f);
		RemoteFeedDraw::Rect(Canvas, BarX + Bar * 10.0f * TextScale, Y + Line * 0.8f - BH, 7.0f * TextScale, BH, Color);
	}

	// Integrity, if damaged.
	if (M->MaxIntegrity > 0.0f && M->GetIntegrity01() < 0.999f)
	{
		RemoteFeedDraw::Text(Canvas, Font, FString::Printf(TEXT("DMG %3d%%"), FMath::RoundToInt((1.0f - M->GetIntegrity01()) * 100.0f)),
			BarX + BarW + 20.0f * TextScale, Y, TextScale, Warn);
	}

	// Warnings (centre).
	FString Warning;
	if (!Picture)
	{
		Warning = GameText::Get(TEXT("RemoteOperation.Osd.NoVideo"), LOCTEXT("Osd.NoVideo", "NO VIDEO - DRIVE BY SIGHT")).ToString();
	}
	else if (Signal <= 0.0f)
	{
		Warning = GameText::Get(TEXT("RemoteOperation.Osd.SignalLost"), LOCTEXT("Osd.SignalLost", "SIGNAL LOST")).ToString();
	}
	else if (Signal < 0.35f)
	{
		Warning = bBlink ? GameText::Get(TEXT("RemoteOperation.Osd.SignalWeak"), LOCTEXT("Osd.SignalWeak", "WEAK SIGNAL")).ToString() : FString();
	}
	else if (bLowBattery)
	{
		Warning = bBlink ? GameText::Get(TEXT("RemoteOperation.Osd.BatteryLow"), LOCTEXT("Osd.BatteryLow", "LOW BATTERY")).ToString() : FString();
	}
	RemoteFeedDraw::Text(Canvas, Font, Warning, W * 0.5f, H * 0.28f, TextScale * 1.2f, Warn, false, true);

	// Abilities: status lines above the key list, then the keys.
	float StatusY = H - Margin - Line * 3.6f;
	FString Keys;
	for (const URemoteAbility* Ability : M->Abilities)
	{
		if (!Ability)
		{
			continue;
		}
		const FString Key = RemoteFeedDraw::KeyName(Ability);
		const FText Status = Ability->GetStatusText();
		if (!Status.IsEmpty())
		{
			RemoteFeedDraw::Text(Canvas, Font, FString::Printf(TEXT("[%s] %s"), *Key, *Status.ToString()), W * 0.5f, StatusY, TextScale, Osd, false, true);
			StatusY -= Line;
		}
		const bool bUsable = !Ability->bScreenViewOnly || View == ERemoteView::Screen;
		if (bUsable)
		{
			Keys += FString::Printf(TEXT("%s[%s] %s%s   "), Ability->IsActive() ? TEXT(">") : TEXT(""), *Key,
				*Ability->GetLabel().ToString(), Ability->IsActive() ? TEXT("<") : TEXT(""));
		}
	}
	RemoteFeedDraw::Text(Canvas, Font, Keys.TrimEnd(), W - Margin, H - Margin - Line, TextScale * 0.8f, Osd, true);
}

#undef LOCTEXT_NAMESPACE
