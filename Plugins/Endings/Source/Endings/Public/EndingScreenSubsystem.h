#pragma once

#include "CoreMinimal.h"
#include "EndingSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "EndingScreenSubsystem.generated.h"

class APlayerController;
class UEndingWidget;

/** Puts the epilogue on screen, over the paused game, and gives the game back afterwards. */
UCLASS()
class ENDINGS_API UEndingScreenSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UEndingScreenSubsystem* Get(const UObject* WorldContextObject);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category = "Endings")
	bool IsShown() const { return Widget != nullptr; }

	/** The player stays: the game goes on where it was. */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	void GoOn();

	/** False: it could not be started, the screen stays. */
	UFUNCTION(BlueprintCallable, Category = "Endings")
	bool NewGame();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void HandleShow(const FEndingShow& What);
	void OpenScreen();
	void GiveInputBack() const;
	APlayerController* GetPlayer() const;

	UPROPERTY(Transient)
	TObjectPtr<UEndingWidget> Widget;

	FEndingShow Current;
	FDelegateHandle ShowHandle;
	bool bPausedByUs = false;
};
