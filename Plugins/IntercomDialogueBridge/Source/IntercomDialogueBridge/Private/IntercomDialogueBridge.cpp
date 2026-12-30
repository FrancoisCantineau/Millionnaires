#include "IntercomDialogueBridge.h"

#include "Comms/CommsSubtitleSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "IntercomSubsystem.h"
#include "Sound/SoundBase.h"

bool UIntercomDialogueBridge::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UIntercomDialogueBridge::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	UGameInstance* GameInstance = InWorld.GetGameInstance();
	if (UIntercomSubsystem* Intercom = GameInstance ? GameInstance->GetSubsystem<UIntercomSubsystem>() : nullptr)
	{
		Intercom->OnLineSpoken.AddDynamic(this, &UIntercomDialogueBridge::HandleLineSpoken);
		BoundIntercom = Intercom;
	}
}

void UIntercomDialogueBridge::Deinitialize()
{
	if (UIntercomSubsystem* Intercom = BoundIntercom.Get())
	{
		Intercom->OnLineSpoken.RemoveDynamic(this, &UIntercomDialogueBridge::HandleLineSpoken);
	}
	BoundIntercom.Reset();
	Super::Deinitialize();
}

void UIntercomDialogueBridge::HandleLineSpoken(const FText& CallerName, const FText& Subtitle, USoundBase* Voice)
{
	if (UCommsSubtitleSubsystem* Subtitles = UCommsSubtitleSubsystem::Get(this))
	{
		// The warm orange of the console lamp. The same for a crewmate and for what imitates one.
		const float Length = Voice ? Voice->GetDuration() : 0.f;
		Subtitles->ShowLine(CallerName, FLinearColor(1.f, 0.6f, 0.25f), Subtitle, Length < 600.f ? Length : 0.f);
	}
}
