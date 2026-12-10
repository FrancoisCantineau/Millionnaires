#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "TerminalTypes.h"
#include "TerminalStep.generated.h"

class UTerminalSession;

UENUM(BlueprintType)
enum class ETerminalStepState : uint8
{
	Running,
	/** Done: the entry opens. */
	Succeeded,
	/** Given up or failed: back to the menu. */
	Failed
};

/**
 * Something the player goes through before an entry opens, drawn on the terminal screen and
 * driven by its keys. The extension point for slow boots, a manual restart, or later a puzzle.
 * Set on an entry (Step, inline). A copy runs each time the entry is used.
 *
 * Override in C++ or Blueprint: Begin, Tick (return the state), HandleKey, BuildLines.
 * Cancel (Escape) always fails the step.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced, CollapseCategories)
class TERMINALS_API UTerminalStep : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal Step")
	void Begin(UTerminalSession* Session);

	UFUNCTION(BlueprintNativeEvent, Category = "Terminal Step")
	ETerminalStepState Tick(UTerminalSession* Session, float DeltaSeconds);

	/** A key while the step runs. Char is set for ETerminalKey::Char. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal Step")
	ETerminalStepState HandleKey(UTerminalSession* Session, ETerminalKey Key, const FString& Char);

	/** Body lines shown while the step runs. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal Step")
	TArray<FTerminalLine> BuildLines(const UTerminalSession* Session) const;

	/** Footer while the step runs (key hints). Empty = default. */
	UFUNCTION(BlueprintNativeEvent, Category = "Terminal Step")
	FText GetFooter() const;
};

/**
 * A slow operation the player has to wait for in front of the screen, exposed: "BOOTING
 * SECURITY SUBSYSTEM" with a progress bar. No skill involved; the tension comes from standing
 * still while something may come. Escape gives up.
 */
UCLASS(meta = (DisplayName = "Wait (progress bar)"))
class TERMINALS_API UTerminalStep_Wait : public UTerminalStep
{
	GENERATED_BODY()

public:
	/** Shown above the bar. Empty = game text Terminals.Step.Wait ("PLEASE WAIT"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wait")
	FText Message;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wait", meta = (ClampMin = "0.1"))
	float Seconds = 6.f;

	/** Lines printed one by one while waiting (fake log). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wait")
	TArray<FText> LogLines;

	virtual void Begin_Implementation(UTerminalSession* Session) override;
	virtual ETerminalStepState Tick_Implementation(UTerminalSession* Session, float DeltaSeconds) override;
	virtual TArray<FTerminalLine> BuildLines_Implementation(const UTerminalSession* Session) const override;

protected:
	float Elapsed = 0.f;
};
