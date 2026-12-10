#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RemoteOperationTypes.h"
#include "RemoteOperationSubsystem.generated.h"

class URemoteLinkPortComponent;
class URemoteOperableComponent;
class URemoteRelayComponent;

/**
 * Registry of the level's machines, ports and relays, radio signal maths and scan marks.
 * Console: remote.list, remote.link <MachineId>, remote.unlink, remote.view, remote.battery <MachineId> <0-1>,
 * remote.damage <MachineId> <amount>, remote.recover <MachineId>.
 */
UCLASS()
class REMOTEOPERATION_API URemoteOperationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static URemoteOperationSubsystem* Get(const UObject* WorldContext);

	void RegisterMachine(URemoteOperableComponent* Machine);
	void UnregisterMachine(URemoteOperableComponent* Machine);
	void RegisterPort(URemoteLinkPortComponent* Port);
	void UnregisterPort(URemoteLinkPortComponent* Port);
	void RegisterRelay(URemoteRelayComponent* Relay);
	void UnregisterRelay(URemoteRelayComponent* Relay);

	UFUNCTION(BlueprintCallable, Category = "Remote Operation")
	TArray<URemoteOperableComponent*> GetMachines() const;

	UFUNCTION(BlueprintCallable, Category = "Remote Operation")
	URemoteOperableComponent* FindMachine(FName MachineId) const;

	/**
	 * Signal quality (0..1) between a machine and a port, through relays: best of the port and
	 * every powered relay. Each source: (1 - distance / range)^0.5, times (1 - WallLoss) per wall
	 * crossed (up to 4). Ignored actors are skipped by the wall traces.
	 */
	float ComputeSignal(const URemoteOperableComponent* Machine, const URemoteLinkPortComponent* Port, const TArray<const AActor*>& Ignored) const;

	/** Marks an actor on every feed for Duration seconds. */
	UFUNCTION(BlueprintCallable, Category = "Remote Operation")
	void AddMark(AActor* Actor, float Duration, bool bThreat);

	/** Marks still alive (expired ones are pruned). */
	const TArray<FRemoteMark>& GetMarks();

private:
	float SignalFromSource(const FVector& Source, float Range, const FVector& Target, const TArray<const AActor*>& Ignored, float WallLoss) const;

	TArray<TWeakObjectPtr<URemoteOperableComponent>> Machines;
	TArray<TWeakObjectPtr<URemoteLinkPortComponent>> Ports;
	TArray<TWeakObjectPtr<URemoteRelayComponent>> Relays;
	TArray<FRemoteMark> Marks;
};
