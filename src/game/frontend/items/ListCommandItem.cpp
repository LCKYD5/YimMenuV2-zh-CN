#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"

namespace YimMenu
{
	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void ListCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", I18n::Text("Unknown list!"));
			return;
		}

		int current_val = m_Command->GetState();
		auto& list = m_Command->GetList();
		const float fontSize = ImGui::GetFontSize();

		if (!m_SelectedItem.has_value() || m_MeasuredFontSize != fontSize || m_Revision != I18n::Revision() || m_MeasuredFont != ImGui::GetFont() || m_SelectedValue != current_val)
		{
			m_Revision = I18n::Revision();
			m_MeasuredFont = ImGui::GetFont();
			m_SelectedValue = current_val;
			m_SelectedItem.reset();
			float widest = 0.0f;
			for (auto& item : list)
			{
				if (item.first == current_val)
				{
					m_SelectedItem = item.second;
				}

				widest = std::max(widest, ImGui::CalcTextSize(I18n::Text(item.second)).x);
			}

			if (!m_SelectedItem.has_value())
				m_SelectedItem = "";

			m_MeasuredFontSize = fontSize;
			m_ItemWidth = widest + ImGui::GetFrameHeight() + 2.0f * ImGui::GetStyle().FramePadding.x;
		}

		ImGui::SetNextItemWidth(m_ItemWidth);
		if (ImGui::BeginCombo(I18n::Label((m_LabelOverride ? *m_LabelOverride : m_Command->GetLabel()).c_str(), "cmd:" + m_Command->GetName()).c_str(), I18n::Text(m_SelectedItem.value().c_str())))
		{
			ImGui::PushID(m_Command->GetName().c_str());
			for (auto& el : list)
			{
				// All rows share the key "option". PushID(el.first) supplies the option's unique value.
				ImGui::PushID(el.first);
				if (ImGui::Selectable(I18n::WidgetLabel(I18n::Text(el.second), "option").c_str(), el.first == current_val))
				{
					current_val = el.first;
					m_Command->SetState(el.first);
				}

				if (el.first == current_val)
				{
					m_SelectedItem = el.second; // just in case
					ImGui::SetItemDefaultFocus();
				}
				ImGui::PopID();
			}
			ImGui::PopID();
			ImGui::EndCombo();
		}
	}
}
