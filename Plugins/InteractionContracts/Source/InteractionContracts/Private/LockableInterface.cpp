#include "LockableInterface.h"

bool ILockableInterface::IsObjectLocked(const UObject* Object)
{
	return Object && Object->Implements<ULockableInterface>() && ILockableInterface::Execute_IsLockEngaged(Object);
}

void ILockableInterface::SetObjectLocked(UObject* Object, bool bLocked, AActor* LockInstigator)
{
	if (Object && Object->Implements<ULockableInterface>())
	{
		ILockableInterface::Execute_ApplyLockState(Object, bLocked, LockInstigator);
	}
}
