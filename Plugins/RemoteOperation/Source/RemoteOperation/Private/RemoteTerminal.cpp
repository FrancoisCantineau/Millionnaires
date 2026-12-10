#include "RemoteTerminal.h"

#include "RemoteLinkPortComponent.h"
#include "RemoteOperableComponent.h"
#include "RemoteOperationModule.h"
#include "RemoteOperatorComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Text/GameTextSettings.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RemoteOperation"

ARemoteTerminal::ARemoteTerminal()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 60 x 80 x 110 cm console, front face towards +X.
	Console = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Console"));
	Console->SetupAttachment(Root);
	Console->SetRelativeLocation(FVector(0.0f, 0.0f, 55.0f));
	Console->SetRelativeScale3D(FVector(0.6f, 0.8f, 1.1f));

	// 56 x 42 cm screen just in front of the console.
	Screen = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Screen"));
	Screen->SetupAttachment(Root);
	Screen->SetRelativeLocation(FVector(30.6f, 0.0f, 85.0f));
	Screen->SetRelativeScale3D(FVector(0.01f, 0.56f, 0.42f));
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	if (CubeMesh.Succeeded())
	{
		Console->SetStaticMesh(CubeMesh.Object);
		Screen->SetStaticMesh(CubeMesh.Object);
	}

	Port = CreateDefaultSubobject<URemoteLinkPortComponent>(TEXT("Port"));
	Port->SetupAttachment(Root);
	Port->SetRelativeLocation(FVector(31.0f, 32.0f, 60.0f));

	// Leaning over the screen.
	ViewCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCamera"));
	ViewCamera->SetupAttachment(Root);
	ViewCamera->SetRelativeLocation(FVector(78.0f, 0.0f, 92.0f));
	ViewCamera->SetRelativeRotation(FRotator(-6.0f, 180.0f, 0.0f));
	ViewCamera->FieldOfView = 55.0f;
	ViewCamera->bConstrainAspectRatio = false;
}

void ARemoteTerminal::BeginPlay()
{
	Super::BeginPlay();
	if (Screen && ScreenMaterial)
	{
		Screen->SetMaterial(ScreenMaterialIndex, ScreenMaterial);
	}
	if (Port)
	{
		Port->SetScreen(Screen, ScreenMaterialIndex, ScreenTextureParameter, ViewCamera);
		Port->ShowOnScreen(nullptr);
	}
}

void ARemoteTerminal::Interact_Implementation(AActor* Interactor)
{
	URemoteOperatorComponent* Operator = Interactor ? Interactor->FindComponentByClass<URemoteOperatorComponent>() : nullptr;
	if (!Operator || Operator->IsOperating())
	{
		return;
	}
	FText Why;
	if (!Operator->PlugInto(Port, Why))
	{
		UE_LOG(LogRemoteOperation, Log, TEXT("%s: cannot plug in: %s"), *GetName(), *Why.ToString());
	}
}

FText ARemoteTerminal::GetInteractionDisplayName_Implementation() const
{
	const FText Name = TerminalName.IsEmpty()
		? GameText::Get(TEXT("RemoteOperation.Terminal.Name"), LOCTEXT("Terminal.Name", "remote control station"))
		: TerminalName;

	// The prompt explains why plugging in would fail, for the local player.
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	if (Port && Pawn)
	{
		if (!Port->bPowered)
		{
			return FText::Format(GameText::Get(TEXT("RemoteOperation.Terminal.NoPower"), LOCTEXT("Terminal.NoPower", "{0} (no power)")), Name);
		}
		if (Port->bRequiresController && !URemoteOperatorComponent::HasControllerItem(Pawn, Port->ControllerItemCategory))
		{
			return FText::Format(GameText::Get(TEXT("RemoteOperation.Terminal.NeedController"), LOCTEXT("Terminal.NeedController", "{0} (a controller is needed)")), Name);
		}
		if (Port->GetLinkableMachines().Num() == 0)
		{
			return FText::Format(GameText::Get(TEXT("RemoteOperation.Terminal.NoMachine"), LOCTEXT("Terminal.NoMachine", "{0} (no machine answers)")), Name);
		}
	}
	return FText::Format(GameText::Get(TEXT("RemoteOperation.Terminal.Plug"), LOCTEXT("Terminal.Plug", "Plug the controller into the {0}")), Name);
}

#undef LOCTEXT_NAMESPACE
