#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Interfaces/ActionGateInterface.h"
#include "PassageCrawlComponent.generated.h"

class APassageCrawlVolume;
class ACharacter;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPassageCrawlChanged, bool, bCrawling);

/**
 * Lets a character crawl through ducts and crawl spaces (APassageCrawlVolume).
 * Inside a volume the character is forced into a low crouch: smaller capsule (CrawlHalfHeight),
 * slow speed, cannot stand up, jump or do the BlockedActions (asked through IActionGateInterface:
 * sprint, aim, fire...). Moving makes muffled metal knocks heard by creatures.
 * No animation needed: it uses the character's crouch. Until crawl animations exist, MeshDrop
 * lowers the body (and a camera attached to it) so the view sits inside the duct.
 *
 * Add it to the player (and to crew AI if they should crawl) in Blueprint. The volumes find it.
 * The capsule radius must not exceed CrawlHalfHeight (Unreal clamps the height to the radius).
 */
UCLASS(ClassGroup = (Passages), meta = (BlueprintSpawnableComponent))
class PASSAGES_API UPassageCrawlComponent : public UActorComponent, public IActionGateInterface
{
	GENERATED_BODY()

public:
	UPassageCrawlComponent();

	/** Capsule half-height while crawling (cm). 35 fits a 80 cm duct. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "15.0"))
	float CrawlHalfHeight = 35.f;

	/** Crawling speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "10.0"))
	float CrawlSpeed = 120.f;

	/** Extra drop of the character mesh while crawling (cm), for a camera attached to the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl", meta = (ClampMin = "0.0"))
	float MeshDrop = 0.f;

	/** Actions refused while crawling (asked by other plugins through IActionGateInterface). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl")
	FGameplayTagContainer BlockedActions;

	/** One knock every this many cm crawled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl|Noise", meta = (ClampMin = "10.0"))
	float KnockDistance = 70.f;

	/** Loudness of a knock heard by the AI (scaled by the volume's NoiseMultiplier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl|Noise", meta = (ClampMin = "0.0"))
	float KnockLoudness = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl|Noise", meta = (ClampMin = "0.0"))
	float KnockRange = 1200.f;

	/** Knock sounds (one picked at random). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crawl|Sound")
	TArray<TObjectPtr<USoundBase>> KnockSounds;

	UFUNCTION(BlueprintPure, Category = "Crawl")
	bool IsCrawling() const { return Volumes.Num() > 0; }

	UPROPERTY(BlueprintAssignable, Category = "Crawl")
	FOnPassageCrawlChanged OnCrawlChanged;

	/** Called by the volumes. */
	void EnterVolume(APassageCrawlVolume* Volume);
	void ExitVolume(APassageCrawlVolume* Volume);

	//~ IActionGateInterface
	virtual bool CanPerformAction(const FGameplayTag& ActionTag) const override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TArray<TWeakObjectPtr<APassageCrawlVolume>> Volumes;

	bool bApplied = false;
	float SavedCrouchedHalfHeight = 0.f;
	float SavedCrouchedSpeed = 0.f;
	bool bMeshDropped = false;
	float MeshBaseZ = 0.f;
	float ExpectedMeshZ = 0.f;
	float DistanceSinceKnock = 0.f;

	ACharacter* GetCharacter() const;
	const APassageCrawlVolume* GetCurrentVolume() const;
	void ApplyCrawl();
	void RemoveCrawl();
	void ApplyMeshDrop();
	void RemoveMeshDrop();
	void Knock();
};
