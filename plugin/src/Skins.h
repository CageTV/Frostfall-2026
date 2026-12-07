/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

// Skins for the Frostfall bars: Data/Interface/frostfall/Skins/<Name>/skin.ini, optionally with icons\exposure.png, wetness.png, temperature.png and
// warmth.png (white glyphs on transparent PNGs) next to it. A skin sets the colours and the look of the bars (track, frame, rounding, segments) and
// may carry a layout the player can apply from the HUD page. "Default" is the built-in look. Needs BarKit.h (Style, Rgb) before it.
namespace Skins
{
	inline constexpr auto kRoot = "Data/Interface/frostfall/Skins";
	inline constexpr auto kDefaultName = "Default";

	struct Skin
	{
		std::string name{ kDefaultName };
		std::string folder;  // empty = built in
		std::string author;
		BarKit::Style style;

		// colours (0-255); a skin that does not name a colour keeps the default one
		BarKit::Rgb exposureLight{ 175, 215, 255 }, exposureDeep{ 70, 135, 255 };
		BarKit::Rgb wetness{ 80, 190, 210 };
		BarKit::Rgb cold{ 105, 160, 255 }, warm{ 255, 175, 85 };
		BarKit::Rgb warmth{ 235, 155, 75 }, coverage{ 165, 185, 205 };
		BarKit::Rgb iconTint{ 225, 232, 240 };

		// layout the skin proposes (applied only when the player asks)
		bool  hasLayout = false;
		int   layout = 0, orientation = 0;
		bool  flip = false;
		float length = 96.0f, thickness = 8.0f, spacing = 10.0f, scale = 1.0f;

		// what the skin sets on the three original SkyUI meters (exposure, wetness, weathersense); -1 / false = the skin leaves it alone
		struct Original
		{
			bool  hasColour = false;
			int   rgb = 0xFFFFFF;
			float opacity = -1.0f;  // percent
			bool  hasSize = false;
			float width = 0.0f, height = 0.0f;
			bool  hasPos = false;
			float x = 0.0f, y = 0.0f;
			int   fill = -1, hAnchor = -1, vAnchor = -1;
		};
		Original original[3];

		[[nodiscard]] std::string IconPath(const char* a_file) const
		{
			if (!folder.empty()) {
				const auto p = std::filesystem::path(kRoot) / folder / "icons" / a_file;
				std::error_code ec;
				if (std::filesystem::exists(p, ec)) {
					std::string path = p.string();
					std::replace(path.begin(), path.end(), '/', '\\');
					return path;
				}
			}
			return std::string("Data\\Interface\\frostfall\\icons\\") + a_file;
		}
	};

	[[nodiscard]] inline bool NameIsSafe(const std::string& a_name)
	{
		return !a_name.empty() && a_name.find_first_of("/\\:*?\"<>|") == std::string::npos && a_name.find("..") == std::string::npos;
	}

	// Folder names that hold a skin.ini, sorted; "Default" is always first.
	[[nodiscard]] inline std::vector<std::string> List()
	{
		std::vector<std::string>     names{ kDefaultName };
		std::vector<std::string>     found;
		std::error_code              ec;
		for (const auto& entry : std::filesystem::directory_iterator(kRoot, ec)) {
			if (entry.is_directory(ec) && std::filesystem::exists(entry.path() / "skin.ini", ec)) {
				found.push_back(entry.path().filename().string());
			}
		}
		std::sort(found.begin(), found.end());
		names.insert(names.end(), found.begin(), found.end());
		return names;
	}

	namespace detail
	{
		inline std::string Trim(const std::string& a_s)
		{
			const auto b = a_s.find_first_not_of(" \t\r\n");
			if (b == std::string::npos) {
				return {};
			}
			return a_s.substr(b, a_s.find_last_not_of(" \t\r\n") - b + 1);
		}

		inline std::string Lower(std::string a_s)
		{
			std::transform(a_s.begin(), a_s.end(), a_s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return a_s;
		}

		// RRGGBB, #RRGGBB or 0xRRGGBB
		inline bool Colour(const std::string& a_text, BarKit::Rgb& a_out)
		{
			std::string t = Trim(a_text);
			if (!t.empty() && t[0] == '#') {
				t.erase(0, 1);
			} else if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
				t.erase(0, 2);
			}
			if (t.size() != 6 || t.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) {
				return false;
			}
			const auto v = static_cast<std::uint32_t>(std::stoul(t, nullptr, 16));
			a_out = { static_cast<float>((v >> 16) & 0xFF), static_cast<float>((v >> 8) & 0xFF), static_cast<float>(v & 0xFF) };
			return true;
		}
	}

