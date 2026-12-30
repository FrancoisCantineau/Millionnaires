#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ApexCreatureDispatchBridge.generated.h"

class UApexCreatureSubsystem;
class UDispatchSubsystem;
struct FEventContext;

/**
 * Apex creature -> Dispatch (the control room feels it move):
 *  - waking, and each move, are written on the dispatch log as unexplained surges;
 *  - a team out in the zone it enters loses some success chance, takes a fright, and says so on the
 *    radio; when the visit is over the log says the current is back to normal.
 * Lines: game texts ApexCreatureDispatch.Log.* and ApexCreatureDispatch.Radio.1.. ({Agent}, {Zone}).
 * Tuning in DefaultGame.ini, section [/Script/ApexCreatureDispatchBridge.ApexCreatureDispatchBridge].
 */
UCLASS(Config = Game)
class APEXCREATUREDISPATCHBRIDGE_API UApexCreatureDispatchBridge : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** A line per move (else only when it wakes and leaves). */
	UPROPERTY(Config)
	bool bLogMoves = true;

	/** Success chance lost by a team out in the zone it enters. */
	UPROPERTY(Config)
	float SuccessPenalty = 0.15f;

	/** Stress gained by each agent of that team. */
	UPROPERTY(Config)
	float Stress = 0.15f;

private:
	void HandleEvent(const FEventContext& Context);
	void HandleMoved(const FGameplayTag& From, const FGameplayTag& To, FName LinkSource);
	void HitTeamsOut(const FGameplayTag& Zone);
	void LogZone(const TCHAR* Key, const FText& Default, const FGameplayTag& Zone);

	TWeakObjectPtr<UApexCreatureSubsystem> Apex;
	TWeakObjectPtr<UDispatchSubsystem> Dispatch;
	FDelegateHandle MovedHandle;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
};
