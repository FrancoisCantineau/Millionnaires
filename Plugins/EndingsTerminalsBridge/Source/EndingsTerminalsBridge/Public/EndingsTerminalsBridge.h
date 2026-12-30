#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EndingsTerminalsBridge.generated.h"

class UTerminalCommandHandler;
class UTerminalSubsystem;

/** PROJECT GLUE: registers the commands of the final decision in the terminals. */
UCLASS()
class ENDINGSTERMINALSBRIDGE_API UEndingsTerminalsBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	TWeakObjectPtr<UTerminalSubsystem> BoundTerminals;

	UPROPERTY()
	TArray<TObjectPtr<UTerminalCommandHandler>> Handlers;
};
