#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Dispatch/Core/DispatchCoreTypes.h"
#include "DispatchAgentComponent.generated.h"

class UDispatchAgentProfile;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDispatchAgentStatusChanged, EDispatchAgentStatus, NewStatus);

/**
 * The body of a crew member in the control room. Add it to the character Blueprint and pick its
 * profile: the crew member joins the Dispatch (subsystem) and this pawn becomes its body.
 * While the crew member is away (mission, missing, dead) the body can be hidden automatically,
 * or Blueprint reacts to OnStatusChanged (walk to the door, sit in the infirmary...).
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

	/** Crew id (profile AgentId, or the profile asset name). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	FName GetAgentId() const;

	/** Current crew status (Available when no Dispatch is running). */
	UFUNCTION(BlueprintPure, Category = "Dispatch|Agent")
	EDispatchAgentStatus GetStatus() const;

	bool JoinsCrewOnBeginPlay() const { return bJoinsCrewOnBeginPlay; }

	/** Fired when the crew member's status changes (left on a mission, back, missing...). */
	UPROPERTY(BlueprintAssignable, Category = "Dispatch|Agent")
	FDispatchAgentStatusChanged OnStatusChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void HandleAgentChanged(FName ChangedAgentId);

	void ApplyPresence(EDispatchAgentStatus Status);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	TObjectPtr<UDispatchAgentProfile> Profile = nullptr;

	/** Part of the crew as soon as the level starts. Off = a survivor to find and hire first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	bool bJoinsCrewOnBeginPlay = true;

	/** Hides the body and turns its collision off while the crew member is not in the ship. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dispatch|Agent")
	bool bHideWhileAway = true;

private:
	EDispatchAgentStatus LastStatus = EDispatchAgentStatus::Available;
};
