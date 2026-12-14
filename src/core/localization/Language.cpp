#include "Language.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <shared_mutex>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace YimMenu::I18n
{
	namespace
	{
		using Dictionary = std::map<std::string, std::string, std::less<>>;
		struct Catalog
		{
			std::filesystem::path directory;
			Dictionary bundled;
			std::shared_mutex lock;
			std::set<std::string> pool;
			std::map<std::string, const char*, std::less<>> current;
			std::atomic<bool> english{false};
			std::atomic<std::uint64_t> revision{0};
			std::string status;
		};

		Catalog& Data()
		{
			static Catalog catalog;
			return catalog;
		}

		// Only accept the project's actual format grammar. In particular user
		// input must never introduce a printf conversion such as %n.
		std::string Signature(std::string_view s)
		{
			std::string result;
			for (std::size_t i = 0; i < s.size(); ++i)
			{
				if (s[i] == '{')
				{
					auto end = s.find('}', i);
					if (end == s.npos || s.substr(i + 1, end - i - 1).find('{') != s.npos)
						throw std::runtime_error("unbalanced braces");
					result += s.substr(i, end - i + 1);
					i = end;
				}
				else if (s[i] == '}')
					throw std::runtime_error("unbalanced braces");
				else if (s[i] == '%')
				{
					if (s.substr(i, 4) == "%.2f")
					{
						result += "%.2f";
						i += 3;
					}
					else if (i + 1 < s.size() && std::string_view("dsXf%").find(s[i + 1]) != s.npos)
					{
						result += s.substr(i, 2);
						++i;
					}
					else if (i && s[i - 1] == '}')
						result += "%";
					else
						throw std::runtime_error("invalid percent sequence");
				}
				else if (s[i] == '|')
					result += '|';
			}
			return result;
		}

		std::string_view HiddenId(std::string_view s)
		{
			auto pos = s.find("##");
			return pos == s.npos ? std::string_view{} : s.substr(pos);
		}

		// Normalize once at load time. Legacy packs already carry the suffix.
		// Restore it before checking format tokens, including hidden ones in At##{}{}.
		std::string RestoreHiddenId(std::string_view key, std::string_view value)
		{
			const auto suffix = HiddenId(key);
			const auto supplied = HiddenId(value);
			if (key.starts_with("##") && value != key)
				throw std::runtime_error("cannot translate a hidden label");
			if (!suffix.empty() && !key.starts_with("##") &&
			    value.substr(0, value.size() - supplied.size()).find_first_not_of(" \r\n\t") == value.npos)
				throw std::runtime_error("missing visible text");

			std::string result(value);
			if (supplied.empty())
				result.append(suffix);
			// Also reject a trailing '#' that would turn a restored ## into ###.
			if (HiddenId(result) != suffix)
				throw std::runtime_error("incorrect hidden ID");
			return result;
		}

		Dictionary Parse(std::string_view input)
		{
			using Json = nlohmann::json;
			std::set<std::string> keys;
			auto checked = [&keys](int, Json::parse_event_t event, Json& value) {
				if (event == Json::parse_event_t::key && !keys.emplace(value.get<std::string>()).second)
					throw std::runtime_error("duplicate key: " + value.get<std::string>());
				return true;
			};
			auto root = Json::parse(input.begin(), input.end(), checked);
			if (!root.is_object())
				throw std::runtime_error("expected a JSON object");
			Dictionary result;
			for (const auto& [k, value] : root.items())
			{
				if (!value.is_string() || k.empty() || k.find('\0') != k.npos)
					throw std::runtime_error("invalid entry: " + k);
				const auto& raw = value.get_ref<const std::string&>();
				if (raw.empty()) // Empty values intentionally fall back to the bundled entry.
					continue;
				try
				{
					auto v = RestoreHiddenId(k, raw);
					if (v.size() > 8192 || v.find('\0') != v.npos || v.find_first_not_of(" \r\n\t") == v.npos ||
					    Signature(k) != Signature(v))
						throw std::runtime_error("invalid translation, placeholder or ID");
					if (k.find('|') != k.npos && (v.front() == '|' || v.back() == '|' || v.find("||") != v.npos))
						throw std::runtime_error("empty option");
					result.emplace(k, std::move(v));
				}
				catch (const std::exception& e)
				{
					throw std::runtime_error(k + " (" + e.what() + ")");
				}
			}
			return result;
		}

		void Publish(const Dictionary& values)
		{
			auto& data = Data();
			std::unique_lock guard(data.lock);
			decltype(data.current) next;
			for (const auto& [key, text] : values)
				next.emplace(key, data.pool.insert(text).first->c_str());
			data.current.swap(next);
			++data.revision;
		}

		void Write(const std::filesystem::path& file, std::string_view bytes)
		{
			std::ofstream out(file, std::ios::binary | std::ios::trunc);
			out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
			out.close();
			if (!out)
				throw std::runtime_error("cannot write " + file.filename().string());
		}
	}

	const char* Text(const char* source)
	{
		return English() ? source : Chinese(source);
	}

	std::string WidgetLabel(std::string_view display, std::string_view key)
	{
		std::string result(display.substr(0, display.find("##")));
		result.append("###").append(key);
		return result;
	}

	std::string Label(const char* source, std::string_view key)
	{
		const std::string_view original(source ? source : "");
		const char* display = Text(original.data());
		// An explicit ### ID or a wholly hidden label already identifies the widget.
		if (original.starts_with("##") || original.contains("###"))
			return display;
		// Visible##suffix still hashes the visible prefix. Keep the complete source
		// as the default key so Join##rid and Join##session stay distinct.
		return WidgetLabel(display, key.empty() ? original : key);
	}

	const char* Chinese(const char* source)
	{
		auto& data = Data();
		if (!source || !*source)
			return source;
		std::shared_lock guard(data.lock);
		auto it = data.current.find(source);
		return it == data.current.end() ? source : it->second;
	}

	const char* TitleText(const char* source, const std::string& key)
	{
		if (English())
			return source;
		if (!key.empty())
		{
			const char* localized = Chinese(key.c_str());
			if (localized != key.c_str())
				return localized;
		}
		return Chinese(source);
	}

	std::string Choices(const char* source)
	{
		std::string result(Text(source));
		std::replace(result.begin(), result.end(), '|', '\0');
		result.push_back('\0'); // c_str() supplies the second terminator.
		return result;
	}

	bool Reload()
	{
		auto& data = Data();
		try
		{
			const auto file = data.directory / "zh-CN.json";
			std::ifstream in(file, std::ios::binary);
			if (!in)
				throw std::runtime_error("cannot read zh-CN.json");
			const auto size = std::filesystem::file_size(file);
			if (size > 4 * 1024 * 1024)
				throw std::runtime_error("file exceeds 4 MiB");
			std::string bytes(static_cast<std::size_t>(size), '\0');
			if (!in.read(bytes.data(), static_cast<std::streamsize>(size)))
				throw std::runtime_error("incomplete read");
			auto edits = Parse(bytes);
			Dictionary next = data.bundled;
			std::size_t fallback = 0, untranslated = 0;
			for (const auto& [key, value] : data.bundled)
			{
				auto it = edits.find(key);
				if (it == edits.end())
					++fallback;
				else if (it->second == key)
					++untranslated;
			}
			for (auto& [key, value] : edits)
				next.insert_or_assign(key, std::move(value));
			Publish(next);
			data.status = std::string(Text("Translations loaded")) + " (" + std::to_string(edits.size()) + ")";
			if (fallback)
				data.status += std::string(" · ") + Text("Translations using built-in defaults") + " " + std::to_string(fallback);
			if (untranslated)
				data.status += std::string(" · ") + Text("Missing translations") + " " + std::to_string(untranslated);
			return true;
		}
		catch (const std::exception& e)
		{
			data.status = std::string(Text("Translation file error")) + " — " + e.what();
			return false;
		}
	}

	void Initialize(std::filesystem::path directory, std::string_view bundled)
	{
		auto& data = Data();
		data.directory = std::move(directory);
		try
		{
			if (!bundled.empty())
			{
				data.bundled = Parse(bundled);
				Publish(data.bundled);
			}
			std::filesystem::create_directories(data.directory);
			const auto file = data.directory / "zh-CN.json";
			if (!bundled.empty() && !std::filesystem::exists(file))
				Write(file, bundled);
			std::string preference;
			std::ifstream(data.directory / "language.txt") >> preference;
			data.english = preference == "en-US";
			Reload();
		}
		catch (const std::exception& e)
		{
			data.status = std::string("语言包初始化失败 / Language error — ") + e.what();
		}
	}

	bool SetEnglish(bool enabled)
	{
		auto& data = Data();
		try
		{
			Write(data.directory / "language.txt", enabled ? "en-US" : "zh-CN");
			data.english = enabled;
			++data.revision;
			data.status.clear();
			return true;
		}
		catch (const std::exception& e)
		{
			data.status = e.what();
			return false;
		}
	}

	bool English() { return Data().english.load(); }
	std::uint64_t Revision() { return Data().revision.load(); }
	std::string Status() { return Data().status; }
	const std::filesystem::path& Directory() { return Data().directory; }
}
