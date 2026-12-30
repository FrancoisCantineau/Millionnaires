#pragma once

#include "CoreMinimal.h"
#include "GamepadSettings.h"
#include "Input/PlayerDevice.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "GamepadSubsystem.generated.h"

class APawn;
class APlayerController;
class FGamepadInputProcessor;
class UDamageType;
class UEnhancedInputLocalPlayerSubsystem;
class UGamepadLookModifier;
struct FEventContext;
struct FGameplayTag;

/** The buttons given to one of the game's mapping contexts. */
USTRUCT()
struct FGamepadContext
{
	GENERATED_BODY()

	/** The game's own. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Base;

	/** Made in memory; follows Base in and out. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Buttons;

	bool bRebindable = false;
};

/**
 * The gamepad, for the whole game: gives buttons to the actions of the settings, knows which device the player
 * holds (PlayerDevice), names and draws the buttons, makes the pad vibrate, and moves a pointer with the left stick
 * on screens made for the mouse.
 *
 * Works on contexts made in memory, put beside the game's own: disable the plugin and nothing is left of it.
 *
 * Console: pad.status, pad.style xbox|ps, pad.vibrate [strength], pad.use 0/1.
 */
UCLASS()
class GAMEPADSUPPORT_API UGamepadSubsystem : public UGameInstanceSubsystem, public FTickableGameObject, public IPlayerDeviceProvider
{
	GENERATED_BODY()

public:
	static UGamepadSubsystem* Get(const UObject* WorldContext);

	//~ USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	//~ FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	//~ IPlayerDeviceProvider
	virtual bool IsUsingGamepad() const override { return bUsingGamepad; }
	virtual FText GetKeyName(const FKey& Key) const override;
	virtual UTexture2D* GetKeyIcon(const FKey& Key) const override;
	virtual FKey GetHeldKey(const UInputAction* Action, const FKey& Key) const override;
	virtual bool WantsPressOnce() const override;

	/** The device the player just used. */
	void SetUsingGamepad(bool bGamepad);

	/** Contexts to offer in a menu of keys. */
	TArray<UInputMappingContext*> GetRebindableContexts() const;

	/** Strength is multiplied by the player's choice. Nothing if the player holds the mouse. */
	UFUNCTION(BlueprintCallable, Category = "Gamepad")
	void Vibrate(float Strength, float Seconds, bool bHeavy);

	/** The cursor is out, on a screen that does not read the gamepad. */
	bool WantsPointer() const;

	// ---- The player's choices (saved at once) ----

	UFUNCTION(BlueprintCallable, Category = "Gamepad")
	void SetButtonStyle(EGamepadButtonStyle Style);

	UFUNCTION(BlueprintCallable, Category = "Gamepad")
	void SetVibration(float Strength);

	UFUNCTION(BlueprintCallable, Category = "Gamepad")
	void SetPressOnce(bool bPressOnce);

	TArray<FString> Describe() const;

private:
	void BuildContexts();
	void AddLookModifiers();
	void RemoveLookModifiers();
	void FollowContexts(UEnhancedInputLocalPlayerSubsystem& Input) const;
	void FollowPawn(APawn* Pawn);
	void ListenToWorld(UWorld* World);
	void StopListening();
	void HandleEvent(const FEventContext& Context, const FGamepadVibration& Vibration);
	APlayerController* GetPlayer() const;

	UFUNCTION()
	void HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY(Transient)
	TArray<FGamepadContext> Contexts;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UInputAction>, TObjectPtr<UGamepadLookModifier>> LookModifiers;

	/** Icons already loaded. */
	UPROPERTY(Transient)
	mutable TMap<FSoftObjectPath, TObjectPtr<UTexture2D>> LoadedIcons;

	TWeakObjectPtr<APawn> LastPawn;
	TWeakObjectPtr<UWorld> ListenedWorld;
	TArray<TPair<FGameplayTag, FDelegateHandle>> EventHandles;
	TSharedPtr<FGamepadInputProcessor> Processor;
	bool bUsingGamepad = false;
};
