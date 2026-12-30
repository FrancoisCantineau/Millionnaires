#include "TerminalActor.h"

#include "ContextComponent.h"
#include "ContextTransitionComponent.h"
#include "Data/ContextDataAsset.h"
#include "Data/ContextStructData.h"
#include "Event/GameplayEventBus.h"
#include "STerminalKeyboard.h"
#include "Text/GameTextSettings.h"
#include "TerminalDefinition.h"
#include "TerminalScreenWidget.h"
#include "TerminalSession.h"
#include "TerminalSettings.h"
#include "TerminalSubsystem.h"
#include "TerminalTags.h"
#include "TerminalsLog.h"

#include "Components/AudioComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Noise/GameplayNoiseSubsystem.h"
#include "Sound/SoundBase.h"

#define LOCTEXT_NAMESPACE "Terminals"

ATerminalActor::ATerminalActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;

	ScreenWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("ScreenWidget"));
	ScreenWidget->SetupAttachment(RootComponent);
	ScreenWidget->SetWidgetSpace(EWidgetSpace::World);
	ScreenWidget->SetDrawSize(FVector2D(1024.f, 768.f));
	// 1024 x 768 px at 0.04 = a 41 x 31 cm screen.
	ScreenWidget->SetRelativeScale3D(FVector(0.04f));
	ScreenWidget->SetRelativeLocation(FVector(10.f, 0.f, 40.f));
	ScreenWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ScreenWidget->SetGenerateOverlapEvents(false);

	CameraViewPoint = CreateDefaultSubobject<USceneComponent>(TEXT("CameraViewPoint"));
	CameraViewPoint->SetupAttachment(RootComponent);
	CameraViewPoint->SetRelativeLocation(FVector(70.f, 0.f, 40.f));
	CameraViewPoint->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));

	HumAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("HumAudio"));
	HumAudio->SetupAttachment(RootComponent);
	HumAudio->bAutoActivate = false;
}

FName ATerminalActor::GetTerminalId() const
{
	return TerminalId.IsNone() ? GetFName() : TerminalId;
}

void ATerminalActor::BeginPlay()
{
	Super::BeginPlay();

	Session = NewObject<UTerminalSession>(this, TEXT("Session"));
	Session->OnExitRequested.AddUObject(this, &ATerminalActor::HandleSessionExit);
	Session->OnSound.AddUObject(this, &ATerminalActor::HandleSessionSound);
	Session->SetPowered(bPowered);
	Session->SetSignalQuality(GetSignalQuality());
	Session->Setup(this, Definition);

	TSubclassOf<UUserWidget> WidgetClass = ScreenWidgetClass ? TSubclassOf<UUserWidget>(ScreenWidgetClass) : TSubclassOf<UUserWidget>(UTerminalScreenWidget::StaticClass());
	ScreenWidget->SetDrawSize(FVector2D(FMath::Max(64, ScreenResolution.X), FMath::Max(48, ScreenResolution.Y)));
	ScreenWidget->SetWidgetClass(WidgetClass);
	ScreenWidget->InitWidget();
	if (UTerminalScreenWidget* Screen = Cast<UTerminalScreenWidget>(ScreenWidget->GetUserWidgetObject()))
	{
		Screen->SetSession(Session);
	}

	if (!HumSound)
	{
		HumSound = UTerminalSettings::Get()->HumSound.LoadSynchronous();
	}
	if (HumSound)
	{
		HumAudio->SetSound(HumSound);
	}
	UpdateHum();

	// Last: bridges set the power of the terminal when it registers.
	if (UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(this))
	{
		Subsystem->RegisterTerminal(this);
	}
}

void ATerminalActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsInUse())
	{
		EndUse();
	}
	RemoveKeyboard();
	StopCameraFeed();
	if (UTerminalSubsystem* Subsystem = UTerminalSubsystem::Get(this))
	{
		Subsystem->UnregisterTerminal(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ATerminalActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Session)
	{
		Session->Tick(DeltaSeconds);
	}

	// Keep the keys: a click in the viewport or a menu may take the focus away.
	if (KeyboardWidget.IsValid() && FSlateApplication::IsInitialized()
		&& FSlateApplication::Get().GetKeyboardFocusedWidget() != KeyboardWidget)
	{
		FSlateApplication::Get().SetAllUserFocus(KeyboardWidget, EFocusCause::SetDirectly);
	}
}

