#pragma once

#include "CoreMinimal.h"
#include "Actions/GameplayActionBase.h"
#include "GameplayTagContainer.h"
#include "GameplayActions_Ship.generated.h"

class UIncidentDefinition;
class UMissionDefinition;

/** Starts an incident from its data asset in a zone (escalation, spread, alarms follow the definition). */
UCLASS(meta = (DisplayName = "Trigger Incident"))
class ORCHESTRATORSHIPBRIDGE_API UGameplayAction_TriggerIncident : public UGameplayActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident")
	TObjectPtr<UIncidentDefinition> Definition;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** -1 = whole zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident")
	int32 Floor = -1;

	virtual void Execute_Implementation(const FEventContext& Context) override;
#if WITH_EDITOR
	virtual FString GetEditorSummary() const override;
#endif
};

/** Resolves the incidents with this tag (empty = any) in this zone (empty = everywhere). */
UCLASS(meta = (DisplayName = "Resolve Incidents"))
class ORCHESTRATORSHIPBRIDGE_API UGameplayAction_ResolveIncidents : public UGameplayActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident")
	FGameplayTag IncidentTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Incident")
	bool bIncludeSubZones = true;

	virtual void Execute_Implementation(const FEventContext& Context) override;
#if WITH_EDITOR
	virtual FString GetEditorSummary() const override;
#endif
};

/** Cuts or restores the power of a zone. */
UCLASS(meta = (DisplayName = "Set Power"))
class ORCHESTRATORSHIPBRIDGE_API UGameplayAction_SetPower : public UGameplayActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power", meta = (Categories = "Zone"))
	FGameplayTag Zone;

	/** -1 = whole zone. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	int32 Floor = -1;

	/** False = cut, true = restore. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Power")
	bool bPowerOn = false;

	virtual void Execute_Implementation(const FEventContext& Context) override;
#if WITH_EDITOR
	virtual FString GetEditorSummary() const override;
#endif
};

/** Puts a mission on the dashboard (offer) or starts it right away. */
UCLASS(meta = (DisplayName = "Mission"))
class ORCHESTRATORSHIPBRIDGE_API UGameplayAction_Mission : public UGameplayActionBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	TObjectPtr<UMissionDefinition> Mission;

	/** False = offer on the dashboard, true = start now. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mission")
	bool bStartNow = false;

	virtual void Execute_Implementation(const FEventContext& Context) override;
#if WITH_EDITOR
	virtual FString GetEditorSummary() const override;
#endif
};
