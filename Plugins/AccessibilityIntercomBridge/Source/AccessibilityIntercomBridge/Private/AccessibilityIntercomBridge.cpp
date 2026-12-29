#include "AccessibilityIntercomBridge.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "IntercomStation.h"
#include "SoundCueSubsystem.h"

namespace AccessibilityIntercomBridgePrivate
{
	/** Shorter than a line stays on screen. */
	constexpr float Interval = 1.f;
}

bool UAccessibilityIntercomBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UAccessibilityIntercomBridge::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAccessibilityIntercomBridge, STATGROUP_Tickables);
}

void UAccessibilityIntercomBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Countdown -= DeltaTime;
	if (Countdown > 0.f || GetDefault<UAccessibilityPreferences>()->SoundCues == ESoundCueMode::Off)
	{
		return;
	}
	Countdown = AccessibilityIntercomBridgePrivate::Interval;
	USoundCueSubsystem* Cues = USoundCueSubsystem::Get(this);
	if (!Cues)
	{
		return;
	}
	for (TActorIterator<AIntercomStation> It(GetWorld()); It; ++It)
	{
		if (It->IsRinging())
		{
			Cues->ReportSound(TEXT("intercom_ring"), *It, It->GetActorLocation(), true);
		}
	}
}
