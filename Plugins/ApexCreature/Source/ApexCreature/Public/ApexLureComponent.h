#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ApexLureComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnApexLureDrained, float, ChargeLeft);

/**
 * Something the apex creature wants more than the player: a work lamp, a flare, a running generator.
 * Put it on any actor. Its AI goes to the most tempting lure and drinks it (Drain).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class APEXCREATURE_API UApexLureComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Against 1 for an ordinary lamp and about 3 for a player with a lit lamp in hand. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lure", meta = (ClampMin = "0.0"))
	float Strength = 5.f;

	/** How far it draws (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lure", meta = (ClampMin = "0.0"))
	float Radius = 4000.f;

	/** 0..1. Empty = no longer a lure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Charge = 1.f;

	/** Share of the creature's hunger a full charge satisfies. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lure", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float Satiety = 0.5f;

	UPROPERTY(BlueprintAssignable, Category = "Lure")
	FOnApexLureDrained OnDrained;

	UFUNCTION(BlueprintCallable, Category = "Lure")
	void SetLureActive(bool bInActive) { bLureActive = bInActive; }

	UFUNCTION(BlueprintPure, Category = "Lure")
	bool IsTempting() const { return bLureActive && Charge > 0.f && Strength > 0.f; }

	/** Takes up to Amount of charge. Returns the share of hunger it satisfies. */
	UFUNCTION(BlueprintCallable, Category = "Lure")
	float Drain(float Amount);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, Category = "Lure")
	bool bLureActive = true;
};
