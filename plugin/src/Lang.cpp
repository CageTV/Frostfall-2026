#include "PCH.h"
#include "Lang.h"

#include <iterator>
#include <vector>

#include "Settings.h"

namespace Lang
{
	namespace
	{
		std::mutex                                   lock;
		bool                                         loaded = false;
		std::string                                  name{ "english" };
		std::unordered_map<std::string, std::string> table;
		std::vector<std::unordered_map<std::string, std::string>> retired;  // replaced tables stay alive: ImGui may still hold a pointer from this frame
		std::unordered_map<std::string, std::string> suffixed;  // keys carrying a "##id": the translation plus the id, kept alive for ImGui

		std::string Lower(std::string a_s)
		{
			std::ranges::transform(a_s, a_s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			return a_s;
		}

		std::string Trim(const std::string& a_s)
		{
			const auto b = a_s.find_first_not_of(" \t\r\n");
			if (b == std::string::npos) {
				return {};
			}
			return a_s.substr(b, a_s.find_last_not_of(" \t\r\n") - b + 1);
		}

		void AppendUtf8(std::string& a_out, unsigned a_cp)
		{
			if (a_cp < 0x80) {
				a_out += static_cast<char>(a_cp);
			} else if (a_cp < 0x800) {
				a_out += static_cast<char>(0xC0 | (a_cp >> 6));
				a_out += static_cast<char>(0x80 | (a_cp & 0x3F));
			} else if (a_cp < 0x10000) {
				a_out += static_cast<char>(0xE0 | (a_cp >> 12));
				a_out += static_cast<char>(0x80 | ((a_cp >> 6) & 0x3F));
				a_out += static_cast<char>(0x80 | (a_cp & 0x3F));
			} else {
				a_out += static_cast<char>(0xF0 | (a_cp >> 18));
				a_out += static_cast<char>(0x80 | ((a_cp >> 12) & 0x3F));
				a_out += static_cast<char>(0x80 | ((a_cp >> 6) & 0x3F));
				a_out += static_cast<char>(0x80 | (a_cp & 0x3F));
			}
		}

		// One JSON string starting at the opening quote; leaves a_i after the closing quote. False on a malformed string.
		bool ReadString(const std::string& a_s, std::size_t& a_i, std::string& a_out)
		{
			a_out.clear();
			if (a_i >= a_s.size() || a_s[a_i] != '"') {
				return false;
			}
			++a_i;
			while (a_i < a_s.size()) {
				const char c = a_s[a_i++];
				if (c == '"') {
					return true;
				}
				if (c != '\\') {
					a_out += c;
					continue;
				}
				if (a_i >= a_s.size()) {
					return false;
				}
				const char e = a_s[a_i++];
				switch (e) {
				case 'n': a_out += '\n'; break;
				case 't': a_out += '\t'; break;
				case 'r': a_out += '\r'; break;
				case 'b': a_out += '\b'; break;
				case 'f': a_out += '\f'; break;
				case 'u': {
					auto hex = [&](unsigned& v) {
						if (a_i + 4 > a_s.size()) {
							return false;
						}
						v = 0;
						for (int k = 0; k < 4; ++k) {
							const char h = a_s[a_i + k];
							v <<= 4;
							if (h >= '0' && h <= '9') v |= h - '0';
							else if (h >= 'a' && h <= 'f') v |= h - 'a' + 10;
							else if (h >= 'A' && h <= 'F') v |= h - 'A' + 10;
							else return false;
						}
						a_i += 4;
						return true;
					};
					unsigned cp = 0;
					if (!hex(cp)) {
						return false;
					}
					if (cp >= 0xD800 && cp < 0xDC00 && a_i + 1 < a_s.size() && a_s[a_i] == '\\' && a_s[a_i + 1] == 'u') {
						a_i += 2;
						unsigned lo = 0;
						if (!hex(lo)) {
							return false;
						}
						cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
					}
					AppendUtf8(a_out, cp);
					break;
				}
				default: a_out += e; break;  // \" \\ \/
				}
			}
			return false;
		}

		void SkipWs(const std::string& a_s, std::size_t& a_i)
		{
			while (a_i < a_s.size() && (a_s[a_i] == ' ' || a_s[a_i] == '\t' || a_s[a_i] == '\r' || a_s[a_i] == '\n')) {
				++a_i;
			}
		}

		// { "key": "value", ... } with string values only; anything else is skipped value by value.
		bool ParseFlat(const std::string& a_text, std::unordered_map<std::string, std::string>& a_out)
		{
			std::size_t i = 0;
			if (a_text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
				i = 3;
			}
			SkipWs(a_text, i);
			if (i >= a_text.size() || a_text[i] != '{') {
				return false;
			}
			++i;
			while (true) {
				SkipWs(a_text, i);
				if (i < a_text.size() && a_text[i] == '}') {
					return true;
				}
				std::string key, value;
				if (!ReadString(a_text, i, key)) {
					return false;
				}
				SkipWs(a_text, i);
				if (i >= a_text.size() || a_text[i] != ':') {
					return false;
				}
				++i;
				SkipWs(a_text, i);
				if (i < a_text.size() && a_text[i] == '"') {
					if (!ReadString(a_text, i, value)) {
						return false;
					}
					if (!value.empty()) {
						a_out[key] = value;
					}
				} else {
					while (i < a_text.size() && a_text[i] != ',' && a_text[i] != '}') {
						++i;
					}
				}
				SkipWs(a_text, i);
				if (i < a_text.size() && a_text[i] == ',') {
					++i;
				}
			}
		}

		std::string GameLanguage()
		{
			if (const auto ini = RE::INISettingCollection::GetSingleton()) {
				const auto set = ini->GetSetting("sLanguage:General");
				if (set && set->GetType() == RE::Setting::Type::kString && set->GetString()) {
					return set->GetString();
				}
			}
			return {};
		}

		// Caller holds the lock.
		void Load()
		{
			retired.push_back(std::move(table));
			retired.push_back(std::move(suffixed));
			table.clear();
			suffixed.clear();
			std::string lang = Lower(Trim(Settings::Get().language));
			if (lang.empty() || lang == "auto") {
				lang = Lower(Trim(GameLanguage()));
				if (lang.empty() && !RE::INISettingCollection::GetSingleton()) {
					name = "english";  // too early for the game's own settings: ask again on the next lookup
					return;
				}
			}
			loaded = true;
			if (lang.empty()) {
				lang = "english";
			}
			name = lang;
			if (name == "english") {
				SKSE::log::info("Language: english");
				return;
			}
			// the file name is a plain word: nothing from the ini or the game may point outside the folder
			if (name.find_first_of("/\\.:") != std::string::npos) {
				SKSE::log::warn("Language '{}' is not a plain name, using english", name);
				name = "english";
				return;
			}
			const auto    path = std::format("Data/SKSE/Plugins/Frostfall/lang/{}.json", name);
			std::ifstream in(path, std::ios::binary);
			if (!in) {
				SKSE::log::info("Language: {} (no {}, the text stays english)", name, path);
				return;
			}
			const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
			if (!ParseFlat(text, table)) {
				SKSE::log::warn("Language: {} is not a valid json object of strings; the texts read before the error are used", path);
			}
			SKSE::log::info("Language: {} ({} texts from {})", name, table.size(), path);
		}

		void EnsureLoaded()
		{
			if (!loaded) {
				Load();
			}
		}
	}

