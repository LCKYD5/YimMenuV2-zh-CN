#include "DrawVariable.hpp"
#include "core/frontend/widgets/ChoiceCombo.hpp"
#include "core/frontend/widgets/imgui_bitfield.hpp"
#include "types/script/scrVector.hpp"

namespace YimMenu
{
	void DrawSavedVariableEdit(const SavedVariableBase& var, void* value)
	{
		if (!value)
			return ImGui::TextDisabled("%s", I18n::Text("Invalid"));

		switch (var.type)
		{
		case VariableType::INT:
		{
			ImGui::SetNextItemWidth(200.f);
			ImGui::InputScalar(I18n::Label("Value").c_str(), ImGuiDataType_S32, static_cast<int*>(value));
			break;
		}
		case VariableType::INT64:
		{
			ImGui::SetNextItemWidth(200.f);
			ImGui::InputScalar(I18n::Label("Value").c_str(), ImGuiDataType_S64, static_cast<std::int64_t*>(value));
			break;
		}
		case VariableType::BITSET:
		{
			ImGui::SetNextItemWidth(200.f);
			ImGui::Bitfield(I18n::Label("Value").c_str(), static_cast<int*>(value));
			break;
		}
		case VariableType::BOOL:
		{
			ImGui::Checkbox(I18n::Label("Value").c_str(), static_cast<bool*>(value));
			break;
		}
		case VariableType::FLOAT:
		{
			ImGui::SetNextItemWidth(200.f);
			ImGui::InputScalar(I18n::Label("Value").c_str(), ImGuiDataType_Float, static_cast<float*>(value));
			break;
		}
		case VariableType::VECTOR:
		{
			auto vectorPtr = (rage::scrVector*)value;
			ImGui::PushItemWidth(100.f);
			ImGui::InputScalar("X", ImGuiDataType_Float, &vectorPtr->x);
			ImGui::SameLine();
			ImGui::InputScalar("Y", ImGuiDataType_Float, &vectorPtr->y);
			ImGui::SameLine();
			ImGui::InputScalar("Z", ImGuiDataType_Float, &vectorPtr->z);
			ImGui::PopItemWidth();
			break;
		}
		case VariableType::STRING:
		{
			ImGui::SetNextItemWidth(200.f);
			ImGui::InputText(I18n::Label("Value").c_str(), static_cast<char*>(value), 255);
			break;
		}
		}
	}

	void DrawSavedVariablePreview(const SavedVariableBase& var, void* value)
	{
		if (!value)
		{
			ImGui::Selectable(I18n::Label("Invalid").c_str(), false, ImGuiSelectableFlags_Disabled);
			return;
		}

		switch (var.type)
		{
		case VariableType::INT:
		{
			ImGui::Selectable(std::to_string(*static_cast<int*>(value)).c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::INT64:
		{
			ImGui::Selectable(std::to_string(*static_cast<std::int64_t*>(value)).c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::BITSET:
		{
			std::ostringstream bitset;
			bitset << HEX(*static_cast<int*>(value));
			ImGui::Selectable(bitset.str().c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::BOOL:
		{
			ImGui::Selectable(I18n::WidgetLabel(*static_cast<bool*>(value) ? I18n::Text("True") : I18n::Text("False"), "value:bool").c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::FLOAT:
		{
			ImGui::Selectable(std::to_string(*static_cast<float*>(value)).c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::VECTOR:
		{
			auto vectorPtr = (rage::scrVector*)value;
			std::ostringstream vector;
			vector << "X: " << std::fixed << std::setprecision(2) << vectorPtr->x << " Y: " << vectorPtr->y << " Z: " << vectorPtr->z;
			ImGui::Selectable(vector.str().c_str(), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		case VariableType::STRING:
		{
			ImGui::Selectable(static_cast<char*>(value), false, ImGuiSelectableFlags_Disabled);
			break;
		}
		}
	}

	void DrawSavedVariable(SavedVariableBase& var)
	{
		uint32_t step = 1;
		uint32_t step_fast = 100;

		ImGui::SetNextItemWidth(200.0f);
		ImGui::InputScalar(I18n::Label("Index").c_str(), ImGuiDataType_U32, &var.base, &step, &step_fast);
		ImGui::SameLine();
		ImGui::SetNextItemWidth(100.0f);
		ChoiceCombo("##var_type", (int*)&var.type, I18n::Choices("Int|Int64|Bitset|Bool|Float|Vector|String"));

		for (int i = 0; i < var.appendages.size(); i++)
		{
			auto& item = var.appendages[i];
			switch (item.type)
			{
			case VariableAppendage::Type::OFFSET:
				ImGui::SetNextItemWidth(125.f);
				ImGui::InputScalar(I18n::FormatLabel("At##{}{}", std::format("at:{}:{}", i, (int)item.type), i, (int)item.type).c_str(), ImGuiDataType_S32, &item.offset, &step, &step_fast);
				ImGui::SameLine();
				ImGui::SetNextItemWidth(125.f);
				ImGui::InputScalar(I18n::FormatLabel("Size##{}{}", std::format("size:{}:{}", i, (int)item.type), i, (int)item.type).c_str(), ImGuiDataType_S32, &item.size, &step, &step_fast);
				break;
			case VariableAppendage::Type::PLAYER_ID:
				ImGui::SetNextItemWidth(125.f);
				ImGui::InputScalar(I18n::FormatLabel("Size##{}{}", std::format("size:{}:{}", i, (int)item.type), i, (int)item.type).c_str(), ImGuiDataType_S32, &item.size, &step, &step_fast);
				break;
			}
		}

		if (ImGui::Button(I18n::Label("Add Offset").c_str()))
			var.appendages.push_back({VariableAppendage::Type::OFFSET, 0LL, 0ULL});
		ImGui::SameLine();
		if (ImGui::Button(I18n::Label("Add Read Player Id").c_str()))
			var.appendages.push_back({VariableAppendage::Type::PLAYER_ID, 0LL, 0ULL});

		if (var.appendages.size() > 0)
		{
			ImGui::SameLine();
			if (ImGui::Button(I18n::Label("Remove Offset").c_str()))
			{
				var.appendages.pop_back();
			}
		}

		ImGui::SameLine();
		if (ImGui::Button(I18n::Label("Clear").c_str()))
		{
			var.base = 0;
			var.appendages.clear();
		}
	}
}
