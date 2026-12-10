#include "RemoteHeldController.h"

#include "CableComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ARemoteHeldController::ARemoteHeldController()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorEnableCollision(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 12 x 8 x 3 cm box.
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeScale3D(FVector(0.12f, 0.08f, 0.03f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(false);
	if (CubeMesh.Succeeded())
	{
		Body->SetStaticMesh(CubeMesh.Object);
	}

	StickPivot = CreateDefaultSubobject<USceneComponent>(TEXT("StickPivot"));
	StickPivot->SetupAttachment(Root);
	StickPivot->SetRelativeLocation(FVector(1.5f, 0.0f, 1.5f));

	// 1.2 cm thick, 5 cm tall stick standing on the pivot.
	Stick = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stick"));
	Stick->SetupAttachment(StickPivot);
	Stick->SetRelativeLocation(FVector(0.0f, 0.0f, 2.5f));
	Stick->SetRelativeScale3D(FVector(0.012f, 0.012f, 0.05f));
	Stick->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stick->SetCastShadow(false);
	if (CylinderMesh.Succeeded())
	{
		Stick->SetStaticMesh(CylinderMesh.Object);
	}

	Cable = CreateDefaultSubobject<UCableComponent>(TEXT("Cable"));
	Cable->SetupAttachment(Root);
	Cable->SetRelativeLocation(FVector(-6.0f, 0.0f, 0.0f));
	Cable->CableWidth = 0.6f;
	Cable->NumSegments = 16;
	Cable->CableLength = 100.0f;
	Cable->bAttachEnd = false;
	Cable->SetVisibility(false);
}

void ARemoteHeldController::AttachCableTo(USceneComponent* End)
{
	if (!Cable)
	{
		return;
	}
	if (!End)
	{
		Cable->bAttachEnd = false;
		Cable->SetVisibility(false);
		return;
	}
	Cable->SetAttachEndToComponent(End);
	Cable->EndLocation = FVector::ZeroVector;
	Cable->bAttachEnd = true;
	Cable->CableLength = FVector::Dist(Cable->GetComponentLocation(), End->GetComponentLocation()) + CableSlack;
	Cable->SetVisibility(true);
}

void ARemoteHeldController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	StickCurrent = FMath::Vector2DInterpTo(StickCurrent, StickTarget, DeltaSeconds, 18.0f);
	if (StickPivot)
	{
		// Forward pushes the top of the stick forward, right tilts it right.
		StickPivot->SetRelativeRotation(FRotator(-StickCurrent.Y * MaxTilt, 0.0f, StickCurrent.X * MaxTilt));
	}

	// The player turns and leans: keep the cable long enough, never taut.
	if (Cable && Cable->bAttachEnd)
	{
		if (const USceneComponent* End = Cable->GetAttachedComponent())
		{
			const float Wanted = FVector::Dist(Cable->GetComponentLocation(), End->GetComponentLocation()) + CableSlack;
			Cable->CableLength = FMath::Max(Cable->CableLength, Wanted);
		}
	}
}
