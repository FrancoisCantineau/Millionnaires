#include "PauseMenuSettings.h"

UPauseMenuSettings::UPauseMenuSettings()
{
	PauseKeys = { EKeys::Escape, EKeys::Gamepad_Special_Right };
	EditorPauseKeys = { EKeys::F10 };
}
