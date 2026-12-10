#include "CrewRelayStart.h"

#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ACrewRelayStart::ACrewRelayStart()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
		Arrow->ArrowColor = FColor(80, 160, 255);
	}
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
	}
#endif
}

ACrewRelayStart* ACrewRelayStart::FindBest(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	ACrewRelayStart* Best = nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ACrewRelayStart> It(World); It; ++It)
	{
		if (It->bEnabled && (!Best || It->Priority > Best->Priority))
		{
			Best = *It;
		}
	}
	return Best;
}
