#pragma once

#include "CoreMinimal.h"
#include "CrewVoicesTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "CrewVoicesDialogueBridge.generated.h"

class UDialogueSpeaker;
struct FCommsMessage;

/** Says the exchanges of the crew on the radio (UCommsSubsystem). Each line waits for the one before. */
UCLASS()
class CREWVOICESDIALOGUEBRIDGE_API UCrewVoicesDialogueBridge : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** An exchange being said. */
	struct FTalk
	{
		TArray<FCrewSpokenLine> Lines;
		int32 Current = 0;
		FName MessageId;
		double QueuedAt = 0.0;
	};

	void HandleTalk(const TArray<FCrewSpokenLine>& Lines);
	void QueueLine(FTalk& Talk);

	UFUNCTION()
	void HandleMessageEnded(const FCommsMessage& Message, bool bInterrupted);

	UDialogueSpeaker* FindSpeaker(const FCrewSpokenLine& Line);

	TArray<FTalk> Talks;
	int32 NextMessage = 0;
	FDelegateHandle TalkHandle;

	/** Speakers made for the characters without an asset. */
	UPROPERTY(Transient)
	TMap<FName, TObjectPtr<UDialogueSpeaker>> MadeSpeakers;
};
