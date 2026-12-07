/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "Menu.h"
#include "Game.h"
#include "ItemCard.h"
#include "Hud.h"
#include "NativeMcm.h"
#include "OldMeters.h"
#include "Settings.h"

#include "SKSEMenuFramework.h"
#include "LangUi.h"
#include "BarKit.h"
#include "Skins.h"

namespace Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		constexpr const char* kLogoPath = "Data\\Interface\\frostfall\\frostfall_logo.png";

		void Logo()
		{
			static ImTextureID tex = SKSEMenuFramework::LoadTexture(kLogoPath);
			if (!tex) {
				return;
			}
			const float avail = GetContentRegionAvail().x;
			const float w = std::min(avail, 460.0f);
			SetCursorPosX(GetCursorPosX() + (avail - w) * 0.5f);
			Image(tex, ImVec2(w, w * 100.0f / 460.0f), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0.80f, 0.86f, 0.95f, 1.0f));
			Spacing();
		}

		bool Changed(bool a_changed)
		{
			if (a_changed) {
				Hud::MarkSettingsDirty();
			}
			return a_changed;
		}

		template <class F>
		bool Changed(bool a_changed, F&& a_after)
		{
			if (Changed(a_changed)) {
				a_after();
			}
			return a_changed;
		}

		// Menu language: follows the game by default; any file in Data/SKSE/Plugins/Frostfall/lang can be picked.
		void DrawLanguage()
		{
			auto&                           s = Settings::Get();
			static std::vector<std::string> langs = Lang::Available();
			const bool                      automatic = s.language.empty() || s.language == "auto";
			auto                            shown = [](std::string a_name) {
                if (!a_name.empty()) {
                    a_name[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(a_name[0])));
                }
                return a_name;
			};
			const std::string preview = automatic ? std::string(Lang::T("Automatic (follow the game)")) + " - " + shown(Lang::Name()) : shown(s.language);
			if (BeginCombo(Lang::T("Language"), preview.c_str())) {
				if (Selectable(Lang::T("Automatic (follow the game)"), automatic)) {
					s.language.clear();
					Lang::Reload();
					Hud::MarkSettingsDirty();
				}
				for (const auto& l : langs) {
					if (Selectable(shown(l).c_str(), !automatic && s.language == l)) {
						s.language = l;
						Lang::Reload();
						Hud::MarkSettingsDirty();
					}
				}
				EndCombo();
			} else {
				langs = Lang::Available();
			}
			if (IsItemHovered()) {
				SetTooltip("%s", Lang::T("Translations are files in Data/SKSE/Plugins/Frostfall/lang. A language with its own letters (Russian, Japanese, Chinese, ...) also needs its font switched on in SKSEMenuFramework.ini, under [Fonts]."));
			}
			Separator();
		}

		void __stdcall RenderOverview()
		{
			auto& s = Settings::Get();
			Logo();
			DrawLanguage();

			if (!Game::Ready()) {
				TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), Lang::T("Frostfall.esp is not loaded."));
				return;
			}

			const bool running = Game::IsRunning();
			if (running) {
				TextColored(ImVec4(0.55f, 0.85f, 1.0f, 1.0f), Lang::T("Frostfall is running."));
			} else {
				TextColored(ImVec4(0.75f, 0.75f, 0.75f, 1.0f), Lang::T("Frostfall is not running."));
			}
			SameLine();
			if (Button(running ? Lang::T("Stop Frostfall") : Lang::T("Start Frostfall"))) {
				OpenPopup(Lang::T("Frostfall##confirm"));
			}
			if (BeginPopupModal(Lang::T("Frostfall##confirm"), nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
				Text(running ? Lang::T("Stop Frostfall? Exposure, wetness and all survival effects will be turned off.") :
				               Lang::T("Start Frostfall now?"));
				if (Button(Lang::T("Yes"), ImVec2(120, 0))) {
					running ? Game::StopFrostfall() : Game::StartFrostfall();
					CloseCurrentPopup();
				}
				SameLine();
				if (Button(Lang::T("Cancel"), ImVec2(120, 0))) {
					CloseCurrentPopup();
				}
				EndPopup();
			}

			Spacing();
			Changed(Checkbox(Lang::T("Start automatically on new games"), &s.autoStart));
			TextWrapped(Lang::T("Frostfall starts the first time you step outside, after character creation and any intro. "
			            "It never restarts a game where Frostfall was stopped on purpose."));

			Spacing();
			Separator();
			Text(Lang::T("Right now"));
			const auto& g = Game::G();
			Text(Lang::T("Exposure     %.0f / %.0f"), Game::Value(g.exposure), Game::Value(g.exposureMax, 100.0f));
			Text(Lang::T("Wetness      %.0f / %.0f"), Game::Value(g.wetness), Game::Value(g.wetnessMax, 750.0f));
			Text(Lang::T("Temperature  %.0f / %.0f"), Game::Value(g.tempLevel), Game::Value(g.tempLevelMax, 10.0f));
			Text(Lang::T("Warmth       %.0f"), Game::Value(g.warmth));
			Text(Lang::T("Coverage     %.0f"), Game::Value(g.coverage));

			Spacing();
			Separator();
			TextWrapped(Lang::T("Frostfall's settings are on the pages in this section: Gameplay, Interface, HUD, Advanced and Profiles. "
			            "Only the Equipment page (the per-armor warmth and coverage editor) is still in the SkyUI Mod Configuration Menu."));
		}

		void __stdcall RenderGameplay() { NativeMcm::DrawPage(0); }
		void __stdcall RenderInterface() { NativeMcm::DrawPage(1); }

		void __stdcall RenderAdvanced()
		{
			NativeMcm::DrawPage(2);
			NativeMcm::DrawAdvancedExtras();
		}

		void __stdcall RenderProfiles() { NativeMcm::DrawProfiles(); }

		// Drawn every frame whether or not the menu is open: flushes profile writes a moment after the last change, then draws the bars.
		void __stdcall Frame()
		{
			NativeMcm::Tick(std::clamp(GetIO()->DeltaTime, 0.0f, 0.1f));
			Hud::Render();
		}


		// The original SkyUI meters: position, size, colour and fill of each, with mouse dragging on the screen.
		// After an anchor change the number in "Horizontal"/"Vertical" means another edge of the meter, which makes it jump. These put it back where it
		// was: the DLL measures the real widget, and the position is corrected until it is on the old spot again.
		struct Realign
		{
			bool                       active = false;
			OldMeters::Rect            target;
			int                        tries = 0;
			double                     next = 0.0;
		};
		Realign realign[OldMeters::kCount];

		void StartRealign(int a_m, const OldMeters::Rect& a_before)
		{
			if (!a_before.ok) {
				return;
			}
			realign[a_m] = { true, a_before, 0, GetTime() + 1.0 };
		}

		void DrawOldMeters()
		{
			auto& s = Settings::Get();
			Separator();
			Text(Lang::T("Original SkyUI meters"));
			if (!OldMeters::Ready()) {
				TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), Lang::T("Frostfall.esp is not loaded, so the meters cannot be changed."));
				return;
			}
			static bool primed = false;
			if (!primed) {  // tell the DLL where each widget is (the first apply reports it)
				primed = true;
				for (int m = 0; m < OldMeters::kCount; ++m) {
					OldMeters::Pull(m);
					OldMeters::Push(m);
				}
			}
			TextWrapped(Lang::T("Unlock one meter, then click it on the screen and drag it where you want it. The sliders do the same, to the pixel. "
			            "Positions are in SkyUI's 1280 x 720 screen space (it can go past the edges, because the visible meter sits beside its anchor point); the anchor says which point the position is (changing it keeps the meter where it is)."));
			static const char* displayModes[] = { "Off", "Always on", "Contextual (shown when something changes)" };
			int                displayMode = std::clamp(OldMeters::DisplayMode(), 0, 2);
			if (Lang::ComboT(Lang::T("Meter display"), &displayMode, displayModes, 3)) {
				OldMeters::SetDisplayMode(displayMode);
				s.oldMeterDisplay = displayMode;
				Hud::MarkSettingsDirty();
				Game::RefreshOldMeters();
			}
			TextWrapped(Lang::T("Contextual meters only appear for a few seconds after something changes. Choose Always on to see them while you place them."));
			static const char*  fills[] = { "Left", "Right", "Both" };
			static const char*  hAnchors[] = { "Left", "Right", "Center" };
			static const char*  vAnchors[] = { "Top", "Bottom", "Center" };
			static bool         pending[OldMeters::kCount] = {};
			static double       lastPush[OldMeters::kCount] = {};
			for (int m = 0; m < OldMeters::kCount; ++m) {
				auto& o = s.oldMeter[m];
				OldMeters::Pull(m);
				PushID(100 + m);
				Separator();
				Text("%s", OldMeters::Name(m));
				if (Hud::EditTarget() == 10 + m) {
					if (Button(Lang::T("Lock"))) {
						Hud::EditTarget() = -1;
					}
					SameLine();
					TextDisabled(Lang::T("Unlocked: drag it on the screen."));
				} else if (Button(Lang::T("Unlock to move with the mouse"))) {
					Hud::EditTarget() = 10 + m;
				}
				bool changed = false;
				changed |= SliderFloat(Lang::T("Horizontal"), &o.x, -500.0f, 1800.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Vertical"), &o.y, -500.0f, 1220.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Width"), &o.width, 20.0f, 800.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Height"), &o.height, -120.0f, 120.0f, "%.0f");
				changed |= SliderFloat(Lang::T("Opacity (%)"), &o.opacity, 0.0f, 100.0f, "%.0f");
				float rgb[3] = { static_cast<float>((o.color >> 16) & 0xFF) / 255.0f, static_cast<float>((o.color >> 8) & 0xFF) / 255.0f, static_cast<float>(o.color & 0xFF) / 255.0f };
				if (ColorEdit3(Lang::T("Colour"), rgb)) {
					o.color = (static_cast<int>(std::clamp(rgb[0], 0.0f, 1.0f) * 255.0f + 0.5f) << 16) | (static_cast<int>(std::clamp(rgb[1], 0.0f, 1.0f) * 255.0f + 0.5f) << 8) |
					          static_cast<int>(std::clamp(rgb[2], 0.0f, 1.0f) * 255.0f + 0.5f);
					changed = true;
				}
				changed |= Lang::ComboT(Lang::T("Fills from"), &o.fill, fills, 3);
				if (changed) {
					realign[m].active = false;  // the player is editing: do not fight their values
				}
				const auto before = OldMeters::Measured(m);
				static OldMeters::Rect sliderBefore[OldMeters::kCount];
				if (SliderFloat(Lang::T("Rotation (degrees)"), &o.rotation, -180.0f, 180.0f, "%.0f")) {
					changed = true;
				}
				if (IsItemActivated()) {
					sliderBefore[m] = before;
				}
				if (IsItemDeactivatedAfterEdit()) {
					StartRealign(m, sliderBefore[m]);
					realign[m].next = GetTime() + 1.5;
				}
				if (IsItemHovered()) {
					SetTooltip(Lang::T("-90 or 90 stands the meter upright. It turns around its anchor, and stays where it is on the screen."));
				}
				if (Button(Lang::T("Horizontal"))) {
					o.rotation = 0.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				SameLine();
				if (Button(Lang::T("Upright (fills upwards)"))) {
					o.rotation = -90.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				SameLine();
				if (Button(Lang::T("Upright (fills downwards)"))) {
					o.rotation = 90.0f;
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.5;
				}
				const bool anchorChanged = Lang::ComboT(Lang::T("Position is its"), &o.hAnchor, hAnchors, 3) | Lang::ComboT(Lang::T("Position is its (vertical)"), &o.vAnchor, vAnchors, 3);
				if (anchorChanged) {
					changed = true;
					StartRealign(m, before);
					realign[m].next = GetTime() + 1.0;
				}
				// keep the visible meter on its old spot after an anchor change
				if (auto& r = realign[m]; r.active && GetTime() >= r.next) {
					const auto real = OldMeters::Measured(m);
					const float dx = r.target.x0 - real.x0, dy = r.target.y0 - real.y0;
					if (!real.ok || r.tries >= 5 || (std::abs(dx) < 1.0f && std::abs(dy) < 1.0f) || std::abs(dx) > 600.0f || std::abs(dy) > 400.0f) {
						r.active = false;
					} else {
						o.x = std::clamp(o.x + dx, -500.0f, 1800.0f);
						o.y = std::clamp(o.y + dy, -500.0f, 1220.0f);
						++r.tries;
						r.next = GetTime() + 1.0;
						pending[m] = true;
						changed = true;
					}
				}
				if (changed) {
					o.custom = true;
					pending[m] = true;
					Hud::MarkSettingsDirty();
				}
				// move the real widget while a slider is dragged, but not every frame; the last value always goes through
				if (pending[m] && (GetTime() - lastPush[m] > 0.25 || !IsMouseDown(0))) {
					pending[m] = false;
					lastPush[m] = GetTime();
					OldMeters::Push(m);
				}
				PopID();
			}
		}

		// Skin of the Frostfall bars: a folder under Data/Interface/frostfall/Skins with a skin.ini (and optionally its own icons).
		void DrawSkins()
		{
			auto&              s = Settings::Get();
			static std::vector<std::string> names = Skins::List();
			static std::string              shown;  // name of the skin the info below was read for
			static Skins::Skin              info;
			if (shown != s.skin) {
				shown = s.skin;
				info = Skins::Resolve(s.skin);
			}
			int current = 0;
			for (int i = 0; i < static_cast<int>(names.size()); ++i) {
				if (names[i] == s.skin) {
					current = i;
				}
			}
			Separator();
			Text(Lang::T("Skin"));
			const bool originals = !s.hudEnabled;
			if (BeginCombo(Lang::T("Bar skin"), info.name.c_str())) {
				for (int i = 0; i < static_cast<int>(names.size()); ++i) {
					const auto label = Skins::Resolve(names[i]).name;
					if (Selectable(label.c_str(), i == current)) {
						s.skin = names[i];
						Hud::MarkSettingsDirty();
					}
				}
				EndCombo();
			}
			if (!info.author.empty()) {
				TextDisabled(Lang::T("by %s"), info.author.c_str());
			}
			if (originals) {
				BeginDisabled(info.folder.empty());
				if (Button(Lang::T("Apply the skin to the original meters"))) {
					for (int m = 0; m < OldMeters::kCount; ++m) {
						auto&       o = s.oldMeter[m];
						const auto& k = info.original[m];
						const auto  before = OldMeters::Measured(m);
						OldMeters::Pull(m);
						const int oldH = o.hAnchor, oldV = o.vAnchor;
						if (k.hasColour) {
							o.color = k.rgb;
						}
						if (k.opacity >= 0.0f) {
							o.opacity = k.opacity;
						}
						if (k.hasSize) {
							o.width = k.width;
							o.height = k.height;
						}
						if (k.hasPos) {
							o.x = k.x;
							o.y = k.y;
						}
						if (k.fill >= 0) {
							o.fill = std::clamp(k.fill, 0, 2);
						}
						if (k.hAnchor >= 0) {
							o.hAnchor = std::clamp(k.hAnchor, 0, 2);
						}
						if (k.vAnchor >= 0) {
							o.vAnchor = std::clamp(k.vAnchor, 0, 2);
						}
						o.custom = true;
						OldMeters::Push(m);
						if (!k.hasPos && (o.hAnchor != oldH || o.vAnchor != oldV)) {
							StartRealign(m, before);
						}
					}
					Hud::MarkSettingsDirty();
				}
				EndDisabled();
				if (IsItemHovered()) {
					SetTooltip(Lang::T("Sets the colour, size, opacity and (if the skin says so) position of the three original meters. You can still change everything after."));
				}
				SameLine();
				if (Button(Lang::T("Refresh the skin list"))) {
					names = Skins::List();
					info = Skins::Resolve(s.skin);
					++Hud::SkinGeneration();
				}
				TextWrapped(Lang::T("The original meters keep their own artwork; a skin changes their colour, size, opacity and position."));
				Separator();
				return;
			}
			Changed(Checkbox(Lang::T("Use the skin's colours"), &s.skinColours));
			if (IsItemHovered()) {
				SetTooltip(Lang::T("Off: the built-in colours, with the skin's frame, shape and icons."));
			}
			BeginDisabled(!info.hasLayout);
			if (Button(Lang::T("Use the skin's layout"))) {
				s.layout = info.layout;
				s.orientation = info.orientation;
				s.flipFill = info.flip;
				s.barLength = info.length;
				s.barThickness = info.thickness;
				s.spacing = info.spacing;
				s.scale = info.scale;
				Hud::MarkSettingsDirty();
			}
			EndDisabled();
			SameLine();
			if (Button(Lang::T("Refresh the skin list"))) {
				names = Skins::List();
				info = Skins::Resolve(s.skin);
				++Hud::SkinGeneration();
			}
			TextWrapped(Lang::T("Make your own: copy a folder in Data/Interface/frostfall/Skins, rename it and edit its skin.ini (colours, frame, segments, layout). "
			            "Put icons in an icons folder next to it."));
			Separator();
		}

		// Named presets of the whole HUD setup: save it under a name, load it again on any character, delete it (it moves to Presets/Deleted).
		void ApplyLoadedPreset()
		{
			Hud::EditTarget() = -1;
			Hud::ApplyPreset();
			Hud::MarkSettingsDirty();
		}

		void DrawPresets()
		{
			auto&                           s = Settings::Get();
			static char                     nameBuf[64] = "";
			static std::vector<std::string> list = Settings::ListPresets();
			static int                      sel = -1;
			static std::string              status;
			static bool                     confirmDelete = false;
			if (sel >= static_cast<int>(list.size())) {
				sel = -1;
			}
			Separator();
			Text(Lang::T("Presets"));
			TextWrapped(Lang::T("A preset keeps the whole HUD setup: bar or meter style, layout, positions, colours, rotation and skin. Save it under a name, load it on any "
			            "character, or copy its file to share it."));
			InputText(Lang::T("Preset name"), nameBuf, sizeof(nameBuf));
			if (Button(Lang::T("Save the current setup"))) {
				const std::string name = nameBuf;
				if (!Settings::PresetNameOk(name)) {
					status = Lang::T("That name cannot be used (no / \\ : * ? \" < > |, up to 48 characters).");
				} else {
					const bool existed = std::find(list.begin(), list.end(), name) != list.end();
					if (s.SavePreset(name)) {
						list = Settings::ListPresets();
						sel = static_cast<int>(std::find(list.begin(), list.end(), name) - list.begin());
						status = existed ? Lang::T("Saved (replaced the preset with that name).") : Lang::T("Saved.");
					} else {
						status = Lang::T("Could not write the preset file; see the log.");
					}
				}
				confirmDelete = false;
			}
			if (BeginCombo(Lang::T("Saved presets"), sel >= 0 ? list[sel].c_str() : (list.empty() ? Lang::T("(none saved yet)") : Lang::T("(choose one)")))) {
				for (int i = 0; i < static_cast<int>(list.size()); ++i) {
					if (Selectable(list[i].c_str(), i == sel)) {
						sel = i;
						confirmDelete = false;
					}
				}
				EndCombo();
			}
			BeginDisabled(sel < 0);
			if (Button(Lang::T("Load"))) {
				if (s.LoadPreset(list[sel])) {
					ApplyLoadedPreset();
					status = std::string(Lang::T("Loaded the preset:")) + " " + list[sel];
				} else {
					status = Lang::T("Could not read that preset.");
				}
				confirmDelete = false;
			}
			SameLine();
			if (Button(confirmDelete ? Lang::T("Click again to delete") : Lang::T("Delete"))) {
				if (!confirmDelete) {
					confirmDelete = true;
				} else {
					if (s.autoPreset == list[sel]) {
						s.autoPreset.clear();
					}
					status = Settings::DeletePreset(list[sel]) ? Lang::T("Deleted (moved to the Presets/Deleted folder).") : Lang::T("Could not delete it; see the log.");
					list = Settings::ListPresets();
					sel = -1;
					confirmDelete = false;
				}
			}
			EndDisabled();
			BeginDisabled(sel < 0);
			bool isAuto = sel >= 0 && s.autoPreset == list[sel];
			if (Checkbox(Lang::T("Load this preset automatically whenever a game is loaded"), &isAuto)) {
				s.autoPreset = isAuto ? list[sel] : std::string();
				Hud::MarkSettingsDirty();
			}
			EndDisabled();
			if (!s.autoPreset.empty()) {
				TextDisabled(Lang::T("Automatic preset: %s"), s.autoPreset.c_str());
			}
			SameLine();
			if (Button(Lang::T("Refresh the list"))) {
				list = Settings::ListPresets();
				sel = -1;
				confirmDelete = false;
			}
			if (!status.empty()) {
				TextDisabled("%s", status.c_str());
			}
			Separator();
		}

		void __stdcall RenderHud()
		{
			auto& s = Settings::Get();
			Hud::MarkPreviewFrame();  // keep the bars visible while this page is open
			DrawPresets();
			if ((s.layout == 2 && Hud::EditTarget() == 4) || (s.layout != 2 && Hud::EditTarget() >= 0 && Hud::EditTarget() < 4)) {
				Hud::EditTarget() = -1;  // the layout changed under an unlocked bar
			}

			static const char* styles[] = { "Frostfall bars", "Original SkyUI meters" };
			int                style = s.hudEnabled ? 0 : 1;
			if (Changed(Lang::ComboT(Lang::T("Meter style"), &style, styles, 2))) {
				s.hudEnabled = style == 0;
				Hud::EditTarget() = -1;
				Game::RefreshOldMeters();
			}
			TextWrapped(Lang::T("Frostfall bars are the four flat bars of this mod. Original SkyUI meters are the three meters of the original Frostfall (exposure, wetness, "
			            "weathersense); choosing them hides the bars."));
			Changed(Checkbox(Lang::T("Show warmth and coverage on the item card"), &s.itemCardValues));
			Spacing();
			if (!s.hudEnabled) {
				DrawOldMeters();
			}

			DrawSkins();
			BeginDisabled(!s.hudEnabled);
			static const char* displayModes[] = { "Always", "Contextual (fade out while comfortable)" };
			Changed(Lang::ComboT(Lang::T("Display"), &s.displayMode, displayModes, 2));
			if (s.displayMode == 1) {
				Changed(SliderFloat(Lang::T("Stay visible after a change (s)"), &s.contextualSeconds, 1.0f, 30.0f, "%.0f"));
				Changed(SliderFloat(Lang::T("A change counts after (% of the bar)"), &s.changePercent, 0.1f, 20.0f, "%.1f"));
				if (IsItemHovered()) {
					SetTooltip(Lang::T("A bar only counts as changed once it has moved this far. Raise it if the bars never fade because a value creeps a little all the time."));
				}
				Changed(SliderFloat(Lang::T("Stay visible while exposure is above (%)"), &s.stayExposurePercent, 0.0f, 100.0f, "%.0f"));
				Changed(SliderFloat(Lang::T("Stay visible while wetness is above (%)"), &s.stayWetnessPercent, 0.0f, 100.0f, "%.0f"));
				if (IsItemHovered()) {
					SetTooltip(Lang::T("100 means the bars never stay up because of this. Set both to 100 and the bars show only when something changes."));
				}
			}
			static const char* layouts[] = { "2 x 2 grid", "Single row", "Free (place every bar yourself)" };
			Changed(Lang::ComboT(Lang::T("Layout"), &s.layout, layouts, 3));

			Spacing();
			Separator();
			Text(Lang::T("Position and size"));
			if (s.layout != 2) {
				static const char* orientations[] = { "Standing bars", "Bars lying flat" };
				Changed(Lang::ComboT(Lang::T("Direction"), &s.orientation, orientations, 2));
				Changed(Checkbox(Lang::T("Flip: fill from the other end"), &s.flipFill));
				if (IsItemHovered()) {
					SetTooltip(Lang::T("Standing bars fill from the top instead of the bottom, flat bars from the right instead of the left. The icons move to that end."));
				}
				Changed(SliderFloat(Lang::T("Horizontal (right edge)"), &s.posX, 0.0f, 1.0f, "%.3f"));
				Changed(SliderFloat(Lang::T("Vertical (centre)"), &s.posY, 0.0f, 1.0f, "%.3f"));
				if (Hud::EditTarget() == 4) {
					if (Button(Lang::T("Lock the group"))) {
						Hud::EditTarget() = -1;
					}
					SameLine();
					TextDisabled(Lang::T("Unlocked: click the bars on the screen and drag the whole group."));
				} else if (Button(Lang::T("Unlock to move the group with the mouse"))) {
					Hud::EditTarget() = 4;
				}
			}
			Changed(SliderFloat(Lang::T("Scale"), &s.scale, 0.5f, 3.0f, "%.2f"));
			Changed(SliderFloat(Lang::T("Bar length"), &s.barLength, 30.0f, 400.0f, "%.0f"));
			Changed(SliderFloat(Lang::T("Bar thickness"), &s.barThickness, 3.0f, 30.0f, "%.0f"));
			Changed(SliderFloat(Lang::T("Spacing"), &s.spacing, 2.0f, 40.0f, "%.0f"));
			Changed(SliderFloat(Lang::T("Opacity"), &s.opacity, 0.1f, 1.0f, "%.2f"));

			if (s.layout == 2) {
				Spacing();
				Separator();
				Text(Lang::T("Each bar"));
				TextWrapped(Lang::T("Unlock one bar at a time, then click it on the screen and drag it where you want it. The sliders do the same, to the pixel."));
				static const char* names[Settings::kBars] = { "Exposure", "Wetness", "Temperature", "Warmth and coverage" };
				static const char* orients[] = { "Standing", "Lying flat" };
				for (int n = 0; n < Settings::kBars; ++n) {
					auto& fb = s.freeBar[n];
					PushID(n);
					Separator();
					Text("%s", Lang::T(names[n]));
					if (Hud::EditTarget() == n) {
						if (Button(Lang::T("Lock"))) {
							Hud::EditTarget() = -1;
						}
						SameLine();
						TextDisabled(Lang::T("Unlocked: drag it on the screen."));
					} else if (Button(Lang::T("Unlock to move with the mouse"))) {
						Hud::EditTarget() = n;
					}
					Changed(SliderFloat(Lang::T("Horizontal"), &fb.x, 0.0f, 1.0f, "%.3f"));
					Changed(SliderFloat(Lang::T("Vertical"), &fb.y, 0.0f, 1.0f, "%.3f"));
					Changed(Lang::ComboT(Lang::T("Direction"), &fb.orient, orients, 2));
					Changed(Checkbox(Lang::T("Flip: fill from the other end"), &fb.flip));
					float length = fb.length > 0.0f ? fb.length : s.barLength;
					if (Changed(SliderFloat(Lang::T("Length"), &length, 30.0f, 400.0f, "%.0f"))) {
						fb.length = length;
					}
					float thickness = fb.thickness > 0.0f ? fb.thickness : s.barThickness;
					if (Changed(SliderFloat(Lang::T("Thickness"), &thickness, 3.0f, 30.0f, "%.0f"))) {
						fb.thickness = thickness;
					}
					PopID();
				}
			}

			Spacing();
			Separator();
			Text(Lang::T("Bars"));
			Changed(Checkbox(Lang::T("Exposure (cold)"), &s.showExposure));
			Changed(Checkbox(Lang::T("Wetness"), &s.showWetness));
			Changed(Checkbox(Lang::T("Temperature"), &s.showTemperature));
			Changed(Checkbox(Lang::T("Warmth and coverage"), &s.showWarmth));
			Changed(Checkbox(Lang::T("Icons under the bars"), &s.showIcons));
			EndDisabled();

			Spacing();
			if (Button(Lang::T("Reset position and size"))) {
				s.ResetHudLayout();
				Hud::MarkSettingsDirty();
			}

			Spacing();
			Separator();
			Text(Lang::T("Item cards"));
			TextWrapped(Lang::T("Switched on or off at the top of this page. Hover armor or clothing in the inventory or a container: Frostfall's own warmth and coverage numbers for it appear on a line below the item card, "
						"on the right. While this page is open a sample line shows, so you can place it without opening the inventory. "
						"Not drawn when Frostfall's SkyUI item-card package is installed."));
			BeginDisabled(!s.itemCardValues);
			Changed(SliderFloat(Lang::T("Line position: horizontal (centre)"), &s.cardX, 0.0f, 1.0f, "%.3f"));
			Changed(SliderFloat(Lang::T("Line position: vertical"), &s.cardY, 0.0f, 1.0f, "%.3f"));
			Changed(SliderFloat(Lang::T("Text size"), &s.cardSize, 10.0f, 80.0f, "%.0f"));
			if (ItemCard::GridInventoryFound()) {
				TextWrapped(Lang::T("Grid Inventory is installed. It does not say which item the cursor is on, so with it the line shows what you are wearing (Frostfall's totals), at the lower left:"));
				Changed(SliderFloat(Lang::T("Grid Inventory: horizontal (centre)"), &s.cardGridX, 0.0f, 1.0f, "%.3f"));
				Changed(SliderFloat(Lang::T("Grid Inventory: vertical"), &s.cardGridY, 0.0f, 1.0f, "%.3f"));
			}
			if (Button(Lang::T("Reset line positions and size"))) {
				const Settings d;
				s.cardX = d.cardX;
				s.cardY = d.cardY;
				s.cardSize = d.cardSize;
				s.cardGridX = d.cardGridX;
				s.cardGridY = d.cardGridY;
				Hud::MarkSettingsDirty();
			}
			EndDisabled();
		}
	}

	namespace
	{
		std::atomic<bool> registered{ false };
	}

	bool Registered() { return registered; }

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			SKSE::log::warn("SKSE Menu Framework not found: no HUD bars, logo or settings page (Frostfall falls back to its SkyUI meters and messages)");
			return;
		}
		SKSEMenuFramework::SetSection("Frostfall");
		SKSEMenuFramework::AddSectionItem("Overview", RenderOverview);
		SKSEMenuFramework::AddSectionItem("Gameplay", RenderGameplay);
		SKSEMenuFramework::AddSectionItem("Interface", RenderInterface);
		SKSEMenuFramework::AddSectionItem("HUD", RenderHud);
		SKSEMenuFramework::AddSectionItem("Advanced", RenderAdvanced);
		SKSEMenuFramework::AddSectionItem("Profiles", RenderProfiles);
		SKSEMenuFramework::AddHudElement(Frame);
		registered = true;
		SKSE::log::info("Registered with SKSE Menu Framework {}", SKSEMenuFramework::GetMenuFrameworkVersion());
	}
}
