#pragma once

#include <windows.h>

// ImmersiveHUD (CageTV build, 3.3.0 and newer) can decide when these bars are seen. Without it the answer is 1: nothing changes.
namespace IHudLink
{
	inline float Alpha(const char* a_id)
	{
		using Fn = float (*)(const char*);
		static const Fn fn = [] {
			const auto module = GetModuleHandleW(L"ImmersiveHUD.dll");
			return module ? reinterpret_cast<Fn>(GetProcAddress(module, "IHUD_GetAlpha")) : nullptr;
		}();
		return fn ? fn(a_id) : 1.0f;
	}
}
