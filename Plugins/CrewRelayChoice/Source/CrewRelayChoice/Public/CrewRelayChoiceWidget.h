#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CrewRosterProvider.h"
#include "CrewRelayChoiceWidget.generated.h"

class UBorder;
class UCrewRelayChoiceSubsystem;
class UTextBlock;
class UVerticalBox;

/** Black screen, one line per person, and under the list what there is to know about the one selected. */
UCLASS()
class CREWRELAYCHOICE_API UCrewRelayChoiceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Before it goes on screen. */
	void Start(UCrewRelayChoiceSubsystem* InOwner, const TArray<FCrewRelayCandidate>& InCandidates, float InSeconds);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UTextBlock* MakeText(int32 Size, bool bBold, float Opacity) const;
	void AddTo(UVerticalBox& Box, UWidget& Content, float SpaceAbove) const;
	void Select(int32 Index);
	void Confirm();
	int32 GetRowAt(const FVector2D& ScreenPosition) const;

	TWeakObjectPtr<UCrewRelayChoiceSubsystem> OwnerChoice;

	UPROPERTY(Transient)
	TArray<FCrewRelayCandidate> Candidates;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBorder>> Rows;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Details;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TimeLeft;

	int32 Selected = 0;
	float SecondsLeft = 0.f;
	int32 ShownSeconds = -1;
	/** A key still held from the fight must not choose for the player. */
	float DeafSeconds = 0.6f;
};
