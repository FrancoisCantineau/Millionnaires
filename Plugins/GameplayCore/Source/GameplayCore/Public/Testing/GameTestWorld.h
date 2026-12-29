#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Misc/AutomationTest.h"
#include "Templates/Function.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

class APawn;
class APlayerController;
class UGameplayEventBus;
struct FEventContext;

/**
 * What the automation tests of every plugin share: a small game of their own, without a level, a player
 * at the keyboard or a save.
 *
 * Tests live in their plugin (Private/Tests/<Plugin>Tests.cpp) and leave with it. Their names start with
 * "GameCheck.<Plugin>.", so that one command runs them all:  Automation RunTests GameCheck
 */
namespace GameTest
{
	/** Flags of every test: in the editor and in a development build, run by hand or by the runner. */
	constexpr auto Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;

	/** Start of the name of the game instance of a test. The SaveFramework looks for it, to keep the
	 *  files of the tests away from the player's (USaveFrameworkSubsystem::GetFileSlot). */
	inline const TCHAR* InstanceName = TEXT("GameTestInstance");
}

/** Data assets made by a test. Kept until this goes away: longer than a world, to load a save in a second one. */
class FGameTestObjects
{
public:
	template <class T>
	T* Make()
	{
		T* Object = NewObject<T>(GetTransientPackage());
		Kept.Emplace(Object);
		return Object;
	}

private:
	TArray<TStrongObjectPtr<UObject>> Kept;
};

/**
 * A world of type Game with its own game instance, so with every subsystem of the enabled plugins, and
 * nothing in it. Time only goes on when Tick says so.
 *
 *   FGameTestWorld Test;              // the subsystems exist, the game has not begun
 *   if (!Test.Begin(*this)) { return false; }
 *   UMyThing* Thing = Test.World<UMyThing>();
 *   Test.Tick(2.f);
 *
 * Other plugins live in it too: only check what the test itself caused.
 */
class GAMEPLAYCORE_API FGameTestWorld
{
public:
	FGameTestWorld();
	~FGameTestWorld();
	UE_NONCOPYABLE(FGameTestWorld);

	/** Begins play. False, and an error on the test, if the world could not be made. */
	bool Begin(FAutomationTestBase& Test);

	/** Lets the game run for Seconds, in frames of Step (0.4 at most: the engine cuts longer ones). */
	void Tick(float Seconds, float Step = 0.05f);

	/** Jumps on the game clock, then a few frames for what waited on it. */
	void PassTime(double GameSeconds);

	/** A player controller with a pawn that stays where it is put (no gravity). */
	APawn* AddPlayer(const FVector& Location = FVector::ZeroVector);
	APlayerController* GetPlayer() const;

	/** An actor, set up before its BeginPlay. */
	template <class T>
	T* Spawn(const FVector& Location, TFunctionRef<void(T&)> Setup)
	{
		const FTransform Where(Location);
		T* Actor = GameWorld ? GameWorld->SpawnActorDeferred<T>(T::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
		if (Actor)
		{
			Setup(*Actor);
			Actor->FinishSpawning(Where);
		}
		return Actor;
	}

	template <class T>
	T* Spawn(const FVector& Location = FVector::ZeroVector)
	{
		return Spawn<T>(Location, [](T&) {});
	}

	/** One more component on an actor, in play or not yet, set up before its BeginPlay. */
	template <class T>
	static T* AddComponent(AActor& Actor, TFunctionRef<void(T&)> Setup)
	{
		T* Component = NewObject<T>(&Actor);
		Setup(*Component);
		Component->RegisterComponent();
		return Component;
	}

	/** Subsystem of the level. */
	template <class T>
	T* World() const { return GameWorld ? GameWorld->GetSubsystem<T>() : nullptr; }

	/** Subsystem of the whole game. */
	template <class T>
	T* Game() const { return GameInstance ? GameInstance->GetSubsystem<T>() : nullptr; }

	UWorld* GetWorld() const { return GameWorld; }
	UGameInstance* GetGameInstance() const { return GameInstance; }

private:
	UGameInstance* GameInstance = nullptr;
	UWorld* GameWorld = nullptr;
};

/** Counts an event of the bus, and keeps the last one. */
class GAMEPLAYCORE_API FGameTestEvent
{
public:
	FGameTestEvent(const FGameTestWorld& Test, const FGameplayTag& EventTag);

	int32 Num() const { return State->Count; }
	float LastMagnitude() const { return State->Magnitude; }
	FName LastName() const { return State->Name; }

private:
	struct FState
	{
		int32 Count = 0;
		float Magnitude = 0.f;
		FName Name;
	};
	TSharedRef<FState> State;
};

#endif // WITH_DEV_AUTOMATION_TESTS