// ---- Interaction -------------------------------------------------------------------------------

void ATerminalActor::Interact_Implementation(AActor* Interactor)
{
	BeginUse(Interactor);
}

FText ATerminalActor::GetInteractionDisplayName_Implementation() const
{
	if (!InteractionName.IsEmpty())
	{
		return InteractionName;
	}
	return GameText::Get(TEXT("Terminals.Prompt.Use"), LOCTEXT("PromptUse", "Use the terminal"));
}

bool ATerminalActor::IsInUse() const
{
	return User.IsValid();
}

void ATerminalActor::BeginUse(AActor* InUser)
{
	if (!InUser || IsInUse() || !Session)
	{
		return;
	}
	User = InUser;
	bEnding = false;

	// Camera on the screen, movement locked: the context of the settings.
	UContextDataAsset* ContextAsset = ContextOverride ? ContextOverride.Get() : UTerminalSettings::Get()->DefaultContext.LoadSynchronous();
	UContextComponent* Contexts = InUser->FindComponentByClass<UContextComponent>();
	if (Contexts && ContextAsset)
	{
		FActiveContext Context;
		Context.Definition = ContextAsset;
		Context.Source = this;
		Context.ViewTarget = this;
		Context.SnapTarget = CameraViewPoint;
		Context.InteractionPoint = ScreenWidget;
		Context.LookTarget = ScreenWidget;
		const FContextHandle Handle = Contexts->AddContext(Context);
		ContextGuid = Handle.Guid;
		if (Handle.IsValid())
		{
			ContextRemovedHandle = Contexts->OnContextRemoved.AddUObject(this, &ATerminalActor::HandleContextRemoved);
		}
	}
	else
	{
		UE_LOG(LogTerminals, Warning, TEXT("[Terminals] %s: no context pushed (user without Context Component, or no Default Context in Project Settings > Terminals)."), *GetName());
	}

	if (const APawn* Pawn = Cast<APawn>(InUser))
	{
		InstallKeyboard(Cast<APlayerController>(Pawn->GetController()));
	}

	// Thrown out when going down, hit...
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const FName& EventName : UTerminalSettings::Get()->ExitOnEvents)
		{
			const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(EventName, false);
			if (!Tag.IsValid())
			{
				continue; // the plugin that publishes it is off
			}
			TWeakObjectPtr<ATerminalActor> WeakThis(this);
			const FDelegateHandle Handle = Bus->SubscribeNative(Tag, this, [WeakThis](const FEventContext& Context)
			{
				if (ATerminalActor* Self = WeakThis.Get())
				{
					Self->HandleExitEvent(Context);
				}
			});
			ExitSubscriptions.Add(TPair<FGameplayTag, FDelegateHandle>(Tag, Handle));
		}
		Bus->PublishEventWithDetails(TerminalTags::Event_Terminal_Opened, this, FGameplayTagContainer(), 0.f, GetTerminalId(), InUser);
	}

	Session->Open(InUser);
	OnUseStarted.Broadcast(this, InUser);
}

void ATerminalActor::EndUse()
{
	if (!IsInUse() || bEnding)
	{
		return;
	}
	bEnding = true;

	AActor* OldUser = User.Get();
	UContextComponent* Contexts = OldUser ? OldUser->FindComponentByClass<UContextComponent>() : nullptr;
	if (Contexts && ContextRemovedHandle.IsValid())
	{
		Contexts->OnContextRemoved.Remove(ContextRemovedHandle);
		ContextRemovedHandle.Reset();
	}
	if (Contexts && ContextGuid.IsValid())
	{
		FContextHandle Handle;
		Handle.Guid = ContextGuid;
		if (UContextTransitionComponent* Transition = OldUser->FindComponentByClass<UContextTransitionComponent>())
		{
			Transition->RequestContextExit(Handle, nullptr);
		}
		else
		{
			Contexts->RemoveContext(Handle);
		}
	}
	ContextGuid.Invalidate();

	RemoveKeyboard();

	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Sub : ExitSubscriptions)
		{
			Bus->Unsubscribe(Sub.Key, Sub.Value);
		}
		Bus->PublishEventWithDetails(TerminalTags::Event_Terminal_Closed, this, FGameplayTagContainer(), 0.f, GetTerminalId(), OldUser);
	}
	ExitSubscriptions.Reset();

	if (Session)
	{
		Session->Close();
	}
	StopCameraFeed();
	User.Reset();
	bEnding = false;
	OnUseEnded.Broadcast(this, OldUser);
}

