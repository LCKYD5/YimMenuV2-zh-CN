#include "GUISettings.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/frontend/manager/styles/Themes.hpp"
#include <unordered_map>

namespace YimMenu
{
	static std::vector<std::unique_ptr<ColorCommand>> g_ColorCommands;
	static std::unordered_map<std::string, float> g_RoundingValues;
	static std::unordered_map<std::string, std::unique_ptr<FloatCommand>> g_FloatCommands; // Global map for all FloatCommands
	static bool g_ColorInit = false, g_RoundingInit = false;

	static const std::string kSettingsFile = [] {
		char* path = nullptr;
		size_t len = 0;
		_dupenv_s(&path, &len, "APPDATA");
		std::string full = std::string(path ? path : "") + "\\YimMenuV2\\themes.json";
		free(path);
		return full;
	}();

	static std::string PrettyPrintLabel(const std::string& raw)
	{
		// Only display labels are localized. Keep theme keys and command IDs stable.
		const bool horizontal = raw.ends_with("_X");
		const bool vertical = raw.ends_with("_Y");
		auto key = horizontal || vertical ? raw.substr(0, raw.size() - 2) : raw;
		auto id = "Style." + key;
		const char* translated = I18n::Text(id.c_str());
		return (translated == id.c_str() ? key : std::string(translated)) + (horizontal ? I18n::Text(" Horizontal") : vertical ? I18n::Text(" Vertical") : "");
	}

	void SyncColorCommandsToStyle()
	{
		auto& style = ImGui::GetStyle();
		for (int i = 0; i < ImGuiCol_COUNT; i++)
			style.Colors[i] = g_ColorCommands[i]->GetState();
	}

	static void SyncRoundingToStyle()
	{
		auto& s = ImGui::GetStyle();
		for (auto& [k, v] : g_RoundingValues)
			if (k == "WindowRounding")
				s.WindowRounding = v;
			else if (k == "FrameRounding")
				s.FrameRounding = v;
			else if (k == "GrabRounding")
				s.GrabRounding = v;
			else if (k == "ScrollbarRounding")
				s.ScrollbarRounding = v;
			else if (k == "ChildRounding")
				s.ChildRounding = v;
			else if (k == "PopupRounding")
				s.PopupRounding = v;
			else if (k == "TabRounding")
				s.TabRounding = v;
	}

	static void LoadSettings()
	{
		if (!std::filesystem::exists(kSettingsFile))
			return;
		std::ifstream file(kSettingsFile);
		nlohmann::json json;
		file >> json;

		// Load colors
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			if (auto it = json.find(ImGui::GetStyleColorName(i)); it != json.end() && it->is_array())
				g_ColorCommands[i]->SetState(ImVec4((*it)[0], (*it)[1], (*it)[2], (*it)[3]));

		// Load rounding values
		for (const char* key : {"WindowRounding", "FrameRounding", "GrabRounding", "ScrollbarRounding", "ChildRounding", "PopupRounding", "TabRounding"})
			if (auto it = json.find(key); it != json.end())
				g_RoundingValues[key] = *it;

		// Load all float command values (except colors and rounding, which are handled)
		for (auto& [key, cmd] : g_FloatCommands)
		{
			if (auto it = json.find(key); it != json.end() && it->is_number())
			{
				cmd->SetState(it->get<float>());
			}
		}
	}

	static void SaveSettings()
	{
		nlohmann::json json;

		// Save colors
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
		{
			auto c = g_ColorCommands[i]->GetState();
			json[ImGui::GetStyleColorName(i)] = {c.x, c.y, c.z, c.w};
		}

		// Save rounding
		for (auto& [k, v] : g_RoundingValues)
			json[k] = v;

		// Save floats
		for (auto& [k, cmd] : g_FloatCommands)
			json[k] = cmd->GetState();

		std::filesystem::create_directories(std::filesystem::path(kSettingsFile).parent_path());
		std::ofstream(kSettingsFile) << json.dump(4);
	}

	void ApplyThemeToImGui()
	{
		auto& style = ImGui::GetStyle();

		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			style.Colors[i] = g_ColorCommands[i]->GetState();

		style.WindowRounding = g_RoundingValues["WindowRounding"];
		style.FrameRounding = g_RoundingValues["FrameRounding"];
		style.GrabRounding = g_RoundingValues["GrabRounding"];
		style.ScrollbarRounding = g_RoundingValues["ScrollbarRounding"];
		style.ChildRounding = g_RoundingValues["ChildRounding"];
		style.PopupRounding = g_RoundingValues["PopupRounding"];
		style.TabRounding = g_RoundingValues["TabRounding"];
	}


