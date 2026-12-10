#include "PassageDoorInterface.h"

#include "GameFramework/Actor.h"
#include "PassagesLog.h"

namespace
{
	/** Calls a parameterless UFUNCTION by name (soft link: no dependency on the door's plugin). */
	bool CallByName(AActor* Door, const FName FunctionName)
	{
		UFunction* Function = Door ? Door->FindFunction(FunctionName) : nullptr;
		if (!Function || Function->NumParms != 0)
		{
			return false;
		}
		Door->ProcessEvent(Function, nullptr);
		return true;
	}
}

bool IPassageDoorInterface::OpenDoor(AActor* Door)
{
	if (!Door)
	{
		return false;
	}
	if (Door->Implements<UPassageDoorInterface>())
	{
		Execute_OpenPassageDoor(Door);
		return true;
	}
	if (!CallByName(Door, TEXT("Open")))
	{
		UE_LOG(LogPassages, Warning, TEXT("%s is not a door a passage can open (no PassageDoorInterface, no Open function)."), *Door->GetName());
		return false;
	}
	return true;
}

bool IPassageDoorInterface::CloseDoor(AActor* Door)
{
	if (!Door)
	{
		return false;
	}
	if (Door->Implements<UPassageDoorInterface>())
	{
		Execute_ClosePassageDoor(Door);
		return true;
	}
	return CallByName(Door, TEXT("Close"));
}
