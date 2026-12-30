#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SoundReactionTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/ObjectKey.h"
#include "SoundReactionsSubsystem.generated.h"

class UAudioComponent;
class ULevel;
class USceneComponent;
class USoundBase;
struct FEventContext;

/** Source may be null. Placed: Location says where it comes from; otherwise it is all around the listener. */
DECLARE_MULTICAST_DELEGATE_FourParams(FOnSoundHeard, FName /*Id*/, const AActor* /*Source*/, const FVector& /*Location*/, bool /*bPlaced*/);

/**
 * Plays the sets of Project Settings > Sound Reactions in the world:
 *  - events of the bus (FSoundEventReaction);
 *  - voices of actors near the listener (FSoundActorVoice), the nearest ones only;
 *  - default sounds in the empty sound slots of actors and components (FSoundSlotDefault), on the
 *    instances of the running world: no asset is changed;
 *  - reverb and default floor of the listener's area (FSoundArea), if something gives the area.
 *
 * Nothing to place, nothing to add to a Blueprint. Local machine only (never on a dedicated server).
 * Console: sounds.list, sounds.debug [0/1], sounds.play Id, sounds.mute Id, sounds.distance Id Cm.
 */
UCLASS()
class SOUNDREACTIONS_API USoundReactionsSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	static USoundReactionsSubsystem* Get(const UObject* WorldContext);

	/** Plays the event reaction or the voice called Id at Location (cutscenes, tests). */
	UFUNCTION(BlueprintCallable, Category = "Sound Reactions")
	bool PlayById(FName Id, FVector Location);

	/** Looks at Actor again: call it after adding a component at runtime. */
	UFUNCTION(BlueprintCallable, Category = "Sound Reactions")
	void RefreshActor(AActor* Actor);

	/** Silences a reaction or a voice until the level changes. */
	UFUNCTION(BlueprintCallable, Category = "Sound Reactions")
	void SetMuted(FName Id, bool bMuted);

	/** Changes how far a voice is heard until the level changes (cm, 0 = off). */
	UFUNCTION(BlueprintCallable, Category = "Sound Reactions")
	void SetVoiceDistance(FName Id, float Distance);

	/** Area the listener is in (invalid if nobody gives it). */
	UFUNCTION(BlueprintPure, Category = "Sound Reactions")
	FGameplayTag GetListenerArea() const { return ListenerArea; }

	/** Who knows which area a location is in (a bridge to zone volumes, rooms...). Null = nobody. */
	void SetAreaResolver(TFunction<FGameplayTag(const FVector&)> Resolver);

	/** An event reaction or a voice near the listener has just sounded; again and again while a loop lasts.
	 *  For what follows sounds without making any: writing them on screen... */
	FOnSoundHeard OnSoundHeard;

	void LogContents() const;

	static bool bDebugDraw;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** One actor speaking with one voice. */
	struct FSpeaker
	{
		int32 VoiceIndex = INDEX_NONE;
		/** Actor or component of the voice's class: the value is read on it. */
		TWeakObjectPtr<UObject> Object;
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<UAudioComponent> Loop;
		FVector LastLocation = FVector::ZeroVector;
		float Speed = 0.f;
		float Volume = 0.f;
		float TimeLeft = -1.f;
		float StrideLeft = 0.f;
		float FallSpeed = 0.f;
		float Distance = 0.f;
		bool bMoved = false;
		bool bFalling = false;
		bool bAudible = false;
	};

	/** What a class is concerned with (same answer for all its instances). */
	struct FClassMatch
	{
		TArray<int32> Slots;
		TArray<int32> Voices;
	};

	/** Copies of the sets' content: editing an asset during play cannot break a running world. */
	UPROPERTY(Transient)
	TArray<FSoundEventReaction> Events;

	UPROPERTY(Transient)
	TArray<FSoundActorVoice> Voices;

	UPROPERTY(Transient)
	TArray<FSoundSlotDefault> Slots;

	UPROPERTY(Transient)
	TArray<FSoundArea> Areas;

	TArray<TWeakObjectPtr<UClass>> VoiceClasses;
	TArray<TWeakObjectPtr<UClass>> SlotClasses;
	/** Exceptions, by voice and by event (null = none). */
	TArray<TWeakObjectPtr<UClass>> VoiceExceptClasses;
	TArray<TWeakObjectPtr<UClass>> EventExceptClasses;
	TMap<TObjectKey<UClass>, FClassMatch> ClassMatches;

	TArray<FSpeaker> Speakers;
	TArray<TArray<TWeakObjectPtr<UAudioComponent>>> PlayingByEvent;
	TArray<double> LastPlayedByEvent;
	TArray<TPair<FGameplayTag, FDelegateHandle>> BusHandles;
	TMap<const UObject*, int32> LastVariation;

	TMap<FName, float> VoiceDistances;
	TSet<FName> Muted;

	TFunction<FGameplayTag(const FVector&)> AreaResolver;
	FGameplayTag ListenerArea;
	FName AreaFloor;
	bool bReverbActive = false;

	FDelegateHandle ActorSpawnedHandle;
	FDelegateHandle LevelAddedHandle;

	FVector ListenerLocation = FVector::ZeroVector;
	bool bHasListener = false;
	float SlowTimer = 0.f;
	float AreaTimer = 0.f;
	double StartTime = 0.0;

	/** Last sounds started, for sounds.debug. */
	TArray<FString> DebugLines;

	void LoadSets();
	void SubscribeToEvents();
	void HandleActorSpawned(AActor* Actor);
	void HandleLevelAdded(ULevel* Level, UWorld* World);
	void ScanActor(AActor* Actor);
	void ConsiderObject(UObject* Object, AActor* Actor);
	const FClassMatch& GetClassMatch(UClass* Class);
	void FillSlot(UObject* Object, const FSoundSlotDefault& Slot) const;

	void HandleEvent(const TArray<int32>& Indices, const FEventContext& Context);
	void PlayEvent(int32 Index, TWeakObjectPtr<AActor> Sender, FVector Location, bool bHasPlace, float VolumeScale);

	void UpdateListener();
	void UpdateArea();
	void ChooseAudible();
	void UpdateSpeaker(FSpeaker& Speaker, float DeltaTime);
	void UpdateLoop(FSpeaker& Speaker, const FSoundActorVoice& Voice, float Value, float DeltaTime);
	void UpdateStride(FSpeaker& Speaker, const FSoundActorVoice& Voice, float Value, float DeltaTime);
	float ReadValue(const FSpeaker& Speaker, const FSoundActorVoice& Voice) const;
	/** How far the voice is heard: settings, then the voice, then its attenuation. */
	float GetAudibleDistance(const FSoundActorVoice& Voice) const;
	/** Distance forced on the falloff (0 = the attenuation as it is). */
	float GetForcedDistance(const FSoundActorVoice& Voice) const;
	FName FindFloorSurface(const AActor& Actor) const;

	USoundBase* PickSound(const FSoundVariations& Variations);
	/** b2D: in the listener's ears (the local player's own steps). */
	UAudioComponent* PlayAttached(const FSoundVariations& Variations, USceneComponent* Parent, float Volume, float Pitch, float ForcedDistance, bool b2D, FName Id);
	/** Tells OnSoundHeard about a voice. */
	void ReportVoice(const FSpeaker& Speaker, const FSoundActorVoice& Voice) const;
	void AddDebugLine(const FString& Line);
	void DrawDebug() const;
};
