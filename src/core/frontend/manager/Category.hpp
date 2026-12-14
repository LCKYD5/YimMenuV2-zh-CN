#pragma once
#include "core/localization/Language.hpp"
#include "UIItem.hpp"

namespace YimMenu
{
	class Category
	{
	public:
		constexpr Category(std::string_view name) :
		    m_Name(name)
		{
		}

		explicit Category(I18n::Title title) :
		    m_TitleKey(std::move(title.key)),
		    m_Name(std::move(title.source))
		{
		}

		const char* GetTitle() const
		{
			return I18n::TitleText(m_Name.c_str(), m_TitleKey);
		}

		void AddItem(std::shared_ptr<UIItem>&& item)
		{
			m_Items.push_back(std::move(item));
		}

		void PrependItem(std::shared_ptr<UIItem>&& item)
		{
			m_Items.insert(m_Items.begin(), std::move(item));
		}

		void RemoveItem(const std::shared_ptr<UIItem>& item)
		{
			std::erase(m_Items, item);
		}

		const std::vector<std::shared_ptr<UIItem>>& GetItems() const
		{
			return m_Items;
		}

		void Draw();
		int GetLength();

	private:
		std::string m_TitleKey;
		std::vector<std::shared_ptr<UIItem>> m_Items;


	public:
		std::string m_Name;
	};
}