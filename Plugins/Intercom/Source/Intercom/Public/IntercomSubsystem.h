#pragma once

#include "CoreMinimal.h"
#include "Core/ISaveable.h"
#include "IntercomTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "IntercomSubsystem.generated.h"

class AIntercomStation;
class UIntercomCallerProfile;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnIntercomLineSpoken, const FText&, CallerName, const FText&, Subtitle, USoundBase*, Voice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnIntercomCallChanged, int32, CallId);

/** Lines heard from one voice: what an impostor can replay. */
USTRUCT()
struct INTERCOM_API FIntercomHeardVoice
{
	GENERATED_BODY()

	UPROPERTY()
	FText CallerName;

	UPROPERTY()
	TArray<FText> Subtitles;

	/** Same order as Subtitles (null for text-only lines). */
	UPROPERTY()
	TArray<TSoftObjectPtr<USoundBase>> Voices;
};

USTRUCT()
struct INTERCOM_API FIntercomSaveData
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<FName, FIntercomHeardVoice> Heard;

	/** Real calls the player picked up. */
	UPROPERTY()
	int32 RealCallsAnswered = 0;

	UPROPERTY()
	int32 CallsPlaced = 0;

	UPROPERTY()
	int32 ImpostorCallsPlaced = 0;
};

/**
 * The intercom network: stations, calls, questions and the voices heard. Saved (global record
 * "Intercom": the heard voices and the call counters; live calls are not saved).
 *
 * Placing a call (PlaceCall): from the station nearest the caller; it rings at every working
 * console for RingSeconds, then rings again later, Attempts times, then is missed.
 * At a console: AnswerCall (oldest ringing call), AskQuestion, HangUp. Answers come from the
 * request, then the caller profile (UIntercomCallerProfile, same CallerId), then generic ones.
 *
 * Impostors (MakeImpostorRequest + PlaceCall, see CanPlaceImpostorCall): they claim a voice
 * the player heard and answer every question with one of that voice's heard lines.
 */
UCLASS()
class INTERCOM_API UIntercomSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public ISaveable
{
	GENERATED_BODY()

public:
	static UIntercomSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsTickable() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }
	virtual bool IsTickableInEditor() const override { return false; }

	// --- Stations ---

	void RegisterStation(AIntercomStation* Station);
	void UnregisterStation(AIntercomStation* Station);
	/** A station broke or came back. */
	void NotifyStationChanged(AIntercomStation* Station);

	/** Nearest working station (consoles excluded unless bConsoles). */
	UFUNCTION(BlueprintPure, Category = "Intercom")
	AIntercomStation* FindNearestStation(FVector Location, bool bConsoles = false) const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool HasWorkingConsole() const;

	// --- Calls ---

	/** Starts a call. Returns its id, or 0 (no working console or origin). A live call from the same caller is returned instead of a second one. */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	int32 PlaceCall(const FIntercomCallRequest& Request);

	/** Picks up the oldest ringing call (one call on the line at a time). */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	bool AnswerCall();

	UFUNCTION(BlueprintCallable, Category = "Intercom")
	bool AskQuestion(FGameplayTag Question);

	/** The player hangs up the call on the line. */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	bool HangUp();

	/** The caller hangs up / stops calling (found, gone, dead). */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	void EndCallsFrom(FName CallerId);

	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool GetCall(int32 CallId, FIntercomCall& OutCall) const;

	const FIntercomCall* FindCall(int32 CallId) const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	TArray<FIntercomCall> GetCalls() const { return Calls; }

	/** 0 if none. */
	UFUNCTION(BlueprintPure, Category = "Intercom")
	int32 GetConnectedCallId() const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	int32 GetRingingCallCount() const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool HasLiveCallFrom(FName CallerId) const;

	// --- Voices and impostors ---

	/** Remembers a line as said by this voice (calls do it themselves; radios, recordings may too). */
	UFUNCTION(BlueprintCallable, Category = "Intercom")
	void RecordHeardLine(FName CallerId, const FText& CallerName, const FIntercomLine& Line);

	/** Voices an impostor could claim (heard at least once). */
	UFUNCTION(BlueprintPure, Category = "Intercom")
	TArray<FName> GetHeardCallers() const;

	/** Rationing: enough real calls heard, share and spacing of impostors respected, none on the line. */
	UFUNCTION(BlueprintPure, Category = "Intercom")
	bool CanPlaceImpostorCall() const;

	/** A call claiming CallerId's voice from Origin, opening with one of its heard lines. False if that voice was never heard. */
	bool MakeImpostorRequest(FName CallerId, AIntercomStation* Origin, FIntercomCallRequest& OutRequest) const;

	UFUNCTION(BlueprintPure, Category = "Intercom")
	UIntercomCallerProfile* FindCallerProfile(FName CallerId) const;

	/** Name to show for a call (request, profile, heard voice, id). */
	FText GetCallerName(const FIntercomCall& Call) const;

	UPROPERTY(BlueprintAssignable, Category = "Intercom")
	FOnIntercomLineSpoken OnLineSpoken;

	/** A call changed state (rings, answered, ended, missed). */
	UPROPERTY(BlueprintAssignable, Category = "Intercom")
	FOnIntercomCallChanged OnCallChanged;

	//~ ISaveable
	virtual FInstancedStruct CaptureState_Implementation() const override;
	virtual void RestoreState_Implementation(const FInstancedStruct& InState) override;

	/** Debug (intercom.list). */
	void DumpToLog() const;

private:
	struct FPendingLine
	{
		int32 CallId = 0;
		FIntercomLine Line;
		double At = 0.0;
	};

	FIntercomSaveData Data;
	TArray<FIntercomCall> Calls;
	TArray<FPendingLine> PendingLines;
	TArray<TWeakObjectPtr<AIntercomStation>> Stations;
	int32 NextCallId = 1;
	double Now = 0.0;
	double LastImpostorAt = -1.0e9;
	bool bInitialized = false;

	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UIntercomCallerProfile>> Profiles;

	FIntercomCall* FindCallMutable(int32 CallId);
	void SetCallState(FIntercomCall& Call, EIntercomCallState NewState);
	void EndCall(FIntercomCall& Call, EIntercomCallState FinalState);
	void TickCalls();
	void QueueLine(const FIntercomCall& Call, const FIntercomLine& Line, float Delay);
	void SpeakNow(const FIntercomCall& Call, const FIntercomLine& Line);
	FIntercomLine BuildOpening(const FIntercomCall& Call) const;
	FIntercomLine BuildAnswer(const FIntercomCall& Call, FGameplayTag Question) const;
	FIntercomLine PickHeardLine(FName CallerId) const;
	void RefreshConsoles();
	/** Every UIntercomCallerProfile asset, by CallerId (asset registry). */
	void LoadProfiles();
	TArray<AIntercomStation*> GetConsoles() const;
	void Publish(const FGameplayTag& EventTag, const FIntercomCall& Call, const FGameplayTag& Extra = FGameplayTag()) const;
};
