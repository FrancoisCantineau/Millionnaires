#include "CombatSaveGuard.h"

#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/GameInstance.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UCombatSaveGuard::Initialize(FSubsystemCollectionBase& Collection)
{
	USaveFrameworkSubsystem* Saves = Collection.InitializeDependency<USaveFrameworkSubsystem>();
	Super::Initialize(Collection);
	if (Saves)
	{
		QueryHandle = Saves->OnQuerySaveAllowed.AddUObject(this, &UCombatSaveGuard::HandleQuery);
	}
}

void UCombatSaveGuard::Deinitialize()
{
	if (USaveFrameworkSubsystem* Saves = GetGameInstance() ? GetGameInstance()->GetSubsystem<USaveFrameworkSubsystem>() : nullptr)
	{
		Saves->OnQuerySaveAllowed.Remove(QueryHandle);
	}
	Super::Deinitialize();
}

void UCombatSaveGuard::HandleQuery(FString& OutRefusal) const
{
	const APlayerController* PC = GetGameInstance()->GetFirstLocalPlayerController();
	float Current = 0.f;
	float Max = 0.f;
	if (PC && UHealthLibrary::GetHealth(PC->GetPawn(), Current, Max) && Max > 0.f && Current <= 0.f)
	{
		OutRefusal = TEXT("the player is dying");
	}
}
