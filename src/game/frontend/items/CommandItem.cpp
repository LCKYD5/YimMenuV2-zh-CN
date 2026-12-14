#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/HotkeySystem.hpp"
#include "core/backend/FiberPool.hpp"
#include "DrawHotkey.hpp"

namespace YimMenu
{
	CommandItem::CommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<Command>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void CommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", I18n::Text("Unknown!"));
			return;
		}

		if (ImGui::Button(I18n::Label((m_LabelOverride ? *m_LabelOverride : m_Command->GetLabel()).c_str(), "cmd:" + m_Command->GetName()).c_str()))
		{
			// Capture the command by value, not 'this'. This item may be drawn from a 
			// Lua command handle's :draw()) and gets destroyed before the FiberPool task runs.
			auto command = m_Command;
			FiberPool::Push([command] {
				command->Call();
			});
		}

		// TODO: refactor this

		const auto windowLabel = I18n::FormatLabel("{} Hotkey", "hotkey:" + m_Command->GetName(), I18n::Text(m_Command->GetLabel().c_str()));

		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", I18n::Text(m_Command->GetDescription().c_str()));
			if (GetAsyncKeyState(VK_CAPITAL) & 0x8000)
				ImGui::OpenPopup(windowLabel.c_str());
		}

		ImGui::SetNextWindowSize(ImVec2(500, 120));
		if (ImGui::BeginPopupModal(windowLabel.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("%s", I18n::Text("Enter a keystroke"));

			ImGui::Separator();

			HotkeySystem::SetBeingModifed(true);

			if (auto it = g_HotkeySystem.m_CommandHotkeys.find(m_Command->GetHash()); it != g_HotkeySystem.m_CommandHotkeys.end())
				DrawHotkey(&it->second, I18n::Text(m_Command->GetLabel().c_str()));

			ImGui::Spacing();
			if (ImGui::Button(I18n::Label("Close").c_str()) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
			{
				HotkeySystem::SetBeingModifed(false);
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}
	}
}