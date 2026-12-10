#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "InteractionInterface.h"
#include "TerminalTypes.h"
#include "TerminalSession.h"
#include "TerminalActor.generated.h"

class SWidget;
class UAudioComponent;
class UContextDataAsset;
class USceneCaptureComponent2D;
class USoundBase;
class UStaticMeshComponent;
class UTerminalDefinition;
class UTerminalScreenWidget;
class UTerminalSession;
class UTexture;
class UTextureRenderTarget2D;
class UWidgetComponent;
struct FActiveContext;
class APlayerController;
struct FEventContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnTerminalUse, ATerminalActor*, Terminal, AActor*, User);

/**
 * A computer terminal placed in the world. Interact with it: the camera settles on the screen
 * (context of Project Settings > Terminals, or ContextOverride), the keyboard drives the
 * terminal, Escape on the start page (or the Exit entry) leaves.
 *
 * Per placed terminal: its Definition (pages, files, accounts), TerminalId (save id), the actors
 * its commands and cameras use (Linked Actors: name -> actor), and its power Zone / Floor
 * (a bridge switches it off during a power cut of that zone).
 *
 * The screen is a world widget (UTerminalScreenWidget by default) drawing the session with
 * the CRT look. Put the actor's mesh on a monitor model; place ScreenWidget on its glass.
 */
UCLASS(Blueprintable)
class TERMINALS_API ATerminalActor : public AActor, public IInteractionInterface
{
	GENERATED_BODY()

public:
	ATerminalActor();

	// ---- Setup ---------------------------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UTerminalDefinition> Definition;

	/** Save id (folders opened, who is logged in). None = the actor's name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	FName TerminalId;

	/** Actors used by commands (Command.Link) and cameras (Camera entries): doors, elevators,
	 *  scene captures... The name is the one written in the definition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	TMap<FName, TSoftObjectPtr<AActor>> LinkedActors;

	/** Power zone. A bridge turns the terminal off while its zone has no power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Power")
	FGameplayTag Zone;

	/** Deck for cuts limited to one floor. -1 = any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Power")
	int32 Floor = -1;

	/** Off = battery terminal, never loses power. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Power")
	bool bNeedsPower = true;

	/** Prompt text. Empty = game text Terminals.Prompt.Use ("Use the terminal"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	FText InteractionName;

	/** Context pushed while in use. Empty = Project Settings > Terminals > Default Context. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UContextDataAsset> ContextOverride;

	/** Widget drawing the screen. Empty = UTerminalScreenWidget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	TSubclassOf<UTerminalScreenWidget> ScreenWidgetClass;

	/** Pixels of the screen texture (4:3 like an old monitor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal")
	FIntPoint ScreenResolution = FIntPoint(1024, 768);

	/** Size of a camera feed picture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Camera")
	FIntPoint CameraResolution = FIntPoint(640, 480);

	/** Too many wrong passwords: noise heard by the AI (loudness, range in cm). 0 = silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Alarm", meta = (ClampMin = "0.0"))
	float AlarmLoudness = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Alarm", meta = (ClampMin = "0.0"))
	float AlarmRange = 3000.f;

	// Sounds (empty = Project Settings > Terminals).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> KeySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> HumSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> BootSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> AcceptSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> DenySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Terminal|Sound")
	TObjectPtr<USoundBase> AlarmSound;

	// ---- Use -----------------------------------------------------------------------------------

	/** Starts using the terminal (what Interact does). */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void BeginUse(AActor* InUser);

	/** Stops using it (the camera comes back). */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void EndUse();

	UFUNCTION(BlueprintPure, Category = "Terminal")
	bool IsInUse() const;

	UFUNCTION(BlueprintPure, Category = "Terminal")
	AActor* GetUser() const { return User.Get(); }

	/** Sends a key as if typed (tests, scripted sequences, other input paths). */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SendKey(ETerminalKey Key, const FString& Char);

	UPROPERTY(BlueprintAssignable, Category = "Terminal")
	FOnTerminalUse OnUseStarted;

	UPROPERTY(BlueprintAssignable, Category = "Terminal")
	FOnTerminalUse OnUseEnded;

	// ---- Power and signal ----------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SetPowered(bool bInPowered);

	UFUNCTION(BlueprintPure, Category = "Terminal")
	bool IsPowered() const { return bPowered; }

	/** 1 = clean, 0 = no signal (interference from a storm, a damaged relay...). */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SetSignalQuality(float Quality);

	/**
	 * Signal quality given by one source (a bridge, a script). The screen uses the worst of all
	 * sources, so a storm and a damaged relay do not overwrite each other. 1 clears the source.
	 */
	UFUNCTION(BlueprintCallable, Category = "Terminal")
	void SetSignalSource(FName Source, float Quality);

	/** Worst signal quality over all sources (1 = clean). */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	float GetSignalQuality() const;

	// ---- Links and cameras ---------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Terminal")
	AActor* FindLinkedActor(FName Link) const;

	/** Linked actors that have a scene capture, in the order of Linked Actors. */
	UFUNCTION(BlueprintPure, Category = "Terminal")
	TArray<FName> GetCameraLinks() const;

	/** Starts the scene capture of a linked camera and returns its picture (null if none). */
	UTexture* StartCameraFeed(FName Link);
	void StopCameraFeed();

	UFUNCTION(BlueprintPure, Category = "Terminal")
	UTerminalSession* GetSession() const { return Session; }

	UFUNCTION(BlueprintPure, Category = "Terminal")
	FName GetTerminalId() const;

	//~ IInteractionInterface
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractionDisplayName_Implementation() const override;

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UStaticMeshComponent> Body;

	/** The glass: the screen widget is drawn here (faces +X). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UWidgetComponent> ScreenWidget;

	/** Where the camera settles while in use. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<USceneComponent> CameraViewPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terminal")
	TObjectPtr<UAudioComponent> HumAudio;

	/** Hook for the look of the use: Blueprint can add a keyboard animation, light the room... */
	UFUNCTION(BlueprintImplementableEvent, Category = "Terminal")
	void BP_OnSound(ETerminalSound Sound);

private:
	void HandleSessionExit();
	void HandleSessionSound(ETerminalSound Sound);
	void HandleContextRemoved(const FActiveContext& Context);
	void HandleExitEvent(const FEventContext& Context);
	void PlaySound(USoundBase* Override, const TSoftObjectPtr<USoundBase>& Default) const;
	void InstallKeyboard(APlayerController* PC);
	void RemoveKeyboard();
	void UpdateHum();

	UPROPERTY()
	TObjectPtr<UTerminalSession> Session;

	UPROPERTY()
	TObjectPtr<UTextureRenderTarget2D> CameraTarget;

	TWeakObjectPtr<USceneCaptureComponent2D> ActiveCapture;
	bool bCaptureWasEveryFrame = false;
	TWeakObjectPtr<UTextureRenderTarget2D> ActiveCaptureOldTarget;

	TWeakObjectPtr<AActor> User;
	FGuid ContextGuid;
	bool bPowered = true;
	bool bEnding = false;

	TSharedPtr<SWidget> KeyboardWidget;
	TWeakObjectPtr<APlayerController> KeyboardController;

	TArray<TPair<struct FGameplayTag, FDelegateHandle>> ExitSubscriptions;
	FDelegateHandle ContextRemovedHandle;

private:
	/** Signal quality per source (only sources below 1 are kept). */
	TMap<FName, float> SignalSources;
};
