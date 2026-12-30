#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BagScreenCombatBridge.generated.h"

/** Closes the bag as soon as its owner loses health at once: a hit, not hunger or a slow bleed. */
UCLASS()
class BAGSCREENCOMBATBRIDGE_API UBagScreenCombatBridge : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** Health lost in one frame that counts as a hit, in share of the full health. */
	static constexpr float HitShare = 0.02f;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Last known share of health. Negative while the bag is closed. */
	float LastShare = -1.f;
};
