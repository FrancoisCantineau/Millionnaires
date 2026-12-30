#include "Testing/GameTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Core/GameplayEventContext.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Event/GameplayEventBus.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Time/GameClockSubsystem.h"

FGameTestWorld::FGameTestWorld()
{
	if (!GEngine)
	{
		return;
	}

	// Like a game that starts: the instance comes first, with an empty world to hold it...
	const FName Name = MakeUniqueObjectName(GEngine, UGameInstance::StaticClass(), GameTest::InstanceName);
	GameInstance = NewObject<UGameInstance>(GEngine, UGameInstance::StaticClass(), Name);
	GameInstance->AddToRoot();
	GameInstance->InitializeStandalone();
	FWorldContext* Context = GameInstance->GetWorldContext();
	UWorld* Empty = Context ? Context->World() : nullptr;
	if (!Context)
	{
		return;
	}

	// ...then its world, which knows its instance before its subsystems are made (UEngine::LoadMap).
	GameWorld = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld*/ false, NAME_None, nullptr, /*bAddToRoot*/ true,
		ERHIFeatureLevel::Num, nullptr, /*bInSkipInitWorld*/ true);
	if (!GameWorld)
	{
		return;
	}
	GameWorld->SetGameInstance(GameInstance);
	Context->SetCurrentWorld(GameWorld);
	GameWorld->InitWorld();
	GameWorld->UpdateWorldComponents(/*bRerunConstructionScripts*/ true, /*bCurrentLevelOnly*/ false);

	if (Empty)
	{
		Empty->DestroyWorld(/*bInformEngineOfWorld*/ false);
	}
}

bool FGameTestWorld::Begin(FAutomationTestBase& Test)
{
	if (!GameWorld)
	{
		Test.AddError(TEXT("The test world could not be made (GameTestWorld.cpp)."));
		return false;
	}
	// The plain game mode of the engine, not the one of the project: no HUD, no menu, no character.
	if (AWorldSettings* Settings = GameWorld->GetWorldSettings())
	{
		Settings->DefaultGameMode = AGameModeBase::StaticClass();
	}
	const FURL URL;
	GameWorld->SetGameMode(URL);
	GameWorld->InitializeActorsForPlay(URL);
	GameWorld->BeginPlay();
	Tick(0.1f); // what waits for the next frame to look around
	if (!GameWorld->HasBegunPlay())
	{
		Test.AddError(TEXT("The test world did not begin play (GameTestWorld.cpp)."));
		return false;
	}
	return true;
}

FGameTestWorld::~FGameTestWorld()
{
	// As when a game stops in the editor: the actors first, then the systems of the game, then the level.
	if (GameWorld)
	{
		GameWorld->BeginTearingDown();
		for (FActorIterator It(GameWorld); It; ++It)
		{
			It->RouteEndPlay(EEndPlayReason::Quit);
		}
	}
	if (GameInstance)
	{
		GameInstance->Shutdown();
	}
	if (GameWorld)
	{
		GEngine->DestroyWorldContext(GameWorld);
		GameWorld->DestroyWorld(/*bInformEngineOfWorld*/ false);
	}
	if (GameInstance)
	{
		GameInstance->RemoveFromRoot();
		GEngine->ForceGarbageCollection(/*bFullPurge*/ true);
	}
}

void FGameTestWorld::Tick(float Seconds, float Step)
{
	const float Frame = FMath::Clamp(Step, 0.001f, 0.4f);
	for (float Left = Seconds; GameWorld && Left > KINDA_SMALL_NUMBER; Left -= Frame)
	{
		// The timers run once per frame number: without a new one they would stay where they are.
		++GFrameCounter;
		GameWorld->Tick(LEVELTICK_All, FMath::Min(Left, Frame));
	}
}

void FGameTestWorld::PassTime(double GameSeconds)
{
	if (UGameClockSubsystem* Clock = Game<UGameClockSubsystem>())
	{
		Clock->AdvanceTime(GameSeconds);
	}
	Tick(0.2f);
}

APawn* FGameTestWorld::AddPlayer(const FVector& Location)
{
	APlayerController* Controller = Spawn<APlayerController>();
	APawn* Pawn = Spawn<ADefaultPawn>(Location);
	if (!Controller || !Pawn)
	{
		return nullptr;
	}
	Controller->Possess(Pawn);
	return Pawn;
}

APlayerController* FGameTestWorld::GetPlayer() const
{
	return GameWorld ? GameWorld->GetFirstPlayerController() : nullptr;
}

FGameTestEvent::FGameTestEvent(const FGameTestWorld& Test, const FGameplayTag& EventTag)
	: State(MakeShared<FState>())
{
	if (UGameplayEventBus* Bus = Test.Game<UGameplayEventBus>())
	{
		// Bound to the bus itself: the subscription ends with the game of the test.
		Bus->SubscribeNative(EventTag, Bus, [Shared = State](const FEventContext& Context)
		{
			++Shared->Count;
			Shared->Magnitude = Context.Magnitude;
			Shared->Name = Context.Name;
		});
	}
}

#endif // WITH_DEV_AUTOMATION_TESTS
