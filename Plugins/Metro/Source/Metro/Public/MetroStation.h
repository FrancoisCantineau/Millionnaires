// MetroStation.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MetroTypes.h"
#include "MetroStation.generated.h"

class UMetroLineComponent;

/**
 * A placeable stop point for a metro/train line.
 * Place it wherever you want visually along the track — it projects itself
 * onto the line's spline automatically, so you never need to enter a manual
 * spline distance by hand.
 */
UCLASS()
class METRO_API AMetroStation : public AActor
{
	GENERATED_BODY()

public:
	AMetroStation();

	/** How long (seconds) a train dwells at this station before departing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MetroStation")
	float DwellTime = 8.f;

	/** Resolved distance along the owning line's spline. Set by SplineFollowerComponent/the line at BeginPlay. */
	float DistanceAlongSpline = 0.f;

	/** Finds this station's line's UMetroLineComponent, via the Actor this station is attached to
	 *  (stations are placed as children of the line's SplineOwner Actor). Returns nullptr if not
	 *  attached under a line, or if that line has no UMetroLineComponent. */
	UFUNCTION(BlueprintPure, Category = "MetroStation")
	UMetroLineComponent* GetLineComponent() const;

	// --- Network (optional) -----------------------------------------------------------------

	/** Id of this station in the metro network (Project Settings > Game > Metro). None = not part
	 *  of the network: trains always stop here, as before. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "MetroStation|Network")
	FName StationId;

	/** Trains stop here (network open state; always true outside the network). */
	UFUNCTION(BlueprintPure, Category = "MetroStation|Network")
	bool IsOpenForTrains() const;

	/** The network state of this station (false if not part of the network). */
	UFUNCTION(BlueprintPure, Category = "MetroStation|Network")
	bool GetNetworkStatus(FMetroStationStatus& OutStatus) const;

	/** The station opened, closed, lost or got power back, was restarted: lights, boards, gates. */
	UFUNCTION(BlueprintImplementableEvent, Category = "MetroStation|Network")
	void OnNetworkStateChanged(const FMetroStationStatus& Status);

	/** Something was said on this station's speakers (boards, subtitles). The announcer
	 *  components of this station already play the sound. */
	UFUNCTION(BlueprintImplementableEvent, Category = "MetroStation|Network")
	void OnAnnouncementHeard(const FMetroAnnouncement& Announcement);

	/** Called by the network. */
	void HandleNetworkStateChanged(const FMetroStationStatus& Status);
	void HandleAnnouncement(const FMetroAnnouncement& Announcement, bool bPowered);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, Category = "MetroStation")
	TObjectPtr<USceneComponent> Root;
};