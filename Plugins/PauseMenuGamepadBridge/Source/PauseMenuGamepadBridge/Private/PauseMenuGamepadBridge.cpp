#include "PauseMenuGamepadBridge.h"

#include "GamepadSettings.h"
#include "GamepadSubsystem.h"
#include "InputMappingContext.h"
#include "PauseMenuKeys.h"
#include "PauseMenuOptions.h"
#include "PauseMenuSubsystem.h"
#include "PauseMenuTypes.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "PauseMenuGamepadBridge"

void UPauseMenuGamepadBridge::Initialize(FSubsystemCollectionBase& Collection)
{
	UPauseMenuSubsystem* Menu = Collection.InitializeDependency<UPauseMenuSubsystem>();
	Super::Initialize(Collection);
	if (Menu)
	{
		Menu->OnGatherOptions.AddUObject(this, &UPauseMenuGamepadBridge::Gather);
	}
}

void UPauseMenuGamepadBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(this);
	const UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this);
	const UPauseMenuOptions* Options = Menu ? Menu->GetOptions() : nullptr;
	UPauseMenuKeys* Keys = Options ? Options->GetKeys() : nullptr;
	if (!Gamepad || !Keys)
	{
		return;
	}
	for (UInputMappingContext* Context : Gamepad->GetRebindableContexts())
	{
		Keys->AddContext(Context); // nothing if it is known already (another level)
	}
}

void UPauseMenuGamepadBridge::Deinitialize()
{
	if (UPauseMenuSubsystem* Menu = UPauseMenuSubsystem::Get(this))
	{
		Menu->OnGatherOptions.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UPauseMenuGamepadBridge::Gather(FPauseMenuRows& Rows)
{
	UGamepadSubsystem* Gamepad = UGamepadSubsystem::Get(this);
	if (!Gamepad)
	{
		return;
	}
	const FName Page = PauseMenuPage::Controls;
	Rows.AddHeading(Page, GameText::Get(TEXT("PauseMenu.Gamepad"), LOCTEXT("Gamepad", "Gamepad")));
	Rows.AddChoice(Page, TEXT("GamepadStyle"), GameText::Get(TEXT("PauseMenu.Gamepad.Style"), LOCTEXT("Style", "Names of the buttons")),
		{
			GameText::Get(TEXT("PauseMenu.Gamepad.Style.Xbox"), LOCTEXT("Xbox", "Xbox")),
			GameText::Get(TEXT("PauseMenu.Gamepad.Style.PlayStation"), LOCTEXT("PlayStation", "PlayStation"))
		},
		[]() { return static_cast<int32>(GetDefault<UGamepadPreferences>()->ButtonStyle); },
		[Gamepad](int32 Value) { Gamepad->SetButtonStyle(Value == 1 ? EGamepadButtonStyle::PlayStation : EGamepadButtonStyle::Xbox); }, 0);
	Rows.AddSlider(Page, TEXT("GamepadVibration"), GameText::Get(TEXT("PauseMenu.Gamepad.Vibration"), LOCTEXT("Vibration", "Vibration")), 0.f, 1.f, 0.1f,
		[]() { return GetDefault<UGamepadPreferences>()->Vibration; },
		[Gamepad](float Value)
		{
			Gamepad->SetVibration(Value);
			Gamepad->Vibrate(0.6f, 0.2f, true); // to feel the choice
		}, 1.f);
	Rows.AddToggle(Page, TEXT("GamepadPressOnce"), GameText::Get(TEXT("PauseMenu.Gamepad.PressOnce"), LOCTEXT("PressOnce", "Run and crouch with one press")),
		[]() { return GetDefault<UGamepadPreferences>()->bPressOnce; }, [Gamepad](bool bValue) { Gamepad->SetPressOnce(bValue); }, true)
		.Help = GameText::Get(TEXT("PauseMenu.Gamepad.PressOnce.Help"), LOCTEXT("PressOnceHelp", "Gamepad in hand: a first press starts, a second one stops. The keyboard keeps its own choice, on the Accessibility page."));
}

#undef LOCTEXT_NAMESPACE
