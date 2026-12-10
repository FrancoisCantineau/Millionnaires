#include "CrewRescueSite.h"

#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ACrewRescueSite::ACrewRescueSite()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
		Sprite->bIsScreenSizeScaled = true;
	}
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->ArrowColor = FColor(80, 200, 255);
	}
#endif
}

FName ACrewRescueSite::GetSiteId() const
{
	return SiteId.IsNone() ? FName(*UWorld::RemovePIEPrefix(GetPathName())) : SiteId;
}

TArray<AActor*> ACrewRescueSite::GatherKeyContainers() const
{
	TArray<AActor*> Result;
	for (const TSoftObjectPtr<AActor>& Soft : KeyContainers)
	{
		if (AActor* Actor = Soft.Get())
		{
			Result.AddUnique(Actor);
		}
	}
	if (KeySearchRadius > 0.f && !KeyContainerActorTag.IsNone())
	{
		const float RadiusSq = FMath::Square(KeySearchRadius);
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* Actor = *It;
			if (Actor && Actor->ActorHasTag(KeyContainerActorTag)
				&& FVector::DistSquared(Actor->GetActorLocation(), GetActorLocation()) <= RadiusSq)
			{
				Result.AddUnique(Actor);
			}
		}
	}
	return Result;
}
