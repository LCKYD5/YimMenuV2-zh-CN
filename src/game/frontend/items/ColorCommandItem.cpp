#include "Items.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	ColorCommandItem::ColorCommandItem(joaat_t id, std::optional<std::string> labelOverride) :
	    m_Command(Commands::GetCommand<ColorCommand>(id)),
	    m_LabelOverride(labelOverride)
	{
	}

	void ColorCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", I18n::Text("Unknown color picker!"));
			return;
		}

		auto color = m_Command->GetState();
		const auto label = I18n::Label((m_LabelOverride ? *m_LabelOverride : m_Command->GetLabel()).c_str(), "cmd:" + m_Command->GetName());

		ImGui::SameLine();

		ImGui::SetNextItemWidth(150);
		if (ImGui::ColorButton(label.c_str(), color))
		{
			ImGui::OpenPopup(label.c_str());
		}

		if (ImGui::BeginPopup(label.c_str()))
		{
			if (ImGui::ColorPicker4("##picker", (float*)&color))
			{
				m_Command->SetState(color);
			}
			ImGui::EndPopup();
		}
	}
}