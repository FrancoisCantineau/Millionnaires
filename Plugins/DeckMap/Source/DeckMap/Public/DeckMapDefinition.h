#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "DeckMapTypes.h"
#include "DeckMapDefinition.generated.h"

/**
 * A map: decks (floors) of rooms, the links between rooms, and how the map sits in the world.
 * One asset per map: the whole ship as sections, the crew quarters deck by deck, a dungeon...
 *
 * Built from a plan JSON (the plan editor's export: decks[].rooms[], links[], origin_world_cm),
 * with Import From Plan File in the asset, or by hand. Zones and detail maps are kept in the
 * Import settings so a re-import does not lose them.
 */
UCLASS(BlueprintType)
class DECKMAP_API UDeckMapDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UDeckMapDefinition();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map")
	FText DisplayName;

	/** Sorted bottom to top (FloorZ). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (TitleProperty = "Id"))
	TArray<FDeckMapDeck> Decks;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (TitleProperty = "Id"))
	TArray<FDeckMapLink> Links;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map", meta = (TitleProperty = "Label"))
	TArray<FDeckMapStaticMark> StaticMarks;

	// ---------------------------------------------------------------------------------------
	// Look

	/** Wall height of the rooms on the map, metres (stylised: lower than the real rooms). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.1"))
	float RoomHeight = 1.6f;

	/** Colour of each room Type. Unknown types use DefaultRoomColor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TMap<FName, FLinearColor> TypeColors;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FLinearColor DefaultRoomColor = FLinearColor(0.35f, 0.45f, 0.55f, 1.f);

	/** Types drawn as a flat outline only (voids, shafts, tracks). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FName> OutlineOnlyTypes;

	/** Types drawn as a low slab under the other rooms (sections of an overview). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TArray<FName> GroundTypes;

	/** Use this map's own starting camera angles instead of the view style's (e.g. a long ship seen side-on). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	bool bOverrideCamera = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (EditCondition = "bOverrideCamera"))
	float CameraYaw = -28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (EditCondition = "bOverrideCamera", ClampMin = "10.0", ClampMax = "90.0"))
	float CameraPitch = 52.f;

	// ---------------------------------------------------------------------------------------
	// Route

	/** Link kinds the route never takes unless the link is opened (UDeckMapSubsystem::SetLinkOpen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	TArray<FName> ClosedLinkKinds;

	/** Link kinds never drawn unless opened (secret passages). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	TArray<FName> HiddenLinkKinds;

	/** Extra cost in metres of taking a link of this kind (crawling in a duct is slow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	TMap<FName, float> LinkKindExtraCost;

	// ---------------------------------------------------------------------------------------
	// World

	/** The map is drawn at the real scale of the level: the player and world markers can be placed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World")
	bool bHasWorldMapping = false;

	/** World position (cm) of the plan origin (0,0) at height 0. Plan X = world X, plan Y = world Y. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World", meta = (EditCondition = "bHasWorldMapping"))
	FVector WorldOrigin = FVector::ZeroVector;

	/** World cm per plan unit (plan metres = 100). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "World", meta = (EditCondition = "bHasWorldMapping", ClampMin = "0.001"))
	float WorldUnitsPerPlanUnit = 100.f;

	// ---------------------------------------------------------------------------------------
	// Import

	/** Plan JSON exported by the plan editor. */
	UPROPERTY(EditAnywhere, Category = "Import", meta = (FilePathFilter = "json"))
	FFilePath PlanFile;

	/** Decks to import (plan deck ids). Empty = every deck that is not an overview (or every overview
	 *  deck when bImportOverview). */
	UPROPERTY(EditAnywhere, Category = "Import")
	TArray<FName> ImportDeckIds;

	UPROPERTY(EditAnywhere, Category = "Import")
	bool bImportOverview = false;

	/** Zones of plan rooms (room id -> zones). Applied on every import. */
	UPROPERTY(EditAnywhere, Category = "Import", meta = (Categories = "Zone"))
	TMap<FName, FGameplayTagContainer> RoomZones;

	/** Default zone of plan decks (deck id -> zone). */
	UPROPERTY(EditAnywhere, Category = "Import", meta = (Categories = "Zone"))
	TMap<FName, FGameplayTag> DeckZones;

	/** Map that details a room (room id -> map). */
	UPROPERTY(EditAnywhere, Category = "Import")
	TMap<FName, TSoftObjectPtr<UDeckMapDefinition>> RoomDetailMaps;

	/** Reads a plan JSON string and replaces Decks, Links and StaticMarks. Returns false (and logs why) on error. */
	UFUNCTION(BlueprintCallable, Category = "Deck Map")
	bool ImportFromPlanJson(const FString& JsonText, FString& OutReport);

	/** Imports PlanFile. */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Import")
	void ImportFromPlanFile();

	// ---------------------------------------------------------------------------------------
	// Queries (plan metres)

	UFUNCTION(BlueprintPure, Category = "Deck Map")
	bool GetRoomRef(FName RoomId, FDeckMapRoomRef& OutRoom) const;

	const FDeckMapRoom* FindRoom(FName RoomId, int32* OutDeckIndex = nullptr) const;

	/** Zones of a room (its own, or its deck's default). */
	FGameplayTagContainer GetRoomZones(const FDeckMapRoom& Room, int32 DeckIndex) const;

	/** Best room for a zone: exact match first, then a room standing for a parent zone, then a room inside the zone. */
	FName FindRoomForZone(const FGameplayTag& Zone, int32* OutDeckIndex = nullptr) const;

	/** True if the room is (inside) the zone or the zone is inside the room. */
	bool RoomMatchesZone(const FDeckMapRoom& Room, int32 DeckIndex, const FGameplayTag& Zone) const;

	/** Deck at a height (metres): the highest deck whose floor is at most Height + tolerance. */
	int32 FindDeckAtHeight(float Height) const;

	/** Room at a plan point on a deck (rooms of lower decks spanning up to it count). NAME_None if none. */
	FName FindRoomAt(const FVector2D& PlanPoint, int32 DeckIndex) const;

	/** World cm -> plan metres + height. False when the map has no world mapping. */
	bool WorldToPlan(const FVector& World, FVector2D& OutPlan, float& OutHeight) const;

	/** Room, deck and plan point of an anchor. False if it cannot be placed on this map. */
	bool ResolveAnchor(const FDeckMapAnchor& Anchor, FName& OutRoom, int32& OutDeck, FVector2D& OutPlan) const;

	/** Point where markers and the route stand in a room. */
	FVector2D GetRoomAnchor(const FDeckMapRoom& Room) const;

	FLinearColor GetTypeColor(FName Type) const;

	/**
	 * Shortest way between two rooms (cost = metres + link kind extra cost), as room ids from
	 * From to To included. Empty if none. IsLinkUsable / IsRoomUsable may be null.
	 */
	TArray<FName> FindRoute(FName From, FName To,
		TFunctionRef<bool(const FDeckMapLink&)> IsLinkUsable,
		TFunctionRef<bool(FName)> IsRoomUsable,
		TFunctionRef<bool(const FDeckMapLink&)> IsLinkBothWays) const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	void SortDecks();
};
