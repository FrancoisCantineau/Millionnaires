#pragma once

#include "CoreMinimal.h"
#include "AccessibilitySettings.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "SoundCueSubsystem.generated.h"

class APlayerController;
class USoundBase;
class USoundCueWidget;
struct FEventContext;

/** One line on screen. */
struct ACCESSIBILITY_API FSoundCueLine
{
	FText Text;
	ESoundCueKind Kind = ESoundCueKind::Alert;
	/** False: no direction to show. */
	bool bArrow = false;
	/** Degrees, 0 = ahead, 90 = right. */
	float Angle = 0.f;
	float Opacity = 1.f;
};

/**
 * Writes on screen the sounds a deaf or hard of hearing player would miss: what it is, and an arrow.
 * Which sounds: SoundCues in the project settings. They come from events of the bus, from ReportSound (a
 * bridge with whatever plays the sounds), or from PlayerComfort::ReportSound (a plugin that plays its own).
 *
 * It never tells more than the sound does: a false noise is written like the real one.
 */
UCLASS()
class ACCESSIBILITY_API USoundCueSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static USoundCueSubsystem* Get(const UObject* WorldContext);

	/** A sound was heard. Id: Sound of a rule. bPlaced false: it is all around, no arrow. */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void ReportSound(FName Id, const AActor* Source, FVector Location, bool bPlaced = true);

	/** Writes a cue without any rule. */
	UFUNCTION(BlueprintCallable, Category = "Accessibility")
	void ShowCue(FName Cue, ESoundCueKind Kind, const AActor* Source, FVector Location, bool bPlaced = true);

	/** From the most important to the least. */
	const TArray<FSoundCueLine>& GetLines() const { return Lines; }

	/** What an options menu shows while the player sets them. */
	static TArray<FSoundCueLine> MakeExample();

	/** For the console: ignores the rules' distances. False when no rule has this sound or cue. */
	bool Try(FName Id);

	// UTickableWorldSubsystem
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FActiveCue
	{
		FName Cue;
		ESoundCueKind Kind = ESoundCueKind::Alert;
		TWeakObjectPtr<const AActor> Source;
		FVector Location = FVector::ZeroVector;
		bool bPlaced = false;
		double FirstTime = 0.0;
		double LastTime = 0.0;
	};

	static bool IsWritten(ESoundCueKind Kind);
	static FText GetCueText(FName Cue);
	/** The rule is the name of the asset without its number ("creature_lure_02" -> "creature_lure"). */
	void HandleSound(const AActor& Source, const USoundBase& Sound, const FVector& Location);
	void HandleEvent(int32 RuleIndex, const FEventContext& Context);
	void ApplyRule(const FSoundCueRule& Rule, const AActor* Source, const FVector& Location, bool bPlaced);
	bool GetListener(FVector& OutLocation, FRotator& OutRotation) const;
	void MakeRoom();
	void BuildLines();
	void UpdateWidget(APlayerController& PC);

	TArray<FActiveCue> Cues;
	TArray<FSoundCueLine> Lines;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventHandles;

	UPROPERTY(Transient)
	TObjectPtr<USoundCueWidget> Widget;
};
