#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EndingsShipWorldBridge.generated.h"

/** PROJECT GLUE: "New game" at the end of the epilogue starts one with UMillionnaireSaveManager. Without it, the button is not there. */
UCLASS()
class ENDINGSSHIPWORLDBRIDGE_API UEndingsShipWorldBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandleNewGame(bool& bHandled) const;

	FDelegateHandle NewGameHandle;
};