	const char* T(const char* a_english)
	{
		if (!a_english) {
			return "";
		}
		std::lock_guard guard(lock);
		EnsureLoaded();
		if (table.empty()) {
			return a_english;
		}
		std::string_view key{ a_english };
		const auto       hash = key.find("##");
		if (hash == std::string_view::npos) {
			const auto it = table.find(std::string(key));
			return it == table.end() ? a_english : it->second.c_str();
		}
		const auto it = table.find(std::string(key.substr(0, hash)));
		if (it == table.end()) {
			return a_english;
		}
		auto [slot, added] = suffixed.try_emplace(std::string(key), it->second + std::string(key.substr(hash)));
		return slot->second.c_str();
	}

	std::string Name()
	{
		std::lock_guard guard(lock);
		EnsureLoaded();
		return name;
	}

	int Count()
	{
		std::lock_guard guard(lock);
		EnsureLoaded();
		return static_cast<int>(table.size());
	}

	std::vector<std::string> Available()
	{
		std::vector<std::string> out{ "english" };
		std::error_code          ec;
		for (const auto& entry : std::filesystem::directory_iterator("Data/SKSE/Plugins/Frostfall/lang", ec)) {
			const auto stem = entry.path().stem().string();
			if (entry.is_regular_file(ec) && entry.path().extension() == ".json" && !stem.empty() && stem[0] != '_' && Lower(stem) != "english") {
				out.push_back(Lower(stem));
			}
		}
		std::sort(out.begin() + 1, out.end());
		return out;
	}

	void Reload()
	{
		std::lock_guard guard(lock);
		loaded = false;
		Load();
	}
}
