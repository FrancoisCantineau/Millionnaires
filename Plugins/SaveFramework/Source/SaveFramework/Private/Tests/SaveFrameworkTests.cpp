#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/GlobalSaveableRegistrySubsystem.h"
#include "Core/SaveFrameworkSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Runtime/SaveFrameworkWorldState.h"
#include "StructUtils/InstancedStruct.h"

namespace SaveFrameworkTests
{
	static const FString Slot(TEXT("GameCheckSlot"));
	static const FName Key(TEXT("GameCheck"));

	/** A game instance with its empty world. This plugin depends on nothing: no GameTestWorld here. */
	struct FGame
	{
		UGameInstance* Instance = nullptr;
		USaveFrameworkSubsystem* Saves = nullptr;
		UGlobalSaveableRegistrySubsystem* Registry = nullptr;

		FGame()
		{
			// This name keeps the files of the test away from the player's: see GetFileSlot.
			Instance = NewObject<UGameInstance>(GEngine, UGameInstance::StaticClass(), MakeUniqueObjectName(GEngine, UGameInstance::StaticClass(), TEXT("GameTestInstance")));
			Instance->AddToRoot();
			Instance->InitializeStandalone();
			Saves = Instance->GetSubsystem<USaveFrameworkSubsystem>();
			Registry = Instance->GetSubsystem<UGlobalSaveableRegistrySubsystem>();
		}

		~FGame()
		{
			UWorld* World = Instance->GetWorld();
			Instance->Shutdown();
			if (World)
			{
				GEngine->DestroyWorldContext(World);
				World->DestroyWorld(/*bInformEngineOfWorld*/ false);
			}
			Instance->RemoveFromRoot();
		}

		/** The state of a system that is not there: kept from a save to the next. */
		void SetValue(double Value) const
		{
			FSaveableStatePatch State;
			State.bHasTransform = true;
			State.Transform.SetLocation(FVector(Value, 0.0, 0.0));
			Registry->SetPendingState(Key, FInstancedStruct::Make(State));
		}

		double GetValue() const
		{
			const FInstancedStruct* State = Registry->GetPendingStates().Find(Key);
			const FSaveableStatePatch* Patch = State ? State->GetPtr<FSaveableStatePatch>() : nullptr;
			return Patch ? Patch->Transform.GetLocation().X : -1.0;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckSaveFiles, "GameCheck.Save.Files",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FGameCheckSaveFiles::RunTest(const FString& Parameters)
{
	using namespace SaveFrameworkTests;
	{
		const FGame Game;
		if (!Game.Saves || !Game.Registry)
		{
			AddError(TEXT("The save systems are not there."));
			return false;
		}
		const FString File = Game.Saves->GetFileSlot(Slot);
		if (!TestTrue(TEXT("The tests write files of their own, never the player's"), File != Slot))
		{
			return false; // go no further: it could write over a real save
		}
		Game.Saves->DeleteSave(Slot);
		TestFalse(TEXT("No save at first"), Game.Saves->DoesSaveExist(Slot));

		Game.SetValue(1.0);
		Game.Saves->SaveGame(Slot);
		Game.SetValue(2.0);
		Game.Saves->SaveGame(Slot);
		TestTrue(TEXT("The save exists"), Game.Saves->DoesSaveExist(Slot));
		TestTrue(TEXT("In the file of the tests"), UGameplayStatics::DoesSaveGameExist(File, 0));
		TestFalse(TEXT("And not in the one of the player"), UGameplayStatics::DoesSaveGameExist(Slot, 0));

		FString Level;
		FDateTime Date;
		TestTrue(TEXT("Its date can be shown in a menu"), Game.Saves->GetSaveInfo(Slot, Level, Date) && (FDateTime::UtcNow() - Date).GetTotalMinutes() < 5.0);
	}

	// The game was closed, then opened again.
	const FGame Later;
	Later.Saves->LoadGame(Slot);
	TestEqual(TEXT("The last save comes back"), Later.GetValue(), 2.0, 0.001);

	Later.Registry->ClearPendingStates();
	UGameplayStatics::DeleteGameInSlot(Later.Saves->GetFileSlot(Slot), 0);
	Later.Saves->LoadGame(Slot);
	TestEqual(TEXT("Its file lost, the backup comes back"), Later.GetValue(), 1.0, 0.001);

	Later.Saves->DeleteSave(Slot);
	TestFalse(TEXT("Deleted, backup included"), Later.Saves->DoesSaveExist(Slot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameCheckSaveRefused, "GameCheck.Save.Refused",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)
bool FGameCheckSaveRefused::RunTest(const FString& Parameters)
{
	using namespace SaveFrameworkTests;
	const FGame Game;
	if (!Game.Saves || Game.Saves->GetFileSlot(Slot) == Slot)
	{
		return false;
	}
	Game.Saves->DeleteSave(Slot);
	const FDelegateHandle Refusal = Game.Saves->OnQuerySaveAllowed.AddLambda([](FString& OutRefusal) { OutRefusal = TEXT("test"); });
	Game.Saves->SaveGame(Slot);
	TestFalse(TEXT("Nothing is written when a system refuses"), Game.Saves->DoesSaveExist(Slot));
	Game.Saves->OnQuerySaveAllowed.Remove(Refusal);
	FString Why;
	TestTrue(TEXT("Allowed again afterwards"), Game.Saves->CanSaveNow(Why));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
