#include "PlayerHUDSettings.h"

const FName HUDElement::Weapon(TEXT("Weapon"));
const FName HUDElement::Objective(TEXT("Objective"));
const FName HUDElement::Prompt(TEXT("Prompt"));
const FName HUDElement::Notices(TEXT("Notices"));
const FName HUDElement::Radio(TEXT("Radio"));
const FName HUDElement::Hurt(TEXT("Hurt"));

UPlayerHUDSettings::UPlayerHUDSettings()
{
	CheckKeys = { EKeys::V, EKeys::Gamepad_DPad_Up };
}
