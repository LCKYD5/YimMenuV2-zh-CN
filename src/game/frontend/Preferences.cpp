#include "Menu.hpp"
#include "fonts/FontResource.h"
#include "core/frontend/manager/UIManager.hpp"
#include "core/localization/Language.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include "core/settings/IStateSerializer.hpp"
#include "core/util/Strings.hpp"
#include <algorithm>
#include <cwctype>
#include <cstring>
#include <optional>
#include <shellapi.h>

namespace YimMenu::Menu
{
	namespace
	{
		namespace fs = std::filesystem;
		struct FontSelection
		{
			fs::path directory;
			std::map<std::string, fs::path> available;
			std::map<std::string, ImFont*> loaded;
			std::optional<std::string> pending;
			std::string selected;
			std::string error;
		};
		FontSelection fonts;

		class KeyboardNavigationPreference final : public IStateSerializer
		{
			std::atomic<bool> m_Enabled{false};

		public:
			KeyboardNavigationPreference() : IStateSerializer("keyboard_navigation") {}

			bool IsEnabled() const { return m_Enabled.load(); }

			void SetEnabled(bool enabled)
			{
				if (m_Enabled.exchange(enabled) != enabled)
					MarkStateDirty();
			}

			void SaveStateImpl(nlohmann::json& state) override
			{
				state["enabled"] = IsEnabled();
			}

			void LoadStateImpl(nlohmann::json& state) override
			{
				auto it = state.find("enabled");
				m_Enabled.store(it != state.end() && it->is_boolean() && it->get<bool>());
			}
		};

		KeyboardNavigationPreference g_KeyboardNavigation;

		void RefreshFonts()
		{
			std::error_code ec;
			fs::create_directories(fonts.directory, ec);
			fonts.available.clear();
			for (fs::directory_iterator it(fonts.directory, ec), end; !ec && it != end; it.increment(ec))
			{
				if (!it->is_regular_file(ec) || it->is_symlink(ec))
					continue;
				auto ext = it->path().extension().wstring();
				std::transform(ext.begin(), ext.end(), ext.begin(), [](wchar_t c) { return std::towlower(c); });
				if (ext != L".ttf" && ext != L".otf" && ext != L".ttc")
					continue;
				auto name = it->path().filename().u8string();
				fonts.available.emplace(std::string(name.begin(), name.end()), it->path());
			}
		}

		ImFont* LoadFont(const std::string& name)
		{
			if (auto known = fonts.loaded.find(name); known != fonts.loaded.end())
				return known->second;
			auto file = fonts.available.find(name);
			if (file == fonts.available.end())
				return nullptr;
			std::ifstream input(file->second, std::ios::binary | std::ios::ate);
			auto length = static_cast<std::streamoff>(input.tellg());
			if (length < 256 || length > 64 * 1024 * 1024)
				return nullptr;
			std::vector<char> bytes(static_cast<std::size_t>(length));
			if (!input.seekg(0).read(bytes.data(), length))
				return nullptr;
			std::string_view magic(bytes.data(), 4);
			if (magic != std::string_view("\0\1\0\0", 4) && magic != "OTTO" && magic != "ttcf" && magic != "true")
				return nullptr;
			auto* atlas = ImGui::GetIO().Fonts;
			// Use an ImGui allocation so the atlas owns it across frames.
			void* copy = ImGui::MemAlloc(bytes.size());
			if (!copy)
				return nullptr;
			std::memcpy(copy, bytes.data(), bytes.size());
			auto* font = atlas->AddFontFromMemoryTTF(copy, static_cast<int>(bytes.size()), Font::g_DefaultFontSize);
			if (!font)
				return nullptr;
			// A Latin-only font still needs the bundled CJK glyphs.
			if (auto res = FindResourceW(g_DllInstance, MAKEINTRESOURCEW(YIM_TEXT_FONT), MAKEINTRESOURCEW(10)))
			{
				if (auto handle = LoadResource(g_DllInstance, res))
				{
					if (auto data = LockResource(handle))
					{
						ImFontConfig cfg{};
						cfg.MergeMode = true;
						cfg.FontDataOwnedByAtlas = false;
						atlas->AddFontFromMemoryTTF(data, static_cast<int>(SizeofResource(g_DllInstance, res)), Font::g_DefaultFontSize, &cfg);
					}
				}
			}
			fonts.loaded.emplace(name, font);
			return font;
		}
	}

	void ResetFontSelection()
	{
		fonts = {};
		fonts.directory = I18n::Directory().parent_path() / "fonts";
		fonts.loaded.emplace("", Font::g_DefaultFont);
		RefreshFonts();
		std::ifstream config(fonts.directory / "selected.txt", std::ios::binary);
		std::string name;
		if (std::getline(config, name) && !name.empty())
			fonts.pending = name;
	}