	void InitializeColorCommands()
	{
		if (g_ColorInit)
			return;
		auto& style = ImGui::GetStyle();
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
			g_ColorCommands.emplace_back(std::make_unique<ColorCommand>(
			    "ColorCommand." + std::string(ImGui::GetStyleColorName(i)),
			    PrettyPrintLabel(ImGui::GetStyleColorName(i)),
			    I18n::Text("Edit color for ") + PrettyPrintLabel(ImGui::GetStyleColorName(i)),
			    style.Colors[i]));

		if (!g_RoundingInit)
		{
			g_RoundingInit = true;
			g_RoundingValues = {
			    {"WindowRounding", style.WindowRounding},
			    {"FrameRounding", style.FrameRounding},
			    {"GrabRounding", style.GrabRounding},
			    {"ScrollbarRounding", style.ScrollbarRounding},
			    {"ChildRounding", style.ChildRounding},
			    {"PopupRounding", style.PopupRounding},
			    {"TabRounding", style.TabRounding}};
		}

		LoadSettings();
		SyncColorCommandsToStyle();
		SyncRoundingToStyle();
		g_ColorInit = true;
	}

	static void DrawStyleVec2(const char* label, float& x, float& y, float min, float max)
	{
		std::string nameX = std::string(label) + "_X";
		std::string nameY = std::string(label) + "_Y";

		// Use global float commands map
		if (!g_FloatCommands.count(nameX))
			g_FloatCommands[nameX] = std::make_unique<FloatCommand>(nameX.c_str(), PrettyPrintLabel(nameX), I18n::Text("Adjust ") + PrettyPrintLabel(nameX), min, max, x);
		if (!g_FloatCommands.count(nameY))
			g_FloatCommands[nameY] = std::make_unique<FloatCommand>(nameY.c_str(), PrettyPrintLabel(nameY), I18n::Text("Adjust ") + PrettyPrintLabel(nameY), min, max, y);

		float newX = g_FloatCommands[nameX]->GetState();
		float newY = g_FloatCommands[nameY]->GetState();

		bool changed = false;
		changed |= ImGui::SliderFloat(I18n::WidgetLabel(PrettyPrintLabel(nameX), nameX).c_str(), &newX, min, max, "%.1f");
		changed |= ImGui::SliderFloat(I18n::WidgetLabel(PrettyPrintLabel(nameY), nameY).c_str(), &newY, min, max, "%.1f");

		if (changed)
		{
			g_FloatCommands[nameX]->SetState(newX);
			g_FloatCommands[nameY]->SetState(newY);
			x = newX;
			y = newY;
			SaveSettings();
		}
	}

	static void DrawStyleFloat(const char* label, float& v, float min, float max)
	{
		std::string name(label);

		if (!g_FloatCommands.count(name))
			g_FloatCommands[name] = std::make_unique<FloatCommand>(name.c_str(), PrettyPrintLabel(name), I18n::Text("Adjust ") + PrettyPrintLabel(name), min, max, v);

		float newVal = g_FloatCommands[name]->GetState();
		if (ImGui::SliderFloat(I18n::WidgetLabel(PrettyPrintLabel(name), name).c_str(), &newVal, min, max, "%.1f"))
		{
			g_FloatCommands[name]->SetState(newVal);
			v = newVal;
			SaveSettings();
		}
	}

	static void DrawColorsTab()
	{
		bool changed = false;
		ImGui::Text("%s", I18n::Text("Modify Colors:"));
		ImGui::Separator();
		for (int i = 0; i < ImGuiCol_COUNT; ++i)
		{
			auto& cmd = g_ColorCommands[i];
			auto col = cmd->GetState();

			if (ImGui::ColorEdit4(I18n::WidgetLabel(PrettyPrintLabel(ImGui::GetStyleColorName(i)), ImGui::GetStyleColorName(i)).c_str(), (float*)&col))
			{
				cmd->SetState(col);
				changed = true;
			}
		}
		if (changed)
		{
			SyncColorCommandsToStyle();
			SaveSettings();
		}
	}

	static void DrawRoundingTab()
	{
		bool changed = false;
		ImGui::Text("%s", I18n::Text("Adjust Rounding:"));
		ImGui::Separator();
		for (auto& [k, v] : g_RoundingValues)
			if (ImGui::SliderFloat(I18n::WidgetLabel(PrettyPrintLabel(k), k).c_str(), &v, 0.0f, 20.0f, "%.1f"))
				changed = true;

		if (changed)
		{
			SyncRoundingToStyle();
			SaveSettings();
		}
	}

