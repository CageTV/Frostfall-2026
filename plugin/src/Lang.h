#pragma once

// Interface language, the same idea as LoS2 Control's. It follows the game's language (sLanguage in Skyrim.ini), or Settings::language when that is set.
// Every text is looked up by its English wording in Data/SKSE/Plugins/Frostfall/lang/<language>.json (UTF-8, one flat object: { "English text": "translation" }).
// A missing file or a missing key leaves the English text, so a partial translation is fine.
// Placeholders (%s %d %.1f) must stay in the translation, in the same order. A "##id" suffix on a key is kept and never translated.
#include <string>
#include <vector>

namespace Lang
{
	// The translation of a_english, or a_english itself. The pointer stays valid for the rest of the session.
	const char* T(const char* a_english);

	// "english", "japanese", ... the language in use
	std::string Name();
	// How many texts the language file gave
	int Count();
	// The languages that have a file in the lang folder (plus "english"), for the language picker.
	std::vector<std::string> Available();
	// The translations are read again (after the picker changed Settings::language).
	void Reload();
}
