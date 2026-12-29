#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "CrewVoicesTypes.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CrewVoicesSubsystem.generated.h"

class UCrewVoiceBook;
struct FEventContext;

/** What the crew remembers having said. */
USTRUCT()
struct CREWVOICES_API FCrewVoicesSaveData
{
	GENERATED_BODY()

	/** Entry id -> game time (seconds) it was last said. */
	UPROPERTY()
	TMap<FName, double> SaidAt;

	/** "Situation" and "Situation|tag" -> how many times it happened, talked about or not. */
	UPROPERTY()
	TMap<FName, int32> Times;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnCrewTalk, const TArray<FCrewSpokenLine>& /*Exchange*/);

/**
 * Finds what the crew says, and when. The lines are data (UCrewVoiceBook); who is there comes from a
 * provider (ICrewVoicesCast), who and where the player is from bridges; whoever listens to OnTalk makes
 * it heard. Other systems can ask for a line in the voice of someone (FindLine) or a reaction (React).
 *
 * A line is picked among those that fit: the situation, what it is about, who is there, their stress,
 * who listens. The most precise first, the ones never said first, never twice within Repeat Seconds.
 * Nothing left to say = silence. Saved (global record "CrewVoices").
 */
UCLASS()
class CREWVOICES_API UCrewVoicesSubsystem : public UGameInstanceSubsystem, public ISaveable
{
	GENERATED_BODY()

public:
	static UCrewVoicesSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// ---- What bridges tell ----

	/** Provider: an object implementing ICrewVoicesCast. Null = every character of the book is there. */
	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	void SetCastProvider(UObject* Provider);

	/** Who the player controls. bStarter = the character the game starts with (silent). */
	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	void SetListener(FName Id, bool bStarter);

	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	void SetPlayerPlace(ECrewVoicePlace NewPlace);

	/** What the player is busy with (the running mission): the idle lines can be about it. */
	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	void SetTopic(const FGameplayTagContainer& NewTopic);

	/** Every exchange to be heard, in order. */
	FOnCrewTalk OnTalk;

	// ---- Talking ----

	/** Someone reacts now. False if nobody has anything (new) to say. No chance, cooldown or hush here. */
	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	bool React(const FCrewVoiceRequest& Request);

	/** Finds one line and marks it as said, for a system that shows its lines itself. */
	UFUNCTION(BlueprintCallable, Category = "Crew Voices")
	bool FindLine(FCrewVoiceRequest Request, FCrewSpokenLine& OutLine);

	// ---- Asking ----

	/** At the microphone, and not the one the player controls. Always true for the ship's computer. */
	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	bool CanTalkFromHome(FName Id) const;

	/** The calmest one at the microphone; the ship's computer when nobody is; None without a book. */
	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	FName FindStandIn() const;

	/** True for a crew member of the book (not for the ship's computer). */
	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	bool IsCrewCharacter(FName Id) const;

	/** How many times this happened, in all (no tag) or about Tag. */
	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	int32 GetTimes(FName Situation, FGameplayTag Tag) const;

	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	bool IsListenerStarter() const { return bListenerIsStarter; }

	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	FName GetListenerId() const { return ListenerId; }

	/** Short name of a character of the book; the id if it is not there. */
	UFUNCTION(BlueprintPure, Category = "Crew Voices")
	FText GetShortName(FName Id) const;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Debug (voices.status). */
	void DumpToLog() const;

private:
	void HandleTrigger(int32 TriggerIndex, const FEventContext& Context);
	void FireTrigger(int32 TriggerIndex, FCrewVoiceRequest Request, double AskedAt);
	void TickIdle();
	void NoteRadio(bool bTalking);
	void ScheduleSilence();

	/** True if a reaction of this priority may be heard now. */
	bool MayTalk(int32 Priority) const;
	/** The best thing to say, with its lines ready. Marks it as said. */
	bool Choose(const FCrewVoiceRequest& Request, TArray<FCrewSpokenLine>& OutLines);
	/** Finds a speaker for each line. False if one is missing. */
	bool CastEntry(const FCrewVoiceEntry& Entry, const FCrewVoiceRequest& Request, const TArray<FCrewVoiceMember>& Cast, TArray<FName>& OutSpeakers) const;
	bool FillWords(const FText& Pattern, const TMap<FName, FText>& Words, FText& OutText) const;

	TArray<FCrewVoiceMember> GetCast() const;
	static const FCrewVoiceMember* FindMember(const TArray<FCrewVoiceMember>& Cast, FName Id);
	static FName TimesKey(FName Situation, const FGameplayTag& Tag);
	void CountTime(FName Situation, const FGameplayTagContainer& About);
	int32 GetTimesAbout(FName Situation, const FGameplayTagContainer& About) const;
	double GetNowSeconds() const;

	UPROPERTY(Transient)
	TObjectPtr<UCrewVoiceBook> Book;

	UPROPERTY(Transient)
	TObjectPtr<UObject> CastProvider;

	FCrewVoicesSaveData Data;

	FName ListenerId;
	bool bListenerIsStarter = true;
	ECrewVoicePlace Place = ECrewVoicePlace::Unknown;
	FGameplayTagContainer Topic;

	// Real time of the application, not saved: these are about what the player just heard.
	TMap<FName, double> SituationAt;
	double LastTalkAt = -1000.0;
	double HushUntil = -1000.0;
	double QuietUntil = -1000.0;
	/** Seconds of silence left before the idle situation. Counted by a timer: stops with the game. */
	float SilenceLeft = 0.f;
	/** Someone talks since then on the radio (0 = nobody). */
	double RadioTalkingSince = 0.0;
	FName LastSpeaker;

	TArray<TPair<FGameplayTag, FDelegateHandle>> Subscriptions;
	TArray<FTimerHandle> DelayTimers;
	FTimerHandle IdleTimer;
};
