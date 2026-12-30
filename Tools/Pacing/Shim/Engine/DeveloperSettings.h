#pragma once
#include "CoreMinimal.h"
class UDeveloperSettings
{
public:
	virtual ~UDeveloperSettings() = default;
	virtual FName GetCategoryName() const { return FName(); }
};
