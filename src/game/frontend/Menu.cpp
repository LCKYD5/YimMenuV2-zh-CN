#include "Menu.hpp"
#include "fonts/FontResource.h"
#include <imgui_internal.h>
#include "core/frontend/manager/UIManager.hpp"
#include "core/renderer/Renderer.hpp"
#include "game/frontend/fonts/Fonts.hpp"
#include "submenus/Self.hpp"
#include "submenus/Vehicle.hpp"
#include "submenus/Teleport.hpp"
#include "submenus/Network.hpp"
#include "submenus/Players.hpp"
#include "submenus/Recovery.hpp"
#include "submenus/Settings.hpp"
#include "submenus/Debug.hpp"
#include "submenus/World.hpp"
#include "Onboarding.hpp"

namespace YimMenu
{
	static void LocalizeWidgets();

	void Menu::Init()
	{
		// Arguably the only place this file should be edited at for more menus
		UIManager::AddSubmenu(std::make_shared<Submenus::Self>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Vehicle>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Teleport>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Network>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Players>());
		UIManager::AddSubmenu(std::make_shared<Submenus::World>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Recovery>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Settings>());
		UIManager::AddSubmenu(std::make_shared<Submenus::Debug>());

		Renderer::AddRendererCallback(
		    [&] {
			    static std::uint64_t revision = 0;
			    if (revision != I18n::Revision())
			    {
				    LocalizeWidgets();
				    revision = I18n::Revision();
			    }
			    ProcessOnboarding();
			    if (!GUI::IsOpen())
				    return;

			    ImGui::PushFont(Menu::Font::g_DefaultFont, Menu::Font::g_DefaultFontSize);
			    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImU32(ImColor(15, 15, 15)));

			    UIManager::Draw();

			    ImGui::PopStyleColor();
			    ImGui::PopFont();
		    },
		    -1);
	}

	// The DX12 backend loads glyphs on demand. Keep the original font bytes
	// in the module for the lifetime of every ImGui font size.
	static ImFont* CreateTextFont(ImGuiIO& io, float size)
	{
		ImFontConfig cfg{};
		cfg.FontDataOwnedByAtlas = false;
		if (auto resource = FindResourceW(g_DllInstance, MAKEINTRESOURCEW(YIM_TEXT_FONT), MAKEINTRESOURCEW(10)))
		{
			auto bytes = SizeofResource(g_DllInstance, resource);
			auto handle = LoadResource(g_DllInstance, resource);
			if (auto data = handle ? LockResource(handle) : nullptr; data && bytes)
			{
				if (auto font = io.Fonts->AddFontFromMemoryTTF(data, static_cast<int>(bytes), size, &cfg))
					return font;
			}
		}

		// Fallback for builds made without the resource.
		if (const auto root = std::getenv("SYSTEMROOT"))
		{
			const auto file = std::filesystem::path(root) / "Fonts" / "msyh.ttc";
			std::error_code ec;
			if (std::filesystem::is_regular_file(file, ec))
				if (auto font = io.Fonts->AddFontFromFileTTF(file.string().c_str(), size))
					return font;
		}
		return io.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::MainFont), sizeof(Fonts::MainFont), size, &cfg);
	}

	static void LocalizeWidgets()
	{
		const ImGuiLocEntry entries[] = {
		    {ImGuiLocKey_TableSizeOne, I18n::Text("Size column to fit###SizeOne")},
		    {ImGuiLocKey_TableSizeAllFit, I18n::Text("Size all columns to fit###SizeAll")},
		    {ImGuiLocKey_TableSizeAllDefault, I18n::Text("Size all columns to default###SizeAll")},
		    {ImGuiLocKey_TableResetOrder, I18n::Text("Reset order###ResetOrder")},
		    {ImGuiLocKey_WindowingMainMenuBar, I18n::Text("(Main menu bar)")},
		    {ImGuiLocKey_WindowingPopup, I18n::Text("(Popup)")},
		    {ImGuiLocKey_WindowingUntitled, I18n::Text("(Untitled)")},
		    {ImGuiLocKey_OpenLink_s, I18n::Text("Open '%s'")},
		    {ImGuiLocKey_CopyLink, I18n::Text("Copy Link###CopyLink")}};
		ImGui::LocalizeRegisterEntries(entries, IM_ARRAYSIZE(entries));
	}

	void Menu::SetupFonts()
	{
		auto& IO = ImGui::GetIO();
		auto file_path = std::filesystem::path(std::getenv("appdata")) / "YimMenuV2" / "imgui.ini";
		static auto path = file_path.string();
		IO.IniFilename = path.c_str();
		IO.LogFilename = NULL;
		ImFontConfig FontCfg{};
		FontCfg.FontDataOwnedByAtlas = false;

		LocalizeWidgets();
		IO.FontDefault = nullptr;
		IO.Fonts->Clear();
		// ImGui 1.92 can render all five sizes from one copy of the font.
		Menu::Font::g_DefaultFont = CreateTextFont(IO, Menu::Font::g_DefaultFontSize);
		Menu::Font::g_OptionsFont = Menu::Font::g_DefaultFont;
		Menu::Font::g_ChildTitleFont = Menu::Font::g_DefaultFont;
		Menu::Font::g_ChatFont = Menu::Font::g_DefaultFont;
		Menu::Font::g_OverlayFont = Menu::Font::g_DefaultFont;
		static const ImWchar full_range[] = {0x0020, 0xFFFF, 0};
		Menu::Font::g_AwesomeFont = IO.Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t*>(Fonts::IconFont), sizeof(Fonts::IconFont), Menu::Font::g_AwesomeFontSize, &FontCfg, full_range);

		UIManager::SetOptionsFont(Menu::Font::g_OptionsFont);
		ResetFontSelection();
		Renderer::SetFontsUpdated();
	}
}
