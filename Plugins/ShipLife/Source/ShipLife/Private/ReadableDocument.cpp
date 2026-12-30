#include "ReadableDocument.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Event/GameplayEventBus.h"
#include "Kismet/GameplayStatics.h"
#include "ShipLifeSubsystem.h"
#include "ShipLifeTags.h"
#include "Sound/SoundBase.h"
#include "Text/GameTextSettings.h"

#define LOCTEXT_NAMESPACE "ReadableDocument"

AReadableDocument::AReadableDocument()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

FName AReadableDocument::GetDocumentId() const
{
	return DocumentId.IsNone() ? FName(*UWorld::RemovePIEPrefix(GetPathName())) : DocumentId;
}

bool AReadableDocument::HasBeenRead() const
{
	const UGameInstance* GI = GetGameInstance();
	const UShipLifeSubsystem* Memory = GI ? GI->GetSubsystem<UShipLifeSubsystem>() : nullptr;
	return Memory && Memory->HasRead(GetDocumentId());
}

void AReadableDocument::Interact_Implementation(AActor* Interactor)
{
	Open(Interactor);
}

FText AReadableDocument::GetInteractionDisplayName_Implementation() const
{
	if (Voice && VoiceAudio && VoiceAudio->IsPlaying())
	{
		return GameText::Get(TEXT("ShipLife.Prompt.Stop"), LOCTEXT("PromptStop", "Stop the recording"));
	}
	const FText Verb = Voice ? GameText::Get(TEXT("ShipLife.Prompt.Listen"), LOCTEXT("Listen", "Listen")) : GameText::Get(TEXT("ShipLife.Prompt.Read"), LOCTEXT("Read", "Read"));
	return Title.IsEmpty() ? Verb : FText::Format(GameText::Get(TEXT("ShipLife.Prompt.Titled"), LOCTEXT("PromptTitled", "{0}: {1}")), Verb, Title);
}

void AReadableDocument::Open(AActor* Reader)
{
	// Audio log already playing: stop it.
	if (VoiceAudio && VoiceAudio->IsPlaying())
	{
		VoiceAudio->Stop();
		return;
	}

	UGameInstance* GI = GetGameInstance();
	UShipLifeSubsystem* Memory = GI ? GI->GetSubsystem<UShipLifeSubsystem>() : nullptr;
	const bool bFirstTime = !Memory || !Memory->HasRead(GetDocumentId());
	if (Memory)
	{
		Memory->MarkRead(GetDocumentId());
	}

	if (Voice)
	{
		VoiceAudio = UGameplayStatics::SpawnSoundAttached(Voice, GetRootComponent());
	}

	if (Memory && Memory->OnDocumentOpened.IsBound())
	{
		Memory->OnDocumentOpened.Broadcast(this);
	}
	else if (GEngine)
	{
		const FString Text = FString::Printf(TEXT("%s\n%s\n\n%s"), *Title.ToString(), *Author.ToString(), *Body.ToString());
		GEngine->AddOnScreenDebugMessage(-1, 10.f, FColor(230, 220, 190), Text);
	}

	if (UGameplayEventBus* Bus = GI ? GI->GetSubsystem<UGameplayEventBus>() : nullptr)
	{
		FEventContext Context = FEventContext::Make(ShipLifeTags::Event_Document_Read, this, Reader);
		Context.Name = GetDocumentId();
		Context.AdditionalTags = KnowledgeTags;
		Context.Payload = this;
		Bus->Broadcast(ShipLifeTags::Event_Document_Read, Context);

		const FGameplayTag Learned = FGameplayTag::RequestGameplayTag(TEXT("Event.Knowledge.Learned"), /*ErrorIfNotFound*/ false);
		if (Learned.IsValid() && !KnowledgeTags.IsEmpty())
		{
			FEventContext Knowledge = FEventContext::Make(Learned, this, Reader);
			Knowledge.AdditionalTags = KnowledgeTags;
			Bus->Broadcast(Learned, Knowledge);
		}
	}

	OnOpened(Reader, bFirstTime);
}

#undef LOCTEXT_NAMESPACE
