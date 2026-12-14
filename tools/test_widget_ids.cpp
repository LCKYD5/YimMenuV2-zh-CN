// Standalone C++23 test. Link Language.cpp and the four Dear ImGui core sources.
// Build with assertions enabled. No game, graphics backend or user files needed.
#include "core/frontend/manager/UIItem.hpp"
#include "core/frontend/widgets/ChoiceCombo.hpp"
#include "core/localization/Language.hpp"
#include <cassert>
#include <chrono>
#include <fstream>
#include <iostream>
#include <imgui_internal.h>
#ifdef NDEBUG
#error This test needs assertions enabled
#endif

using namespace YimMenu;

struct TestItem : UIItem
{
	ImGuiID id{};
	void Draw() override
	{
		ImGui::Button(I18n::Label("Confirm").c_str());
		id = ImGui::GetItemID();
	}
};

static ImGuiID Id(const std::string& label)
{
	return ImGui::GetID(label.c_str());
}

int main()
{
	namespace fs = std::filesystem;
	const auto dir = fs::temp_directory_path() /
	    ("ym-widget-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
	assert(fs::create_directory(dir));
	I18n::Initialize(dir, R"({
		"Confirm":"确认","Accept":"确认","Join##rid":"加入##rid","Join##session":"加入##session",
		"Tab###custom":"标签###custom","{} Hotkey":"{} 热键","Treasure Chest":"宝箱","Treasure Chests":"宝箱",
		"At##{}{}":"位置##{}{}","{} TEX [0,{}]##2":"{} 纹理 [0,{}]##2"
	})");
	ImGui::CreateContext();
	auto& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
	io.DisplaySize = {800, 600};
	io.ConfigDebugHighlightIdConflicts = true;
	auto a = std::make_shared<TestItem>();
	auto b = std::make_shared<TestItem>();
	ImGuiID first{}, second{}, tab{}, modal{}, command{}, session{}, formatted{};
	for (int frame = 0; frame < 4; ++frame)
	{
		if (frame == 1)
			assert(I18n::SetEnglish(true));
		if (frame == 2)
		{
			std::ofstream(dir / "zh-CN.json") << R"({
				"Confirm":"确定","Treasure Chest":"箱子","Join##session":"加入","Join##rid":"加入",
				"Tab###custom":"新标签","At##{}{}":"位置","{} TEX [0,{}]##2":"{} 纹理 [0,{}]"
			})";
			assert(I18n::Reload() && I18n::SetEnglish(false));
		}
		if (frame == 3)
		{
			const auto revision = I18n::Revision();
			for (const char* bad : {R"({"Join##session":"加入##rid"})", R"({"Tab###custom":"错误##custom"})",
			         R"({"At##{}{}":"位置{}"})", R"({"{} TEX [0,{}]##2":"纹理"})", R"({"Save":"保存##extra"})",
			         R"({"##filter":"显示"})", R"({"Join##session":"加入#"})", R"({"Join##session":"##session"})"})
			{
				std::ofstream(dir / "zh-CN.json") << bad;
				assert(!I18n::Reload() && I18n::Revision() == revision);
			}
		}
		ImGui::NewFrame();
		ImGui::SetNextWindowSize({600, 450});
		ImGui::Begin("test");
		const int depth = ImGui::GetCurrentWindow()->IDStack.Size;
		DrawItem(nullptr);
		DrawItem(a);
		DrawItem(b);
		assert(depth == ImGui::GetCurrentWindow()->IDStack.Size);
		assert(a->id != b->id);
		assert(Id(I18n::Label("Confirm")) != Id(I18n::Label("Accept")));
		assert(Id(I18n::Label("Confirm", "same")) == Id(I18n::Label("Accept", "same")));
		int choice = 1;
		assert(!ChoiceCombo("##choice", &choice, I18n::Choices("First|Second")));
		assert(choice == 1);
		assert(I18n::Label("##filter") == "##filter");
		assert(Id(I18n::Label("Tab###custom")) == Id("###custom"));
		if (frame >= 2)
			assert(I18n::Label("Tab###custom") == "新标签###custom");
		if (frame != 1)
		{
			assert(std::string_view(I18n::Text("Join##session")) == "加入##session");
			assert(I18n::Format("At##{}{}", 4, 2) == "位置##42");
			assert(I18n::FormatLabel("At##{}{}", "at:4:2", 4, 2) == "位置###at:4:2");
			assert(I18n::Format("{} TEX [0,{}]##2", "帽子", 5) == "帽子 纹理 [0,5]##2");
		}
		const auto join = I18n::Label("Join##session");
		assert(Id(join) != Id(I18n::Label("Join##rid")));
		assert(std::string(join.c_str(), ImGui::FindRenderedTextEnd(join.c_str())) == (frame == 1 ? "Join" : "加入"));
		const auto label = I18n::Label("Treasure Chest", "cmd:treasurechestindex");
		assert(Id(label) != Id(I18n::Label("Treasure Chests")));
		assert(Id(label) == Id(I18n::Label("New English name", "cmd:treasurechestindex")));
		assert(std::string_view(I18n::Text("Treasure Chest")).find('#') == std::string_view::npos);
		if (!frame)
			assert(label == "宝箱###cmd:treasurechestindex");
		if (frame == 1)
			assert(label == "Treasure Chest###cmd:treasurechestindex");
		if (frame == 2)
			assert(label == "箱子###cmd:treasurechestindex");
		const auto hotkey = I18n::FormatLabel("{} Hotkey", "hotkey:treasurechestindex", I18n::Text("Treasure Chest"));
		const auto dynamic = I18n::FormatLabel("Range {}", {}, 10 + frame);
		if (!frame)
		{
			first = a->id;
			second = b->id;
			command = Id(label);
			session = Id(join);
			formatted = Id(dynamic);
			modal = Id(hotkey);
			ImGui::OpenPopup(hotkey.c_str());
		}
		assert(a->id == first && b->id == second && Id(label) == command);
		assert(Id(join) == session && Id(dynamic) == formatted && Id(hotkey) == modal);
		assert(ImGui::BeginPopupModal(hotkey.c_str()));
		if (frame == 3)
			ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
		assert(ImGui::BeginTabBar("##tabs"));
		if (ImGui::BeginTabItem(I18n::Label("Confirm").c_str()))
			ImGui::EndTabItem();
		if (ImGui::BeginTabItem(I18n::Label("Accept").c_str()))
			ImGui::EndTabItem();
		auto* bar = ImGui::GetCurrentContext()->CurrentTabBar;
		assert(bar->Tabs.Size == 2 && bar->Tabs[0].ID != bar->Tabs[1].ID);
		if (frame == 0)
			tab = bar->Tabs[0].ID;
		assert(bar->Tabs[0].ID == tab);
		if (frame > 0)
			assert(bar->SelectedTabId == tab);
		ImGui::EndTabBar();
		ImGui::End();
		ImGui::EndFrame();
	}
	ImGui::DestroyContext();
	fs::remove_all(dir);
	std::cout << "PASS: scopes, language, reload, hidden suffixes, stable command, tab and popup IDs\n";
}
