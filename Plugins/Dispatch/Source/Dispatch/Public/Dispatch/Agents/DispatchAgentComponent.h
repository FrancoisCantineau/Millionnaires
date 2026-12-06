#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DispatchAgentComponent.generated.h"

class UDispatchAgentProfile;
class UTexture2D;

/**
 * Marks a pawn as an agent the Dispatch can send on missions.
 * Add it to the character Blueprint and pick its profile.
 * Pawns without this component are ignored by the Dispatch.
 */
UCLASS(ClassGroup = (Dispatch), meta = (BlueprintSpawnableComponent, DisplayName = "Dispatch Agent"))
class DISPATCH_API UDispatchAgentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDispatchAgentComponent();

	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	UDispatchAgentProfile* GetProfile() const { return Profile; }

	/** Profile name, or the owner's name when no profile is set. */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	FText GetDisplayName() const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	UTexture2D* GetPortrait() const;

	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	FName GetAgentId() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TObjectPtr<UDispatchAgentProfile> Profile = nullptr;
};
