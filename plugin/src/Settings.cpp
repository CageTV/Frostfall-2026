/*
 * Frostfall 2026
 * Copyright (c) 2026 CageTV
 *
 * Released under the MIT License; see LICENSE.txt.
 */
#include "PCH.h"
#include "Settings.h"

namespace
{
	const std::filesystem::path kPath = "Data/SKSE/Plugins/Frostfall.ini";

	std::string Trim(std::string_view a_s)
	{
		const auto b = a_s.find_first_not_of(" \t\r\n");
		if (b == std::string_view::npos) {
			return {};
		}
		const auto e = a_s.find_last_not_of(" \t\r\n");
		return std::string(a_s.substr(b, e - b + 1));
	}

	std::string Lower(std::string a_s)
	{
		std::transform(a_s.begin(), a_s.end(), a_s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return a_s;
	}
}

Settings& Settings::Get()
{
	static Settings instance;
	return instance;
}

void Settings::LoadFrom(const std::filesystem::path& a_path, bool a_isPreset)
{
	std::ifstream in(a_path);
	if (!in) {
		SKSE::log::info("{} not found; using defaults", a_path.string());
		return;
	}
	std::unordered_map<std::string, std::string> kv;
	std::string line;
	while (std::getline(in, line)) {
		const auto t = Trim(line);
		if (t.empty() || t[0] == ';' || t[0] == '#' || t[0] == '[') {
			continue;
		}
		const auto eq = t.find('=');
		if (eq != std::string::npos) {
			kv[Lower(Trim(std::string_view(t).substr(0, eq)))] = Trim(std::string_view(t).substr(eq + 1));
		}
	}
	auto b = [&](const char* k, bool& v) { if (auto it = kv.find(k); it != kv.end()) v = it->second == "1" || Lower(it->second) == "true"; };
	auto i = [&](const char* k, int& v) { if (auto it = kv.find(k); it != kv.end()) try { v = std::stoi(it->second); } catch (...) {} };
	auto f = [&](const char* k, float& v) { if (auto it = kv.find(k); it != kv.end()) try { v = std::stof(it->second); } catch (...) {} };

	b("bautostart", autoStart);
	b("bhudenabled", hudEnabled);
	i("idisplaymode", displayMode);
	i("ilayout", layout);
	i("iorientation", orientation);
	b("bflipfill", flipFill);
	for (int n = 0; n < kBars; ++n) {
		const std::string n0 = std::to_string(n);
		const std::string pf = "ffree" + n0, pi = "ifree" + n0, pb = "bfree" + n0;
		f((pf + "x").c_str(), freeBar[n].x);
		f((pf + "y").c_str(), freeBar[n].y);
		i((pi + "orient").c_str(), freeBar[n].orient);
		b((pb + "flip").c_str(), freeBar[n].flip);
		f((pf + "length").c_str(), freeBar[n].length);
		f((pf + "thickness").c_str(), freeBar[n].thickness);
	}
	i("ioldmeterdisplay", oldMeterDisplay);
	oldMeterDisplay = std::clamp(oldMeterDisplay, -1, 2);
	for (int n = 0; n < kOldMeters; ++n) {
		const std::string n0 = std::to_string(n);
		const std::string pb = "boldmeter" + n0, pf = "foldmeter" + n0, pi = "ioldmeter" + n0;
		auto& o = oldMeter[n];
		b((pb + "custom").c_str(), o.custom);
		f((pf + "x").c_str(), o.x);
		f((pf + "y").c_str(), o.y);
		f((pf + "width").c_str(), o.width);
		f((pf + "height").c_str(), o.height);
		f((pf + "opacity").c_str(), o.opacity);
		i((pi + "color").c_str(), o.color);
		i((pi + "fill").c_str(), o.fill);
		i((pi + "hanchor").c_str(), o.hAnchor);
		i((pi + "vanchor").c_str(), o.vAnchor);
		f((pf + "rotation").c_str(), o.rotation);
		o.rotation = std::clamp(o.rotation, -180.0f, 180.0f);
		o.opacity = std::clamp(o.opacity, 0.0f, 100.0f);
		o.fill = std::clamp(o.fill, 0, 2);
		o.hAnchor = std::clamp(o.hAnchor, 0, 2);
		o.vAnchor = std::clamp(o.vAnchor, 0, 2);
		o.color = std::clamp(o.color, 0, 0xFFFFFF);
	}
	f("fposx", posX);
	f("fposy", posY);
	f("fscale", scale);
	f("fopacity", opacity);
	f("fbarlength", barLength);
	f("fbarthickness", barThickness);
	f("fspacing", spacing);
	f("fcontextualseconds", contextualSeconds);
	f("fchangepercent", changePercent);
	f("fstayexposurepercent", stayExposurePercent);
	f("fstaywetnesspercent", stayWetnessPercent);
	b("bshowexposure", showExposure);
	b("bshowwetness", showWetness);
	b("bshowtemperature", showTemperature);
	b("bshowwarmth", showWarmth);
	b("bshowicons", showIcons);
	b("bskincolours", skinColours);
	if (auto it = kv.find("sskin"); it != kv.end() && !it->second.empty()) {
		skin = it->second;
	}
	i("isavedmetermode", savedMeterMode);
	b("bitemcardvalues", itemCardValues);
	f("fcardx", cardX);
	f("fcardy", cardY);
	f("fcardsize", cardSize);
	f("fcardgridx", cardGridX);
	f("fcardgridy", cardGridY);
	cardGridX = std::clamp(cardGridX, 0.0f, 1.0f);
	cardGridY = std::clamp(cardGridY, 0.0f, 1.0f);
	cardX = std::clamp(cardX, 0.0f, 1.0f);
	cardY = std::clamp(cardY, 0.0f, 1.0f);
	cardSize = std::clamp(cardSize, 10.0f, 80.0f);
	int version = 1;
	i("iversion", version);
	if (auto it = kv.find("slanguage"); it != kv.end() && !a_isPreset) {
		language = it->second;
	}
	if (auto it = kv.find("sautopreset"); it != kv.end() && !a_isPreset) {
		autoPreset = it->second;
	}

	displayMode = std::clamp(displayMode, 0, 1);
	layout = std::clamp(layout, 0, 2);
	orientation = std::clamp(orientation, 0, 1);
	for (auto& fb : freeBar) {
		fb.x = std::clamp(fb.x, 0.0f, 1.0f);
		fb.y = std::clamp(fb.y, 0.0f, 1.0f);
		fb.orient = std::clamp(fb.orient, 0, 1);
		fb.length = fb.length <= 0.0f ? 0.0f : std::clamp(fb.length, 30.0f, 400.0f);
		fb.thickness = fb.thickness <= 0.0f ? 0.0f : std::clamp(fb.thickness, 3.0f, 30.0f);
	}
	posX = std::clamp(posX, 0.0f, 1.0f);
	posY = std::clamp(posY, 0.0f, 1.0f);
	scale = std::clamp(scale, 0.5f, 3.0f);
	opacity = std::clamp(opacity, 0.1f, 1.0f);
	barLength = std::clamp(barLength, 30.0f, 400.0f);
	barThickness = std::clamp(barThickness, 3.0f, 30.0f);
	spacing = std::clamp(spacing, 2.0f, 40.0f);
	contextualSeconds = std::clamp(contextualSeconds, 1.0f, 60.0f);
	changePercent = std::clamp(changePercent, 0.1f, 20.0f);
	stayExposurePercent = std::clamp(stayExposurePercent, 0.0f, 100.0f);
	stayWetnessPercent = std::clamp(stayWetnessPercent, 0.0f, 100.0f);
	SKSE::log::info("Loaded {}", a_path.string());

	if (version < kVersion && !a_isPreset) {
		displayMode = 1;  // 3.5.0 test builds defaulted to "always"; the bars now fade out while nothing changes
		SKSE::log::info("Settings from an older Frostfall.dll: HUD display set to contextual");
		Save();
	}
}

void Settings::Load()
{
	LoadFrom(kPath);
	if (!autoPreset.empty() && LoadPreset(autoPreset)) {
		SKSE::log::info("Automatic preset {} applied", autoPreset);
	}
}

void Settings::Save() const
{
	std::ostringstream out;  // built in memory and written in one go (see the end of this function)
	out << "; Frostfall.dll settings. Edit them in game from the SKSE Menu Framework page (Frostfall).\n\n";
	out << "[General]\n";
	out << "iVersion=" << kVersion << "\n";
	out << "bAutoStart=" << (autoStart ? 1 : 0) << "\n";
	out << "sLanguage=" << language << "\n";
	out << "sAutoPreset=" << autoPreset << "\n\n";
	out << "[HUD]\n";
	WriteHud(out);
	out << "iSavedMeterMode=" << savedMeterMode << "\n";

	// Written to a temporary file and moved over the INI, so a crash or a full disk in the middle of the write can never leave a half-written
	// or empty Frostfall.ini behind (which the next start would read as "all defaults": bar positions back to where they began).
	const std::string text = out.str();
	std::error_code   ec;
	const auto        absolute = std::filesystem::absolute(kPath, ec);
	auto              tmp = kPath;
	tmp += ".tmp";
	{
		std::ofstream file(tmp, std::ios::trunc | std::ios::binary);
		file << text;
		file.flush();
		if (!file) {
			SKSE::log::error("Could not write {} (is the folder read-only?); the HUD settings are NOT saved", tmp.string());
			return;
		}
	}
	std::filesystem::rename(tmp, kPath, ec);
	if (ec) {
		SKSE::log::warn("Could not replace {} by moving ({}); writing it directly", kPath.string(), ec.message());
		std::ofstream direct(kPath, std::ios::trunc | std::ios::binary);
		direct << text;
		direct.flush();
		if (!direct) {
			SKSE::log::error("Could not write {}; the HUD settings are NOT saved", kPath.string());
			return;
		}
	}
	std::filesystem::remove(tmp, ec);
	SKSE::log::info("Saved {} ({} bytes)", absolute.string(), text.size());
}

void Settings::WriteHud(std::ostream& out) const
{
	out << "bHudEnabled=" << (hudEnabled ? 1 : 0) << "\n";
	out << "iDisplayMode=" << displayMode << "\n";
	out << "iLayout=" << layout << "\n";
	out << "iOrientation=" << orientation << "\n";
	out << "bFlipFill=" << (flipFill ? 1 : 0) << "\n";
	for (int n = 0; n < kBars; ++n) {
		out << std::format("fFree{0}X={1:.4f}\nfFree{0}Y={2:.4f}\niFree{0}Orient={3}\nbFree{0}Flip={4}\nfFree{0}Length={5:.1f}\nfFree{0}Thickness={6:.1f}\n", n, freeBar[n].x,
			freeBar[n].y, freeBar[n].orient, freeBar[n].flip ? 1 : 0, freeBar[n].length, freeBar[n].thickness);
	}
	out << std::format("fPosX={:.4f}\nfPosY={:.4f}\nfScale={:.3f}\nfOpacity={:.3f}\n", posX, posY, scale, opacity);
	out << std::format("fBarLength={:.1f}\nfBarThickness={:.1f}\nfSpacing={:.1f}\nfContextualSeconds={:.1f}\n", barLength, barThickness, spacing, contextualSeconds);
	out << std::format("fChangePercent={:.1f}\nfStayExposurePercent={:.0f}\nfStayWetnessPercent={:.0f}\n", changePercent, stayExposurePercent, stayWetnessPercent);
	out << "bShowExposure=" << (showExposure ? 1 : 0) << "\n";
	out << "bShowWetness=" << (showWetness ? 1 : 0) << "\n";
	out << "bShowTemperature=" << (showTemperature ? 1 : 0) << "\n";
	out << "bShowWarmth=" << (showWarmth ? 1 : 0) << "\n";
	out << "bShowIcons=" << (showIcons ? 1 : 0) << "\n";
	out << "sSkin=" << skin << "\n";
	out << "bSkinColours=" << (skinColours ? 1 : 0) << "\n";
	out << "iOldMeterDisplay=" << oldMeterDisplay << "\n";
	for (int n = 0; n < kOldMeters; ++n) {
		const auto& o = oldMeter[n];
		out << std::format("bOldMeter{0}Custom={1}\nfOldMeter{0}X={2:.1f}\nfOldMeter{0}Y={3:.1f}\nfOldMeter{0}Width={4:.1f}\nfOldMeter{0}Height={5:.1f}\n", n, o.custom ? 1 : 0, o.x,
			o.y, o.width, o.height);
		out << std::format("fOldMeter{0}Opacity={1:.0f}\niOldMeter{0}Color={2}\niOldMeter{0}Fill={3}\niOldMeter{0}HAnchor={4}\niOldMeter{0}VAnchor={5}\n", n, o.opacity, o.color, o.fill,
			o.hAnchor, o.vAnchor);
		out << std::format("fOldMeter{0}Rotation={1:.0f}\n", n, o.rotation);
	}
	out << "bItemCardValues=" << (itemCardValues ? 1 : 0) << "\n";
	out << std::format("fCardX={:.3f}\nfCardY={:.3f}\nfCardSize={:.0f}\nfCardGridX={:.3f}\nfCardGridY={:.3f}\n", cardX, cardY, cardSize, cardGridX, cardGridY);
}

void Settings::ResetHudLayout()
{
	const Settings d;
	displayMode = d.displayMode;
	layout = d.layout;
	orientation = d.orientation;
	flipFill = d.flipFill;
	for (int n = 0; n < kBars; ++n) {
		freeBar[n] = d.freeBar[n];
	}
	posX = d.posX;
	posY = d.posY;
	scale = d.scale;
	opacity = d.opacity;
	barLength = d.barLength;
	barThickness = d.barThickness;
	spacing = d.spacing;
	contextualSeconds = d.contextualSeconds;
	showExposure = showWetness = showTemperature = showWarmth = showIcons = true;
}

std::filesystem::path Settings::PresetDir() { return std::filesystem::path("Data/SKSE/Plugins/Frostfall/Presets"); }

bool Settings::PresetNameOk(const std::string& a_name)
{
	if (a_name.empty() || a_name.size() > 48 || a_name.front() == ' ' || a_name.back() == ' ' || a_name.back() == '.') {
		return false;
	}
	if (a_name.find_first_of("/\\:*?\"<>|") != std::string::npos || a_name.find("..") != std::string::npos) {
		return false;
	}
	for (unsigned char c : a_name) {
		if (c < 32) {
			return false;
		}
	}
	return true;
}

std::vector<std::string> Settings::ListPresets()
{
	std::vector<std::string> names;
	std::error_code          ec;
	for (const auto& entry : std::filesystem::directory_iterator(PresetDir(), ec)) {
		if (entry.is_regular_file(ec) && entry.path().extension() == ".ini") {
			names.push_back(entry.path().stem().string());
		}
	}
	std::sort(names.begin(), names.end());
	return names;
}

bool Settings::SavePreset(const std::string& a_name) const
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	std::ostringstream out;
	out << "; Frostfall 2026 HUD preset. Load it from the HUD page (SKSE Menu Framework), or copy this file into another install's Presets folder.\n\n[HUD]\n";
	WriteHud(out);
	std::error_code ec;
	std::filesystem::create_directories(PresetDir(), ec);
	const auto path = PresetDir() / (a_name + ".ini");
	auto       tmp = path;
	tmp += ".tmp";
	{
		std::ofstream file(tmp, std::ios::trunc | std::ios::binary);
		file << out.str();
		file.flush();
		if (!file) {
			SKSE::log::error("Could not write the preset {}", tmp.string());
			return false;
		}
	}
	std::filesystem::rename(tmp, path, ec);
	if (ec) {  // renaming over an existing file can fail on some setups: write it directly then
		std::ofstream direct(path, std::ios::trunc | std::ios::binary);
		direct << out.str();
		direct.flush();
		std::filesystem::remove(tmp, ec);
		if (!direct) {
			SKSE::log::error("Could not write the preset {}", path.string());
			return false;
		}
	}
	SKSE::log::info("Saved preset {}", path.string());
	return true;
}

