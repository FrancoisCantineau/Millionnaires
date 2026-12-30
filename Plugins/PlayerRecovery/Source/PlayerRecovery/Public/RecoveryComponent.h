#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RecoveryComponent.generated.h"

class ARecoveryPoint;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRecoveryKnockedOut);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRecoveryWakingUp, ARecoveryPoint*, Point);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRecoveryRecovered, ARecoveryPoint*, Point);

/**
 * "You blacked out": the screen fades to black, the ship clock moves on (problems got worse while
 * you were out), the player wakes up at the best ARecoveryPoint (infirmary) and the screen fades in.
 * Nothing is lost by this component: what the knock-out costs (gear left behind, health) is up to
 * bridges and Blueprints listening to its events.
 *
 * Events, in order: OnKnockedOut (Event.Player.KnockedOut) - screen black - OnWakingUp (revive here:
 * health, ragdoll off) - teleport - OnRecovered (Event.Player.Recovered, Name = point name) - fade in.
 */
UCLASS(ClassGroup = (Player), meta = (BlueprintSpawnableComponent, DisplayName = "Recovery (wake up after knock out)"))
class PLAYERRECOVERY_API URecoveryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URecoveryComponent();

	/** The recovery component of Actor, added with its defaults if it has none. */
	static URecoveryComponent* FindOrAdd(AActor* Actor);

	/** Starts the black-out sequence. Ignored while one is running. */
	UFUNCTION(BlueprintCallable, Category = "Recovery")
	void StartRecovery();

	UFUNCTION(BlueprintPure, Category = "Recovery")
	bool IsRecovering() const { return bRecovering; }

	/** Times the owner was knocked out (this session). */
	UFUNCTION(BlueprintPure, Category = "Recovery")
	int32 GetKnockOutCount() const { return KnockOutCount; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "0.0", Units = "s"))
	float FadeOutTime = 2.5f;

	/** Time spent on a black screen before waking up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "0.0", Units = "s"))
	float BlackScreenTime = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "0.0", Units = "s"))
	float FadeInTime = 3.f;

	/** Ship clock hours that pass while unconscious (escalations, hunger...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery", meta = (ClampMin = "0.0"))
	float HoursLost = 6.f;

	/** With no recovery point, wake up at a player start. Off: wake up where you fell. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recovery")
	bool bUsePlayerStartWithoutPoint = true;

	UPROPERTY(BlueprintAssignable, Category = "Recovery")
	FOnRecoveryKnockedOut OnKnockedOut;

	/** Screen is black, before the teleport: revive the character here. */
	UPROPERTY(BlueprintAssignable, Category = "Recovery")
	FOnRecoveryWakingUp OnWakingUp;

	/** After the teleport, as the screen fades in. Point can be null. */
	UPROPERTY(BlueprintAssignable, Category = "Recovery")
	FOnRecoveryRecovered OnRecovered;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void WakeUp();
	void FinishRecovery();
	void SetInputBlocked(bool bBlocked);
	void Fade(float From, float To, float Duration, bool bHold);
	void Publish(const struct FGameplayTag& Tag, FName Name) const;

	FTimerHandle StepTimer;
	bool bRecovering = false;
	int32 KnockOutCount = 0;
};
