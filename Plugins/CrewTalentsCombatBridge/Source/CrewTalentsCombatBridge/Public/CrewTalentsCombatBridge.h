#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewTalentsCombatBridge.generated.h"

/**
 * PROJECT GLUE between CrewTalents and CombatCore: damage taken and healing of the player's crew member, for
 * weapons (UDamageStatic) as for bites, falls and medkits (UHealthLibrary::ChangeHealth).
 * Disable this plugin: a wound and a bandage are worth the same for everybody.
 */
UCLASS()
class CREWTALENTSCOMBATBRIDGE_API UCrewTalentsCombatBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	FDelegateHandle DamageHandle;
	FDelegateHandle HealthHandle;
};