void ATerminalActor::HandleContextRemoved(const FActiveContext& Context)
{
	// Left by another way (the context's own exit input, a scripted pop): clean up.
	if (Context.Handle.Guid == ContextGuid && !bEnding)
	{
		ContextGuid.Invalidate();
		EndUse();
	}
}

void ATerminalActor::HandleSessionExit()
{
	EndUse();
}

void ATerminalActor::HandleExitEvent(const FEventContext& Context)
{
	AActor* Current = User.Get();
	if (Current && (Context.Sender.Get() == Current || Context.Instigator.Get() == Current))
	{
		EndUse();
	}
}

void ATerminalActor::SendKey(ETerminalKey Key, const FString& Char)
{
	if (Session)
	{
		Session->HandleKey(Key, Char);
	}
}

// ---- Keyboard ----------------------------------------------------------------------------------

void ATerminalActor::InstallKeyboard(APlayerController* PC)
{
	if (!PC || !PC->IsLocalController() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport)
	{
		return;
	}
	TWeakObjectPtr<ATerminalActor> WeakThis(this);
	TSharedRef<STerminalKeyboard> Keyboard = SNew(STerminalKeyboard)
		.OnKey_Lambda([WeakThis](ETerminalKey Key, const FString& Char)
		{
			if (ATerminalActor* Self = WeakThis.Get())
			{
				Self->SendKey(Key, Char);
			}
		});
	KeyboardWidget = Keyboard;
	KeyboardController = PC;
	Viewport->AddViewportWidgetContent(Keyboard, 1000);

	FInputModeGameAndUI Mode;
	Mode.SetWidgetToFocus(Keyboard);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);
	Mode.SetHideCursorDuringCapture(true);
	PC->SetInputMode(Mode);
	FSlateApplication::Get().SetAllUserFocus(Keyboard, EFocusCause::SetDirectly);
}

void ATerminalActor::RemoveKeyboard()
{
	if (!KeyboardWidget.IsValid())
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* Viewport = World->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(KeyboardWidget.ToSharedRef());
		}
	}
	if (APlayerController* PC = KeyboardController.Get())
	{
		PC->SetInputMode(FInputModeGameOnly());
	}
	KeyboardWidget.Reset();
	KeyboardController.Reset();
}

// ---- Power, signal, sounds ---------------------------------------------------------------------

void ATerminalActor::SetPowered(bool bInPowered)
{
	if (!bNeedsPower)
	{
		bInPowered = true;
	}
	if (bPowered == bInPowered)
	{
		return;
	}
	bPowered = bInPowered;
	if (Session)
	{
		Session->SetPowered(bPowered);
	}
	UpdateHum();
}

void ATerminalActor::SetSignalQuality(float Quality)
{
	SetSignalSource(TEXT("Default"), Quality);
}

void ATerminalActor::SetSignalSource(FName Source, float Quality)
{
	Quality = FMath::Clamp(Quality, 0.f, 1.f);
	if (Quality >= 1.f)
	{
		SignalSources.Remove(Source);
	}
	else
	{
		SignalSources.Add(Source, Quality);
	}
	if (Session)
	{
		Session->SetSignalQuality(GetSignalQuality());
	}
}

float ATerminalActor::GetSignalQuality() const
{
	float Worst = 1.f;
	for (const TPair<FName, float>& Pair : SignalSources)
	{
		Worst = FMath::Min(Worst, Pair.Value);
	}
	return Worst;
}

