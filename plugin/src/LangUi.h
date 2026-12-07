#pragma once

#include "Lang.h"
#include "SKSEMenuFramework.h"

namespace Lang
{
	// ImGui Combo with every item translated (the items are English wording, like every other text)
	inline bool ComboT(const char* a_label, int* a_current, const char* const* a_items, int a_count)
	{
		std::vector<const char*> translated;
		translated.reserve(static_cast<std::size_t>(a_count));
		for (int i = 0; i < a_count; ++i) {
			translated.push_back(T(a_items[i]));
		}
		return ImGuiMCP::Combo(a_label, a_current, translated.data(), a_count);
	}
}
