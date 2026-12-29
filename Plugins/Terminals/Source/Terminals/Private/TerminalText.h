#pragma once

#include "Text/GameTextSettings.h"

/** Shared by the .cpp files of the module: one copy only, or a unity build finds the calls ambiguous. */
namespace TerminalText
{
	/** Text of Project Settings > Game Texts, or the default one. */
	inline FText Txt(const TCHAR* Key, const FText& Default)
	{
		return GameText::Get(FName(Key), Default);
	}
}
