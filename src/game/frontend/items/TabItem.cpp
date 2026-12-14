#include "Items.hpp"

namespace YimMenu
{
	TabItem::TabItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void TabItem::Draw()
	{
		if (ImGui::BeginTabItem(I18n::Label(m_Name.c_str()).c_str()))
		{
			for (auto& item : m_Items)
			{
				if (item && item->CanDraw())
					DrawItem(item);
			}
			ImGui::EndTabItem();
		}
	}
}
