#include "RecoveryPoint.h"

#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ARecoveryPoint::ARecoveryPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->ArrowColor = FColor(80, 220, 120);
	}
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
	}
#endif
}

ARecoveryPoint* ARecoveryPoint::FindBest(const UObject* WorldContext, const FVector& From)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	ARecoveryPoint* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (TActorIterator<ARecoveryPoint> It(World); It; ++It)
	{
		ARecoveryPoint* Point = *It;
		if (!Point || !Point->bEnabled)
		{
			continue;
		}
		const double Distance = FVector::DistSquared(From, Point->GetActorLocation());
		if (!Best || Point->Priority > Best->Priority || (Point->Priority == Best->Priority && Distance < BestDistance))
		{
			Best = Point;
			BestDistance = Distance;
		}
	}
	return Best;
}

ARecoveryPoint* ARecoveryPoint::FindBodyDropPoint(const UObject* WorldContext, const FVector& Location, float Radius)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	ARecoveryPoint* Best = nullptr;
	double BestDistance = FMath::Square(static_cast<double>(Radius));
	for (TActorIterator<ARecoveryPoint> It(World); It; ++It)
	{
		if (!It->bEnabled || !It->bAcceptsBodies)
		{
			continue;
		}
		const double Distance = FVector::DistSquared(Location, It->GetActorLocation());
		if (Distance <= BestDistance)
		{
			Best = *It;
			BestDistance = Distance;
		}
	}
	return Best;
}
