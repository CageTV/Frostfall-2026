/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "OldMeters.h"
#include "Game.h"
#include "MeterIds.h"
#include "Settings.h"

namespace OldMeters
{
	namespace
	{
		enum Field { kOpacity, kColor, kFill, kHeight, kWidth, kHAnchor, kVAnchor, kX, kY };

		RE::TESGlobal* globals[kCount][ids::kOldMeterFields] = {};
		std::mutex     rectLock;
		std::string    roots[kCount];
		Rect           rects[kCount];
		double         lastMeasure = 0.0;
		bool           measuring = false;
		bool           ready = false;

		float Get(int a_m, Field a_f, float a_default = 0.0f)
		{
			const auto* g = globals[a_m][a_f];
			return g ? g->value : a_default;
		}

		void Set(int a_m, Field a_f, float a_value)
		{
			if (auto* g = globals[a_m][a_f]) {
				g->value = a_value;
			}
		}
	}

	bool Init()
	{
		auto* dh = RE::TESDataHandler::GetSingleton();
		ready = dh != nullptr;
		for (int m = 0; m < kCount && dh; ++m) {
			for (int f = 0; f < ids::kOldMeterFields; ++f) {
				globals[m][f] = dh->LookupForm<RE::TESGlobal>(ids::oldMeters[m][f], "Frostfall.esp");
				if (!globals[m][f]) {
					SKSE::log::error("Frostfall.esp old meter global {} of meter {} ({:06X}) not found", f, m, ids::oldMeters[m][f]);
					ready = false;
				}
			}
		}
		SKSE::log::info("Original SkyUI meter globals {}", ready ? "found" : "MISSING");
		return ready;
	}

	bool Ready() { return ready; }

	void SetRoot(int a_m, const char* a_root)
	{
		if (a_m < 0 || a_m >= kCount || !a_root) {
			return;
		}
		std::lock_guard lock(rectLock);
		roots[a_m] = a_root;
		SKSE::log::info("Original meter {} is widget {}", a_m, a_root);
	}

	Rect Measured(int a_m)
	{
		std::lock_guard lock(rectLock);
		return rects[a_m];
	}

	void RequestMeasure()
	{
		const double now = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
		if (measuring || now - lastMeasure < 0.1) {
			return;
		}
		lastMeasure = now;
		measuring = true;
		SKSE::GetTaskInterface()->AddUITask([]() {
			auto* ui = RE::UI::GetSingleton();
			auto  movie = ui ? ui->GetMovieView(RE::HUDMenu::MENU_NAME) : nullptr;
			for (int m = 0; m < kCount && movie; ++m) {
				std::string root;
				{
					std::lock_guard lock(rectLock);
					root = roots[m];
				}
				RE::GFxValue rootVal;
				if (root.empty() || !movie->GetVariable(&rootVal, "_root")) {
					continue;
				}
				// stage bounds of a clip, or false
				auto boundsOf = [&](const std::string& a_path, float (&a_out)[4]) {
					RE::GFxValue bounds;
					if (!movie->Invoke((a_path + ".getBounds").c_str(), &bounds, &rootVal, 1) || !bounds.IsObject()) {
						return false;
					}
					RE::GFxValue x0, y0, x1, y1;
					if (!bounds.GetMember("xMin", &x0) || !bounds.GetMember("yMin", &y0) || !bounds.GetMember("xMax", &x1) || !bounds.GetMember("yMax", &y1)) {
						return false;
					}
					a_out[0] = static_cast<float>(x0.GetNumber());
					a_out[1] = static_cast<float>(y0.GetNumber());
					a_out[2] = static_cast<float>(x1.GetNumber());
					a_out[3] = static_cast<float>(y1.GetNumber());
					return true;
				};

				// The visible bar is the frame of the meter; the widget as a whole also holds invisible parts that are much larger.
				static bool candidatesLogged[kCount] = {};
				if (!candidatesLogged[m]) {
					candidatesLogged[m] = true;
					static constexpr const char* candidates[] = { "", ".meter", ".meter.background", ".meter.meterContent", ".meter.meterContent.capBackground",
						".meter.meterContent.meterFrameHolder", ".meter.meterContent.meterFillHolder" };
					for (const char* c : candidates) {
						float b[4];
						if (boundsOf(root + c, b)) {
							SKSE::log::info("Original meter {} candidate '{}': {:.1f},{:.1f} to {:.1f},{:.1f}", m, c, b[0], b[1], b[2], b[3]);
						} else {
							SKSE::log::info("Original meter {} candidate '{}': no bounds", m, c);
						}
					}
				}
				float b[4];
				if (boundsOf(root + ".meter.meterContent.meterFrameHolder", b) && b[2] - b[0] > 1.0f && b[3] - b[1] > 1.0f) {
					std::lock_guard lock(rectLock);
					auto&           r = rects[m];
					r.ok = true;
					r.x0 = b[0];
					r.y0 = b[1];
					r.x1 = b[2];
					r.y1 = b[3];
				}
			}
			measuring = false;
		});
	}