	// Called between frames, before ImGui locks its atlas.
	void UpdateFont()
	{
		if (!fonts.pending)
			return;
		std::string name = std::move(*fonts.pending);
		fonts.pending.reset();
		auto* font = LoadFont(name);
		if (!font)
		{
			fonts.error = "Unable to load font";
			return;
		}
		ImGui::GetIO().FontDefault = font;
		Font::g_DefaultFont = Font::g_OptionsFont = Font::g_ChildTitleFont = Font::g_ChatFont = Font::g_OverlayFont = font;
		UIManager::SetOptionsFont(font);
		fonts.selected = name;
		std::ofstream config(fonts.directory / "selected.txt", std::ios::binary);
		config << name;
		config.close();
		fonts.error = config ? "" : "Cannot save preference";
	}

	void ApplyKeyboardNavigationPreference()
	{
		auto& flags = ImGui::GetIO().ConfigFlags;
		if (g_KeyboardNavigation.IsEnabled())
			flags |= ImGuiConfigFlags_NavEnableKeyboard;
		else
			flags &= ~ImGuiConfigFlags_NavEnableKeyboard;
	}

	void DrawKeyboardNavigationPreference()
	{
		bool enabled = g_KeyboardNavigation.IsEnabled();
		if (ImGui::Checkbox(I18n::Label("Enable keyboard navigation").c_str(), &enabled))
		{
			g_KeyboardNavigation.SetEnabled(enabled);
			ApplyKeyboardNavigationPreference();
		}
		ImGui::TextWrapped("%s", I18n::Text("Allow keyboard navigation of menu controls. Text input is unaffected."));
	}

	void DrawPreferences()
	{
		using I18n::Text;
		ImGui::TextUnformatted(Text("Interface language"));
		if (ImGui::RadioButton("简体中文", !I18n::English()))
			I18n::SetEnglish(false);
		ImGui::SameLine();
		if (ImGui::RadioButton("English", I18n::English()))
			I18n::SetEnglish(true);
		if (ImGui::Button(I18n::Label("Open language folder").c_str()))
			ShellExecuteW(nullptr, L"open", I18n::Directory().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		ImGui::SameLine();
		if (ImGui::Button(I18n::Label("Reload translations").c_str()))
			I18n::Reload();
		ImGui::TextWrapped("%s", Text("Edit a copy in the language folder, then reload."));
		const auto message = I18n::Status();
		if (!message.empty())
			ImGui::TextWrapped("%s", message.c_str());
		ImGui::Separator();
		ImGui::SetNextItemWidth(245);
		if (ImGui::BeginCombo(I18n::Label("Custom font").c_str(), fonts.selected.empty() ? Text("Embedded font") : fonts.selected.c_str()))
		{
			if (ImGui::Selectable(I18n::Label("Embedded font").c_str(), fonts.selected.empty()))
				fonts.pending = "";
			for (const auto& [name, path] : fonts.available)
				if (ImGui::Selectable(name.c_str(), name == fonts.selected))
					fonts.pending = name;
			ImGui::EndCombo();
		}
		if (ImGui::Button(I18n::Label("Open font folder").c_str()))
			ShellExecuteW(nullptr, L"open", fonts.directory.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		ImGui::SameLine();
		if (ImGui::Button(I18n::Label("Refresh fonts").c_str()))
			RefreshFonts();
		if (!fonts.error.empty())
			ImGui::TextWrapped("%s", Text(fonts.error.c_str()));
		ImGui::Separator();
	}

	void DrawCommandSearch()
	{
		struct Result
		{
			std::string label, description, id, searchable;
		};
		static std::vector<Result> rows;
		static std::uint64_t version = ~std::uint64_t{};
		static std::size_t previousCount = 0;
		auto& commands = Commands::GetCommands();
		if (version != I18n::Revision() || previousCount != commands.size())
		{
			rows.clear();
			for (auto& [hash, cmd] : commands)
			{
				if (!cmd || cmd->GetLabel().empty() || !cmd->ShouldSaveState())
					continue;
				const auto& label = cmd->GetLabel();
				const auto& desc = cmd->GetDescription();
				Result row{I18n::Text(label.c_str()), I18n::Text(desc.c_str()), cmd->GetName(), {}};
				row.searchable = label + "\n" + I18n::Chinese(label.c_str()) + "\n" + desc + "\n" + I18n::Chinese(desc.c_str()) + "\n" + row.id;
				std::transform(row.searchable.begin(), row.searchable.end(), row.searchable.begin(), LowerAscii);
				rows.push_back(std::move(row));
			}
			std::sort(rows.begin(), rows.end(), [](const Result& a, const Result& b) { return a.label < b.label; });
			version = I18n::Revision();
			previousCount = commands.size();
		}
		static char query[256]{};
		ImGui::SetNextItemWidth(-1);
		ImGui::InputTextWithHint("##commandSearch", I18n::Text("Search by Chinese, English or ID"), query, sizeof(query));
		std::string term(query);
		std::transform(term.begin(), term.end(), term.begin(), LowerAscii);
		bool found = false;
		for (const auto& row : rows)
		{
			if (row.searchable.find(term) == std::string::npos)
				continue;
			found = true;
			ImGui::Separator();
			ImGui::TextUnformatted(row.label.c_str());
			ImGui::SameLine();
			ImGui::TextDisabled("%s", row.id.c_str());
			if (!row.description.empty())
				ImGui::TextWrapped("%s", row.description.c_str());
		}
		if (!found)
			ImGui::TextUnformatted(I18n::Text("No matching commands"));
	}
}
