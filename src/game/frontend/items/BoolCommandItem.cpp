#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	BoolCommandItem::BoolCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<BoolCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void BoolCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", I18n::Text("Unknown!"));
			return;
		}

		bool enabled = m_Command->GetState();
		if (ImGui::Toggle(I18n::Label((m_LabelOverride ? *m_LabelOverride : m_Command->GetLabel()).c_str(), "cmd:" + m_Command->GetName()).c_str(), &enabled))
			m_Command->SetState(enabled);

		// TODO: refactor this

		const auto windowLabel = I18n::FormatLabel("{} Hotkey", "hotkey:" + m_Command->GetName(), I18n::Text(m_Command->GetLabel().c_str()));

		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", I18n::Text(m_Command->GetDescription().c_str()));
			if (GetAsyncKeyState(VK_OEM_3) & 0x8000)
				ImGui::OpenPopup(windowLabel.c_str());
		}

		ImGui::SetNextWindowSize(ImVec2(500, 120));
		if (ImGui::BeginPopupModal(windowLabel.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("%s", I18n::Text("Hover over the command name to change its hotkey"));
			ImGui::BulletText("%s", I18n::Text("Press any registered key to remove"));
			ImGui::Separator();


			ImGui::Spacing();
			if (ImGui::Button(I18n::Label("Close").c_str()) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
				ImGui::CloseCurrentPopup();

			ImGui::EndPopup();
		}
	}
}