	static void DrawLayoutTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::Text("%s", I18n::Text("Layout & Alignment:"));
		ImGui::Separator();
		DrawStyleVec2("WindowPadding", s.WindowPadding.x, s.WindowPadding.y, 0.f, 32.f);
		DrawStyleVec2("ItemSpacing", s.ItemSpacing.x, s.ItemSpacing.y, 0.f, 32.f);
		DrawStyleVec2("ItemInnerSpacing", s.ItemInnerSpacing.x, s.ItemInnerSpacing.y, 0.f, 32.f);
		DrawStyleVec2("TouchExtraPadding", s.TouchExtraPadding.x, s.TouchExtraPadding.y, 0.f, 32.f);
		DrawStyleVec2("DisplaySafeAreaPadding", s.DisplaySafeAreaPadding.x, s.DisplaySafeAreaPadding.y, 0.f, 32.f);

		DrawStyleFloat("IndentSpacing", s.IndentSpacing, 0.f, 64.f);
		DrawStyleFloat("ColumnsMinSpacing", s.ColumnsMinSpacing, 0.f, 64.f);

		DrawStyleVec2("WindowTitleAlign", s.WindowTitleAlign.x, s.WindowTitleAlign.y, 0.f, 1.f);
		DrawStyleVec2("ButtonTextAlign", s.ButtonTextAlign.x, s.ButtonTextAlign.y, 0.f, 1.f);
		DrawStyleVec2("SelectableTextAlign", s.SelectableTextAlign.x, s.SelectableTextAlign.y, 0.f, 1.f);
	}

	static void DrawBorderTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::Text("%s", I18n::Text("Border Sizes:"));
		ImGui::Separator();
		DrawStyleFloat("WindowBorderSize", s.WindowBorderSize, 0.f, 8.f);
		DrawStyleFloat("FrameBorderSize", s.FrameBorderSize, 0.f, 8.f);
		DrawStyleFloat("TabBorderSize", s.TabBorderSize, 0.f, 8.f);
		DrawStyleFloat("PopupBorderSize", s.PopupBorderSize, 0.f, 8.f);
	}

	static void DrawGlobalTab()
	{
		auto& s = ImGui::GetStyle();
		ImGui::Text("%s", I18n::Text("Global Settings:"));
		ImGui::Separator();
		DrawStyleFloat("GlobalAlpha", s.Alpha, 0.1f, 1.f);
		DrawStyleFloat("DisabledAlpha", s.DisabledAlpha, 0.f, 1.f);
		DrawStyleFloat("MouseCursorScale", s.MouseCursorScale, 0.5f, 2.f);
		DrawStyleFloat("CurveTessellationTol", s.CurveTessellationTol, 0.1f, 10.f);
	}

	static void DrawFontTab()
	{
		ImGuiIO& io = ImGui::GetIO();
		static float scale = io.FontGlobalScale;
		ImGui::Text("%s", I18n::Text("Font Configuration:"));
		ImGui::Separator();
		ImGui::Text(I18n::Text("Current Scale: %.2f"), io.FontGlobalScale);
		ImGui::SliderFloat(I18n::Label("Font Scale").c_str(), &scale, 0.5f, 2.0f, "%.2f");
		if (ImGui::Button(I18n::Label("Apply Font Scale").c_str()))
			io.FontGlobalScale = scale;
	}

	std::shared_ptr<Category> DrawGUISettingsMenu()
	{
		InitializeColorCommands();
		auto imGuiCustomStyle = std::make_shared<Category>("Customize");
		imGuiCustomStyle->AddItem(std::make_unique<ImGuiItem>([] {
			ImGui::Text("%s", I18n::Text("ImGui Style Editor"));
			ImGui::Separator();
			if (ImGui::BeginTabBar("StyleTabs"))
			{
				if (ImGui::BeginTabItem(I18n::Label("Colors").c_str()))
				{
					DrawColorsTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(I18n::Label("Rounding").c_str()))
				{
					DrawRoundingTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(I18n::Label("Layout").c_str()))
				{
					DrawLayoutTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(I18n::Label("Border").c_str()))
				{
					DrawBorderTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(I18n::Label("Global").c_str()))
				{
					DrawGlobalTab();
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem(I18n::Label("Fonts").c_str()))
				{
					DrawFontTab();
					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
		}));
		return imGuiCustomStyle;
	}
}
