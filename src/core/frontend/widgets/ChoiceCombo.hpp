#pragma once
#include "core/localization/Language.hpp"
#include <imgui.h>

namespace YimMenu
{
	// Use the plain text for the preview, and the enum index for each option.
	// ImGui's compact Combo API passes the same string to both places.
	inline bool ChoiceCombo(const char* label, int* selected, const std::string& choices)
	{
		const char* end = choices.data() + choices.size();
		const char* preview = nullptr;
		int index = 0;
		for (const char* text = choices.c_str(); text < end && *text; text += std::char_traits<char>::length(text) + 1)
		{
			if (index++ == *selected)
			{
				preview = text;
				break;
			}
		}

		const auto id = ImGui::GetID(label);
		if (!ImGui::BeginCombo(label, preview))
			return false;

		// ImGui reuses combo popup windows at the same depth.
		ImGui::PushID(static_cast<int>(id));
		const int previous = *selected;
		index = 0;
		for (const char* text = choices.c_str(); text < end && *text; text += std::char_traits<char>::length(text) + 1)
		{
			// All options share the key "option". PushID(index) distinguishes the rows.
			ImGui::PushID(index);
			if (ImGui::Selectable(I18n::WidgetLabel(text, "option").c_str(), index == previous))
				*selected = index;
			if (index == previous)
				ImGui::SetItemDefaultFocus();
			ImGui::PopID();
			++index;
		}
		ImGui::PopID();
		ImGui::EndCombo();
		return *selected != previous;
	}
}
