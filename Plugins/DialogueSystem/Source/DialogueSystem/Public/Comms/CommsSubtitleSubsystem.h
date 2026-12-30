#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Comms/CommsSubtitleWidget.h"
#include "CommsSubtitleSubsystem.generated.h"

struct FCommsMessage;

/**
 * Shows the subtitles of the radio (UCommsSubsystem) by itself. Other voices (an intercom console,
 * a crewmate in the room) add theirs with ShowLine. Look and on/off: Project Settings > Radio Subtitles.
 */
UCLASS()
class DIALOGUESYSTEM_API UCommsSubtitleSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UCommsSubtitleSubsystem* Get(const UObject* WorldContext);

	/** Shows a line for Duration seconds (0 = estimated from its length). Ignored if Text is empty. */
	UFUNCTION(BlueprintCallable, Category = "Comms")
	void ShowLine(FText Speaker, FLinearColor SpeakerColor, FText Text, float Duration = 0.f);

	/** The player changed UCommsSubtitlePreferences: the lines on screen follow. */
	UFUNCTION(BlueprintCallable, Category = "Comms")
	void ApplyPreferences();

	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

private:
	struct FLiveLine
	{
		FCommsSubtitleLine Line;
		double EndsAt = 0.0;
		bool bFromRadio = false;
	};

	UFUNCTION()
	void HandleMessageStarted(const FCommsMessage& Message, float Duration);

	UFUNCTION()
	void HandleMessageEnded(const FCommsMessage& Message, bool bInterrupted);

	void AddLine(const FCommsSubtitleLine& Line, float Duration, bool bFromRadio);
	/** Drops the lines whose time is up, then plans the next check. */
	void Expire();
	void Redraw();
	double Now() const;

	TArray<FLiveLine> LiveLines;
	FTimerHandle ExpireTimer;

	UPROPERTY(Transient)
	TObjectPtr<UCommsSubtitleWidget> Widget;
};
