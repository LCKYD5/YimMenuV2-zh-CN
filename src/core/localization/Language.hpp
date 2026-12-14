#pragma once
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>

namespace YimMenu::I18n
{
	// Load once before creating UI objects. Reload and SetEnglish run on the UI thread.
	void Initialize(std::filesystem::path directory, std::string_view bundled);
	bool Reload();
	bool SetEnglish(bool enabled);
	bool English();
	std::uint64_t Revision();
	std::string Status();
	const std::filesystem::path& Directory();

	// A miss returns the caller's original pointer. Translated storage stays valid
	// across reloads, including for ImGui's retained localization entries.
	const char* Text(const char* source);
	const char* Chinese(const char* source);

	// UI thread only. These labels own their text for the current draw call.
	// Never cache a c_str() pointer. Use Text/Format for hints, tooltips and messages.
	[[nodiscard]] std::string Label(const char* source, std::string_view key = {});
	// For an already localized display, supply a non-localized key.
	[[nodiscard]] std::string WidgetLabel(std::string_view display, std::string_view key);

	// Store the English title separately so switches and reloads never change the internal name.
	struct Title
	{
		std::string key;
		std::string source;
	};
	const char* TitleText(const char* source, const std::string& key);
	std::string Choices(const char* source);

	template<typename... Args>
	std::string Format(const char* source, Args&&... args)
	{
		return std::vformat(Text(source), std::make_format_args(args...));
	}

	// The fallback ID is the template, never the formatted or translated result.
	template<typename... Args>
	[[nodiscard]] std::string FormatLabel(const char* source, std::string_view key, Args&&... args)
	{
		const std::string_view pattern(source);
		auto display = Format(source, args...);
		if (pattern.contains("###") || pattern.starts_with("##"))
			return display;
		return WidgetLabel(display, key.empty() ? pattern : key);
	}
}
