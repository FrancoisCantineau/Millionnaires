#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SabotageSettings.generated.h"

class USabotageCase;

/** Project Settings > Game > Sabotage. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Sabotage"))
class SABOTAGE_API USabotageSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USabotageSettings();

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Case started by itself the first time a sabotage site or board starts playing (new game). */
	UPROPERTY(Config, EditAnywhere, Category = "Case")
	TSoftObjectPtr<USabotageCase> DefaultCase;

	UPROPERTY(Config, EditAnywhere, Category = "Case")
	bool bAutoStart = true;

	/** Event whose AdditionalTags are things the player learned (documents, logs). A learned tag
	 *  under Sabotage.Hint reveals one more trait of the culprit. Looked up by name. */
	UPROPERTY(Config, EditAnywhere, Category = "Clues")
	FName KnowledgeEventTag = TEXT("Event.Knowledge.Learned");

	/** On-screen debug lines (act prepared / committed, clue examined) until a HUD listens. */
	UPROPERTY(Config, EditAnywhere, Category = "Debug")
	bool bDebugMessages = true;
};