void ATerminalActor::UpdateHum()
{
	if (!HumAudio || !HumAudio->GetSound())
	{
		return;
	}
	if (bPowered && !HumAudio->IsPlaying())
	{
		HumAudio->Play();
	}
	else if (!bPowered && HumAudio->IsPlaying())
	{
		HumAudio->Stop();
	}
}

void ATerminalActor::PlaySound(USoundBase* Override, const TSoftObjectPtr<USoundBase>& Default) const
{
	USoundBase* Sound = Override ? Override : Default.LoadSynchronous();
	if (Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, ScreenWidget->GetComponentLocation());
	}
}

void ATerminalActor::HandleSessionSound(ETerminalSound Sound)
{
	const UTerminalSettings* Settings = UTerminalSettings::Get();
	switch (Sound)
	{
	case ETerminalSound::Key: PlaySound(KeySound, Settings->KeySound); break;
	case ETerminalSound::Accept: PlaySound(AcceptSound, Settings->AcceptSound); break;
	case ETerminalSound::Deny: PlaySound(DenySound, Settings->DenySound); break;
	case ETerminalSound::Boot: PlaySound(BootSound, Settings->BootSound); break;
	case ETerminalSound::Alarm:
		PlaySound(AlarmSound, Settings->AlarmSound);
		if (AlarmLoudness > 0.f)
		{
			UGameplayNoiseSubsystem::Report(this, GetActorLocation(), AlarmLoudness, User.IsValid() ? User.Get() : this, AlarmRange,
				TEXT("TerminalAlarm"));
		}
		break;
	}
	BP_OnSound(Sound);
}

// ---- Links and cameras -------------------------------------------------------------------------

AActor* ATerminalActor::FindLinkedActor(FName Link) const
{
	if (Link.IsNone())
	{
		return nullptr;
	}
	const TSoftObjectPtr<AActor>* Found = LinkedActors.Find(Link);
	return Found ? Found->Get() : nullptr;
}

TArray<FName> ATerminalActor::GetCameraLinks() const
{
	TArray<FName> Out;
	for (const TPair<FName, TSoftObjectPtr<AActor>>& Pair : LinkedActors)
	{
		const AActor* Actor = Pair.Value.Get();
		if (Actor && Actor->FindComponentByClass<USceneCaptureComponent2D>())
		{
			Out.Add(Pair.Key);
		}
	}
	Out.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
	return Out;
}

UTexture* ATerminalActor::StartCameraFeed(FName Link)
{
	StopCameraFeed();
	AActor* Camera = FindLinkedActor(Link);
	USceneCaptureComponent2D* Capture = Camera ? Camera->FindComponentByClass<USceneCaptureComponent2D>() : nullptr;
	if (!Capture || !bPowered)
	{
		return nullptr;
	}
	if (!CameraTarget)
	{
		CameraTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("CameraFeed"));
		CameraTarget->RenderTargetFormat = RTF_RGBA8;
		CameraTarget->ClearColor = FLinearColor::Black;
		CameraTarget->InitAutoFormat(FMath::Max(64, CameraResolution.X), FMath::Max(48, CameraResolution.Y));
		CameraTarget->UpdateResourceImmediate(true);
	}
	ActiveCapture = Capture;
	ActiveCaptureOldTarget = Capture->TextureTarget.Get();
	bCaptureWasEveryFrame = Capture->bCaptureEveryFrame;
	Capture->TextureTarget = CameraTarget;
	Capture->bCaptureEveryFrame = true;
	Capture->CaptureScene();
	return CameraTarget;
}

void ATerminalActor::StopCameraFeed()
{
	if (USceneCaptureComponent2D* Capture = ActiveCapture.Get())
	{
		Capture->bCaptureEveryFrame = bCaptureWasEveryFrame;
		Capture->TextureTarget = ActiveCaptureOldTarget.Get();
	}
	ActiveCapture.Reset();
	ActiveCaptureOldTarget.Reset();
}

#undef LOCTEXT_NAMESPACE
