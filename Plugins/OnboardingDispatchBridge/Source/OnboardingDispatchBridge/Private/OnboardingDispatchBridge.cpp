#include "OnboardingDispatchBridge.h"

#include "Dispatch/Core/DispatchSubsystem.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "OnboardingDispatchSettings.h"
#include "OnboardingTags.h"

DEFINE_LOG_CATEGORY_STATIC(LogOnboardingDispatch, Log, All);

bool UOnboardingDispatchBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UOnboardingDispatchBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(&InWorld))
	{
		TWeakObjectPtr<UOnboardingDispatchBridge> WeakThis(this);
		CueHandle = Bus->SubscribeNative(OnboardingTags::Event_Onboarding_Cue, this, [WeakThis](const FEventContext& Context)
		{
			if (const UOnboardingDispatchBridge* Self = WeakThis.Get())
			{
				Self->HandleCue(Context.Name);
			}
		});
	}
}

void UOnboardingDispatchBridge::Deinitialize()
{
	if (UGameplayEventBus* Bus = UGameplayEventBus::Get(GetWorld()))
	{
		Bus->Unsubscribe(OnboardingTags::Event_Onboarding_Cue, CueHandle);
	}
	Super::Deinitialize();
}

void UOnboardingDispatchBridge::HandleCue(FName Cue) const
{
	const FGameplayTag* Resource = GetDefault<UOnboardingDispatchSettings>()->RequestedResources.Find(Cue);
	UDispatchSubsystem* Dispatch = Resource ? UDispatchSubsystem::Get(this) : nullptr;
	if (!Dispatch)
	{
		return;
	}
	FText Reason;
	if (!Dispatch->RequestMissionForResource(*Resource, Reason).IsValid())
	{
		UE_LOG(LogOnboardingDispatch, Warning, TEXT("Cue %s: no crew mission for %s (%s)"), *Cue.ToString(), *Resource->ToString(), *Reason.ToString());
	}
}
