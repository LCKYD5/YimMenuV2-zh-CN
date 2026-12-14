#include "Category.hpp"

namespace YimMenu
{
	void Category::Draw()
	{
		for (auto& item : m_Items)
			DrawItem(item);
	}

	int Category::GetLength()
	{
		return static_cast<int>(std::max(ImGui::CalcTextSize(GetTitle()).x + 25.0f, 75.0f));
	}
}
