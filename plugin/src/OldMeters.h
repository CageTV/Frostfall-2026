/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once

// The original SkyUI meters (exposure, wetness, weathersense): their position, size and colour live in Frostfall.esp globals and are
// applied to the widgets by FrostfallNative.ApplyOldMeter. These helpers let the HUD page edit them, and keep a copy in Frostfall.ini
// so the choice survives a new game (the globals themselves only live in a save).
namespace OldMeters
{
	inline constexpr int kCount = 3;

	bool Init();  // look the globals up (call after Game::Init)
	bool Ready();

	// Copy the game's current values into Settings::Get().oldMeter[i] (only while the player has not customised that meter).
	void Pull(int a_meter);

	// Write Settings::Get().oldMeter[a_meter] into the globals and move/recolour the widget.
	void Push(int a_meter);

	// Once per session, when Frostfall is running: re-apply the meters the player customised.
	void PushCustomised();

	const char* Name(int a_meter);

	// Where the real SkyUI widget is on screen, in the 1280x720 space of SkyUI's stage (measured in the game's UI, so it is right whatever the
	// anchor, fill direction or sign of the height does to the widget).
	struct Rect
	{
		bool  ok = false;
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		float pushedX = 0, pushedY = 0;  // the position the widget was last given (to follow a drag before the next push)
	};
	void SetRoot(int a_meter, const char* a_root);
	void RequestMeasure();  // ask the UI thread for fresh bounds (cheap; call every frame the page is open)
	Rect Measured(int a_meter);

	// Keeps the rotation of the customised meters (the widgets are turned in the game's UI, which SkyUI does not know about). Call every frame.
	void KeepRotation(float a_dt);

	// The display mode global (0 off, 1 always, 2 contextual) is shared by the three meters.
	int  DisplayMode();
	void SetDisplayMode(int a_mode);
}