	// Never fails: an unknown or broken skin gives the default one.
	[[nodiscard]] inline Skin Resolve(const std::string& a_name)
	{
		Skin skin;
		if (a_name.empty() || a_name == kDefaultName || !NameIsSafe(a_name)) {
			return skin;
		}
		std::ifstream in(std::filesystem::path(kRoot) / a_name / "skin.ini");
		if (!in) {
			return skin;
		}
		std::unordered_map<std::string, std::string> kv;
		std::string                                   line;
		while (std::getline(in, line)) {
			const auto t = detail::Trim(line);
			if (t.empty() || t[0] == ';' || t[0] == '#' || t[0] == '[') {
				continue;
			}
			if (const auto eq = t.find('='); eq != std::string::npos) {
				kv[detail::Lower(detail::Trim(t.substr(0, eq)))] = detail::Trim(t.substr(eq + 1));
			}
		}
		auto has = [&](const char* k) { return kv.find(k) != kv.end(); };
		auto col = [&](const char* k, BarKit::Rgb& v) { if (has(k)) detail::Colour(kv[k], v); };
		auto num = [&](const char* k, float& v) { if (has(k)) try { v = std::stof(kv[k]); } catch (...) {} };
		auto whole = [&](const char* k, int& v) { if (has(k)) try { v = std::stoi(kv[k]); } catch (...) {} };
		auto flag = [&](const char* k, bool& v) { if (has(k)) v = kv[k] == "1" || detail::Lower(kv[k]) == "true"; };

		skin.name = a_name;
		skin.folder = a_name;
		if (has("name") && !kv["name"].empty()) {
			skin.name = kv["name"];
		}
		skin.author = kv["author"];

		col("exposurelight", skin.exposureLight);
		col("exposuredeep", skin.exposureDeep);
		col("wetness", skin.wetness);
		col("cold", skin.cold);
		col("warm", skin.warm);
		col("warmth", skin.warmth);
		col("coverage", skin.coverage);
		col("icontint", skin.iconTint);

		auto& st = skin.style;
		col("track", st.track);
		num("trackopacity", st.trackAlpha);
		flag("frame", st.frame);
		col("framecolour", st.frameColour);
		num("frameopacity", st.frameAlpha);
		num("framethickness", st.frameThickness);
		num("rounding", st.rounding);
		num("gradient", st.gradient);
		whole("segments", st.segments);
		st.trackAlpha = std::clamp(st.trackAlpha, 0.0f, 1.0f);
		st.frameAlpha = std::clamp(st.frameAlpha, 0.0f, 1.0f);
		st.frameThickness = std::clamp(st.frameThickness, 0.5f, 6.0f);
		st.gradient = std::clamp(st.gradient, 0.0f, 120.0f);
		st.segments = std::clamp(st.segments, 0, 40);

		{
			static constexpr const char* names[3] = { "exposure", "wetness", "weathersense" };
			const BarKit::Rgb            fallback[3] = { skin.exposureDeep, skin.wetness, skin.warm };
			for (int m = 0; m < 3; ++m) {
				auto&             o = skin.original[m];
				const std::string p = std::string("original") + names[m];
				BarKit::Rgb       c = fallback[m];
				if (has((p + "colour").c_str())) {
					detail::Colour(kv[p + "colour"], c);
				}
				o.hasColour = true;
				o.rgb = (static_cast<int>(c.r) << 16) | (static_cast<int>(c.g) << 8) | static_cast<int>(c.b);
				num((p + "opacity").c_str(), o.opacity);
				if (has((p + "width").c_str()) || has((p + "height").c_str())) {
					o.hasSize = true;
					num((p + "width").c_str(), o.width);
					num((p + "height").c_str(), o.height);
				}
				if (has((p + "x").c_str()) || has((p + "y").c_str())) {
					o.hasPos = true;
					num((p + "x").c_str(), o.x);
					num((p + "y").c_str(), o.y);
				}
				whole((p + "fill").c_str(), o.fill);
				whole((p + "hanchor").c_str(), o.hAnchor);
				whole((p + "vanchor").c_str(), o.vAnchor);
			}
		}

		if (has("layout") || has("orientation") || has("length") || has("thickness")) {
			skin.hasLayout = true;
			whole("layout", skin.layout);
			whole("orientation", skin.orientation);
			flag("flip", skin.flip);
			num("length", skin.length);
			num("thickness", skin.thickness);
			num("spacing", skin.spacing);
			num("scale", skin.scale);
			skin.layout = std::clamp(skin.layout, 0, 2);
			skin.orientation = std::clamp(skin.orientation, 0, 1);
			skin.length = std::clamp(skin.length, 30.0f, 400.0f);
			skin.thickness = std::clamp(skin.thickness, 3.0f, 30.0f);
			skin.spacing = std::clamp(skin.spacing, 2.0f, 40.0f);
			skin.scale = std::clamp(skin.scale, 0.5f, 3.0f);
		}
		return skin;
	}
}
