#pragma once

#include "CoreMinimal.h"
#include "EnvironmentQuery/EnvQueryContext.h"
#include "EnvironmentQuery/EnvQueryTest.h"
#include "CreatureEnvQuery.generated.h"

/** EQS context: the first player's pawn. */
UCLASS(meta = (DisplayName = "Player Pawn"))
class CREATUREAI_API UEnvQueryContext_PlayerPawn : public UEnvQueryContext
{
	GENERATED_BODY()

public:
	virtual void ProvideContext(FEnvQueryInstance& QueryInstance, FEnvQueryContextData& ContextData) const override;
};

/** EQS test: light (lux) at each point, at chest height, from Light Sense. Filter or score
 *  (prefer low values for dark spots). */
UCLASS(meta = (DisplayName = "Light Level (Light Sense)"))
class CREATUREAI_API UEnvQueryTest_LightLevel : public UEnvQueryTest
{
	GENERATED_BODY()

public:
	UEnvQueryTest_LightLevel(const FObjectInitializer& ObjectInitializer);

	/** Height above the item where light is measured. */
	UPROPERTY(EditDefaultsOnly, Category = "Light")
	float SampleHeight = 100.0f;

protected:
	virtual void RunTest(FEnvQueryInstance& QueryInstance) const override;
	virtual FText GetDescriptionTitle() const override;
};

/** EQS test (bool): could the viewer (player) make out a creature standing at the item? Camera
 *  view, walls and light. Filter with "bool match = false" for hidden spots. */
UCLASS(meta = (DisplayName = "Visible To Player (view + light)"))
class CREATUREAI_API UEnvQueryTest_VisibleToPlayer : public UEnvQueryTest
{
	GENERATED_BODY()

public:
	UEnvQueryTest_VisibleToPlayer(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditDefaultsOnly, Category = "Visibility")
	TSubclassOf<UEnvQueryContext> Viewer;

	UPROPERTY(EditDefaultsOnly, Category = "Visibility")
	float NoticeIlluminance = 0.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Visibility")
	float NoticeDistanceInDark = 300.0f;

	/** Only walls count (the viewer could turn around). */
	UPROPERTY(EditDefaultsOnly, Category = "Visibility")
	bool bWallsOnly = false;

protected:
	virtual void RunTest(FEnvQueryInstance& QueryInstance) const override;
	virtual FText GetDescriptionTitle() const override;
};
