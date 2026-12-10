#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ServiceTask.h"
#include "ServiceTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "ServiceZoneBridge.generated.h"

/**
 * PROJECT GLUE between ServiceAutomata and ZoneResources: tells the automata which zone a place
 * is in (the Zone Volumes of ZoneResources), for robots with Track Zone From Location.
 * Disable this plugin and robots keep their fixed Power Zone.
 */
UCLASS()
class SERVICEZONEBRIDGE_API UServiceZoneBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};

/**
 * Step: takes Amount of Resource from the zone's stocks. Fails (with a line) when the zone has
 * not enough: put it before Give Item / Apply Consumable so an empty kitchen means no coffee.
 * Zone: Zone if set, else the automaton's Power Zone, else the zone it stands in.
 */
UCLASS(meta = (DisplayName = "Take Zone Resource"))
class SERVICEZONEBRIDGE_API UServiceTask_TakeZoneResource : public UServiceTask
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (Categories = "Resource"))
	FGameplayTag Resource;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (ClampMin = "0.0"))
	float Amount = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** Also takes from the zone's child zones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	bool bIncludeChildZones = true;

	/** Said when the zone is out of it ("The coffee is finished, sir."). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task")
	TArray<FServiceLine> EmptyLines;

	virtual EServiceTaskStatus StartTask_Implementation(UServiceAutomatonComponent* Automaton, AActor* Requester) override;
	virtual FString Describe() const override;
};
