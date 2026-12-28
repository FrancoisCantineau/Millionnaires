#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "CommsSubtitleWidget.generated.h"

class UVerticalBox;

/** One subtitle on screen. */
USTRUCT(BlueprintType)
struct DIALOGUESYSTEM_API FCommsSubtitleLine
{
	GENERATED_BODY()

	/** Who talks. Empty = nobody in particular (ship announcement). */
	UPROPERTY(BlueprintReadOnly, Category = "Comms")
	FText Speaker;

	UPROPERTY(BlueprintReadOnly, Category = "Comms")
	FLinearColor SpeakerColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Comms")
	FText Text;
};

/**
 * Subtitles at the bottom of the screen. The bare C++ class builds a plain layout; a Widget
 * Blueprint based on it can draw its own by overriding SetLines.
 */
UCLASS()
class DIALOGUESYSTEM_API UCommsSubtitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** The lines to show now, oldest first (empty = nothing). */
	UFUNCTION(BlueprintNativeEvent, Category = "Comms")
	void SetLines(const TArray<FCommsSubtitleLine>& Lines);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> LineBox;
};