	void KeepRotation(float a_dt)
	{
		static float wait = 0.0f;
		wait -= a_dt;
		if (wait > 0.0f || !ready || Settings::Get().hudEnabled) {
			return;
		}
		wait = 0.3f;
		float want[kCount];
		bool  use[kCount];
		for (int m = 0; m < kCount; ++m) {
			use[m] = Settings::Get().oldMeter[m].custom;
			want[m] = Settings::Get().oldMeter[m].rotation;
		}
		SKSE::GetTaskInterface()->AddUITask([want = std::to_array(want), use = std::to_array(use)]() {
			auto* ui = RE::UI::GetSingleton();
			auto  movie = ui ? ui->GetMovieView(RE::HUDMenu::MENU_NAME) : nullptr;
			for (int m = 0; m < kCount && movie; ++m) {
				std::string root;
				{
					std::lock_guard lock(rectLock);
					root = roots[m];
				}
				if (!use[m] || root.empty()) {
					continue;
				}
				// the widget clip itself, which SkyUI moves to X, Y: it turns around its own position (the container would swing it round the corner)
				const std::string path = root + "._rotation";
				RE::GFxValue      current;
				if (movie->GetVariable(&current, path.c_str()) && current.IsNumber() && std::abs(current.GetNumber() - want[m]) > 0.01) {
					movie->SetVariable(path.c_str(), RE::GFxValue(static_cast<double>(want[m])));
				}
			}
		});
	}

	const char* Name(int a_meter)
	{
		static constexpr const char* names[kCount] = { "Exposure", "Wetness", "Weathersense" };
		return a_meter >= 0 && a_meter < kCount ? names[a_meter] : "";
	}

	void Pull(int a_m)
	{
		auto& o = Settings::Get().oldMeter[a_m];
		if (!ready || o.custom) {
			return;
		}
		o.opacity = Get(a_m, kOpacity, 1.0f);
		o.color = static_cast<int>(Get(a_m, kColor));
		o.fill = static_cast<int>(Get(a_m, kFill));
		o.height = Get(a_m, kHeight);
		o.width = Get(a_m, kWidth);
		o.hAnchor = static_cast<int>(Get(a_m, kHAnchor));
		o.vAnchor = static_cast<int>(Get(a_m, kVAnchor));
		o.x = Get(a_m, kX);
		o.y = Get(a_m, kY);
	}

	void Push(int a_m)
	{
		if (!ready) {
			return;
		}
		const auto o = Settings::Get().oldMeter[a_m];
		Set(a_m, kOpacity, o.opacity);
		Set(a_m, kColor, static_cast<float>(o.color));
		Set(a_m, kFill, static_cast<float>(o.fill));
		Set(a_m, kHeight, o.height);
		Set(a_m, kWidth, o.width);
		Set(a_m, kHAnchor, static_cast<float>(o.hAnchor));
		Set(a_m, kVAnchor, static_cast<float>(o.vAnchor));
		Set(a_m, kX, o.x);
		Set(a_m, kY, o.y);
		{
			std::lock_guard lock(rectLock);
			rects[a_m].pushedX = o.x;
			rects[a_m].pushedY = o.y;
		}

		SKSE::GetTaskInterface()->AddTask([m = a_m, o]() {
			auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm) {
				return;
			}
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
			auto* args = RE::MakeFunctionArguments(static_cast<std::int32_t>(m), static_cast<std::int32_t>(o.fill), static_cast<std::int32_t>(o.hAnchor),
				static_cast<std::int32_t>(o.vAnchor), static_cast<float>(o.x), static_cast<float>(o.y), static_cast<float>(o.height), static_cast<float>(o.width),
				static_cast<std::int32_t>(o.color));
			vm->DispatchStaticCall("FrostfallNative", "ApplyOldMeter", args, callback);
			delete args;
		});
	}

	int DisplayMode()
	{
		const auto* g = Game::G().meterMode;
		return g ? static_cast<int>(g->value) : 2;
	}

	void SetDisplayMode(int a_mode)
	{
		if (auto* g = Game::G().meterMode) {
			g->value = static_cast<float>(a_mode);
		}
	}

	void PushCustomised()
	{
		if (Settings::Get().oldMeterDisplay >= 0) {
			SetDisplayMode(Settings::Get().oldMeterDisplay);
		}
		for (int m = 0; m < kCount; ++m) {
			if (Settings::Get().oldMeter[m].custom) {
				Push(m);
			}
		}
	}
}
