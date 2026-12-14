#include "Items.hpp"

namespace YimMenu
{
	CollapsingHeaderItem::CollapsingHeaderItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void CollapsingHeaderItem::Draw()
	{
		if (ImGui::CollapsingHeader(I18n::Label(m_Name.c_str()).c_str()))
		{
			for (auto& item : m_Items)
			{
				if (item && item->CanDraw())
					DrawItem(item);
			}
		}
	}
}
