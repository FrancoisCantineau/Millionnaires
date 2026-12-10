#include "Actors/ShipScreenActor.h"

#include "Blueprint/UserWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "ContextComponent.h"
#include "Data/ContextStructData.h"
#include "TimerManager.h"

AShipScreenActor::AShipScreenActor()
{
	PrimaryActorTick.bCanEverTick = false;

	ScreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScreenMesh"));
	RootComponent = ScreenMesh;

	CameraViewPoint = CreateDefaultSubobject<USceneComponent>(TEXT("CameraViewPoint"));
	CameraViewPoint->SetupAttachment(RootComponent);

	WidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("WidgetComponent"));
	WidgetComponent->SetupAttachment(RootComponent);
	WidgetComponent->SetWidgetSpace(EWidgetSpace::World);
	WidgetComponent->SetDrawSize(FVector2D(512.f, 256.f));
}

void AShipScreenActor::BeginPlay()
{
	Super::BeginPlay();

	if (ResolutionScale > 1.f)
	{
		WidgetComponent->SetDrawSize(WidgetComponent->GetDrawSize() * ResolutionScale);
		FVector Scale = WidgetComponent->GetRelativeScale3D();
		// The widget lies in the component's Y-Z plane: shrink only that face.
		Scale.Y /= ResolutionScale;
		Scale.Z /= ResolutionScale;
		WidgetComponent->SetRelativeScale3D(Scale);
	}

	if (DefaultWidgetClass)
	{
		GetWorldTimerManager().SetTimer(WidgetInitTimer, this, &AShipScreenActor::InitDefaultWidget, FMath::Max(WidgetInitDelay, 0.01f), false);
	}
}

void AShipScreenActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(WidgetInitTimer);
	Super::EndPlay(EndPlayReason);
}

void AShipScreenActor::InitDefaultWidget()
{
	WidgetComponent->SetWidgetClass(DefaultWidgetClass);
	WidgetComponent->InitWidget();
}

void AShipScreenActor::Interact_Implementation(AActor* Interactor)
{
	UContextComponent* Contexts = Interactor ? Interactor->FindComponentByClass<UContextComponent>() : nullptr;
	if (!Contexts || !ContextDataAsset)
	{
		return;
	}

	FActiveContext Context;
	Context.Definition = ContextDataAsset;
	Context.Source = this;
	Context.ViewTarget = this;
	Context.SnapTarget = CameraViewPoint;
	Context.InteractionPoint = WidgetComponent;
	Context.LookTarget = WidgetComponent;
	// The context's input mapping comes back here, then goes to the widget (see HandleInput).
	Context.InputReceiver = this;
	Contexts->AddContext(Context);
}

FText AShipScreenActor::GetInteractionDisplayName_Implementation() const
{
	return IInteractionInterface::GetInteractionDisplayName_Implementation();
}

void AShipScreenActor::SetScreenWidget(UUserWidget* InWidget)
{
	if (InWidget)
	{
		WidgetComponent->SetWidget(InWidget);
	}
}

UUserWidget* AShipScreenActor::GetScreenWidget() const
{
	return WidgetComponent ? WidgetComponent->GetUserWidgetObject() : nullptr;
}

void AShipScreenActor::HandleInput_Implementation(FGameplayTag Tag, const FInputActionValue& Value, ETriggerEvent TriggerEvent)
{
	UUserWidget* Widget = GetScreenWidget();
	if (Widget && Widget->GetClass()->ImplementsInterface(UInputReceiverInterface::StaticClass()))
	{
		IInputReceiverInterface::Execute_HandleInput(Widget, Tag, Value, TriggerEvent);
	}
}
