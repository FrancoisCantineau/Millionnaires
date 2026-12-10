#include "AI/CreatureEnvQuery.h"
#include "CreatureSpotFinder.h"
#include "LightSenseLibrary.h"

#include "EnvironmentQuery/Items/EnvQueryItemType_Actor.h"
#include "EnvironmentQuery/Items/EnvQueryItemType_VectorBase.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

void UEnvQueryContext_PlayerPawn::ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const
{
	const UObject* Owner = QueryInstance.Owner.Get();
	if (APawn* Player = Owner ? UGameplayStatics::GetPlayerPawn(Owner, 0) : nullptr)
	{
		UEnvQueryItemType_Actor::SetContextHelper(ContextData, Player);
	}
}

// --- Light level -----------------------------------------------------------------------------

UEnvQueryTest_LightLevel::UEnvQueryTest_LightLevel(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Cost = EEnvTestCost::High;
	ValidItemType = UEnvQueryItemType_VectorBase::StaticClass();
	SetWorkOnFloatValues(true);
}

void UEnvQueryTest_LightLevel::RunTest(FEnvQueryInstance& QueryInstance) const
{
	UObject* Owner = QueryInstance.Owner.Get();
	if (!Owner)
	{
		return;
	}

	FloatValueMin.BindData(Owner, QueryInstance.QueryID);
	FloatValueMax.BindData(Owner, QueryInstance.QueryID);
	const float MinThreshold = FloatValueMin.GetValue();
	const float MaxThreshold = FloatValueMax.GetValue();

	AActor* Querier = Cast<AActor>(Owner);
	if (!Querier)
	{
		if (const AController* Controller = Cast<AController>(Owner))
		{
			Querier = Controller->GetPawn();
		}
	}

	for (FEnvQueryInstance::ItemIterator It(this, QueryInstance); It; ++It)
	{
		const FVector Location = GetItemLocation(QueryInstance, It.GetIndex()) + FVector(0.0f, 0.0f, SampleHeight);
		const float Lux = ULightSenseLibrary::GetIlluminanceAt(Owner, Location, Querier);
		It.SetScore(TestPurpose, FilterType, Lux, MinThreshold, MaxThreshold);
	}
}

FText UEnvQueryTest_LightLevel::GetDescriptionTitle() const
{
	return FText::FromString(TEXT("Light level (lux)"));
}

// --- Visible to player -----------------------------------------------------------------------

UEnvQueryTest_VisibleToPlayer::UEnvQueryTest_VisibleToPlayer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Cost = EEnvTestCost::High;
	ValidItemType = UEnvQueryItemType_VectorBase::StaticClass();
	SetWorkOnFloatValues(false);
	Viewer = UEnvQueryContext_PlayerPawn::StaticClass();
}

void UEnvQueryTest_VisibleToPlayer::RunTest(FEnvQueryInstance& QueryInstance) const
{
	UObject* Owner = QueryInstance.Owner.Get();
	if (!Owner)
	{
		return;
	}

	BoolValue.BindData(Owner, QueryInstance.QueryID);
	const bool bWantsVisible = BoolValue.GetValue();

	TArray<AActor*> Viewers;
	if (!QueryInstance.PrepareContext(Viewer, Viewers) || Viewers.Num() == 0)
	{
		return;
	}

	AActor* Querier = Cast<AActor>(Owner);
	if (const AController* Controller = Cast<AController>(Owner))
	{
		Querier = Controller->GetPawn();
	}

	for (FEnvQueryInstance::ItemIterator It(this, QueryInstance); It; ++It)
	{
		const FVector Location = GetItemLocation(QueryInstance, It.GetIndex());
		bool bVisible = false;
		for (AActor* ViewerActor : Viewers)
		{
			if (UCreatureSpotFinder::CouldViewerNoticeAt(Owner, ViewerActor, Location, Querier, NoticeIlluminance, NoticeDistanceInDark, bWallsOnly))
			{
				bVisible = true;
				break;
			}
		}
		It.SetScore(TestPurpose, FilterType, bVisible, bWantsVisible);
	}
}

FText UEnvQueryTest_VisibleToPlayer::GetDescriptionTitle() const
{
	return FText::FromString(TEXT("Visible to player (view + light)"));
}
