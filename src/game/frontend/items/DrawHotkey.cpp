#include "DrawHotkey.hpp"

namespace YimMenu
{
	void DrawHotkey(CommandLink* link, std::string_view label)
	{
		ImGui::PushID(link);

		ImGui::Button(I18n::WidgetLabel(label, "binding").c_str());

		bool active = ImGui::IsItemActive();

		if (active)
		{
			HotkeySystem::SetBeingModifed(true);
			g_HotkeySystem.CreateHotkey(link->m_Chain);
		}

		ImGui::SameLine(std::max(250.0f, ImGui::GetItemRectSize().x + 16.0f));
		ImGui::BeginGroup();

		if (link->m_Chain.empty())
		{
			if (active)
				ImGui::Text("%s", I18n::Text("Press any button..."));
			else
				ImGui::Text("%s", I18n::Text("No hotkey assigned"));
		}
		else
		{
			int removedKey = -1;
			int i = 0;
			for (auto key : link->m_Chain)
			{
				auto key_label = g_HotkeySystem.GetHotkeyLabel(key);
				ImGui::SetNextItemWidth(std::max(35.0f, ImGui::CalcTextSize(key_label.c_str()).x + 16.0f));

				ImGui::PushID(i);
				ImGui::InputText("##keylabel", key_label.data(), key_label.size() + 1, ImGuiInputTextFlags_ReadOnly);
				if (ImGui::IsItemClicked())
					removedKey = key;
				ImGui::PopID();

				i++;
				ImGui::SameLine();
			}
			if (removedKey >= 0)
			{
				std::erase(link->m_Chain, removedKey);
				g_HotkeySystem.MarkStateDirty();
			}

			ImGui::SameLine();
			if (ImGui::Button(I18n::Label("Clear").c_str()))
			{
				link->m_Chain.clear();
				g_HotkeySystem.MarkStateDirty();
			}
		}

		ImGui::EndGroup();

		ImGui::Spacing();

		ImGui::PopID();
	}
}