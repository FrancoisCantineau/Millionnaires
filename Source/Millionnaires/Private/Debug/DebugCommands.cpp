// Console commands for testing in game. Not compiled in Shipping builds.

#include "Millionnaires.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "FunctionLibrary/HealthLibrary.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace MillionnairesDebug
{
	static APawn* GetPlayerPawn()
	{
		if (!GEngine || !GEngine->GameViewport)
		{
			return nullptr;
		}

		UWorld* World = GEngine->GetWorldFromContextObject(GEngine->GameViewport, EGetWorldErrorMode::LogAndReturnNull);
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		return PC ? PC->GetPawn() : nullptr;
	}

	static void ChangePlayerHealth(const TArray<FString>& Args, float DefaultAmount, float Sign)
	{
		APawn* Pawn = GetPlayerPawn();
		float Before = 0.f;
		float Max = 0.f;
		if (!Pawn || !UHealthLibrary::GetHealth(Pawn, Before, Max))
		{
			UE_LOG(LogMillionnaires, Warning, TEXT("[Debug] No player pawn with GAS health."));
			return;
		}

		const float Amount = Args.Num() > 0 ? FCString::Atof(*Args[0]) : DefaultAmount;
		UHealthLibrary::ModifyHealth(Pawn, Sign * Amount);

		float After = 0.f;
		UHealthLibrary::GetHealth(Pawn, After, Max);
		UE_LOG(LogMillionnaires, Warning, TEXT("[Debug] Player health %.1f -> %.1f / %.1f"), Before, After, Max);
	}
}

static FAutoConsoleCommand CCmdDamage(
	TEXT("test.damage"),
	TEXT("test.damage [amount=20] : removes health from the player (GAS)."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		MillionnairesDebug::ChangePlayerHealth(Args, 20.f, -1.f);
	}));

static FAutoConsoleCommand CCmdHeal(
	TEXT("test.heal"),
	TEXT("test.heal [amount=20] : gives health back to the player (GAS)."),
	FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
	{
		MillionnairesDebug::ChangePlayerHealth(Args, 20.f, 1.f);
	}));

#endif
