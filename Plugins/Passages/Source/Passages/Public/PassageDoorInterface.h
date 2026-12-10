#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PassageDoorInterface.generated.h"

class AActor;

UINTERFACE(MinimalAPI, Blueprintable)
class UPassageDoorInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * A door that a passage drives (the landing doors of an elevator). Implement it on any door
 * actor, in C++ or Blueprint.
 * Doors that do not implement it still work if they have Blueprint-callable functions named
 * "Open" and "Close" without parameters (AShipDoor, most door Blueprints): see OpenDoor / CloseDoor.
 */
class PASSAGES_API IPassageDoorInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Passage Door")
	void OpenPassageDoor();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Passage Door")
	void ClosePassageDoor();

	/** Opens Door through the interface, else through its "Open" function. False if neither exists. */
	static bool OpenDoor(AActor* Door);

	/** Closes Door through the interface, else through its "Close" function. */
	static bool CloseDoor(AActor* Door);
};
