# PauseMenuOnboardingBridge

Options of the tutorial, on the page Interface of the pause menu: how much help the player gets (`UOnboardingSubsystem::SetHintMode`), skip the opening, be told everything again. A change of help level applies at once and stays for the next games.

Each page shown is published on the bus (`Event.PauseMenu.PageShown`, Name = page id), so opening the menu can be the proof of a lesson. The key of the menu is available in hint texts as `{MenuKey}`.