bool Settings::LoadPreset(const std::string& a_name)
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	const auto      path = PresetDir() / (a_name + ".ini");
	std::error_code ec;
	if (!std::filesystem::exists(path, ec)) {
		return false;
	}
	const Settings keep = *this;
	LoadFrom(path, true);
	autoStart = keep.autoStart;
	savedMeterMode = keep.savedMeterMode;
	SKSE::log::info("Loaded preset {}", path.string());
	return true;
}

bool Settings::DeletePreset(const std::string& a_name)
{
	if (!PresetNameOk(a_name)) {
		return false;
	}
	const auto      path = PresetDir() / (a_name + ".ini");
	std::error_code ec;
	if (!std::filesystem::exists(path, ec)) {
		return false;
	}
	const auto bin = PresetDir() / "Deleted";
	std::filesystem::create_directories(bin, ec);
	auto target = bin / (a_name + ".ini");
	for (int n = 2; std::filesystem::exists(target, ec); ++n) {
		target = bin / (a_name + " (" + std::to_string(n) + ").ini");
	}
	std::filesystem::rename(path, target, ec);
	if (ec) {
		SKSE::log::error("Could not move the preset {} to {} ({})", path.string(), target.string(), ec.message());
		return false;
	}
	SKSE::log::info("Moved preset {} to {}", path.string(), target.string());
	return true;
}
