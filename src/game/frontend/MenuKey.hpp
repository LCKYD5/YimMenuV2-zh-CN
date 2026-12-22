#pragma once
#include "core/settings/IStateSerializer.hpp"

namespace YimMenu
{
	class MenuKey : public IStateSerializer
	{
	public:
		enum Modifier : int
		{
			ModifierNone = 0,
			ModifierCtrl = 1 << 0,
			ModifierShift = 1 << 1,
			ModifierAlt = 1 << 2
		};

	private:
		std::atomic<int> m_Key{VK_INSERT};
		std::atomic<int> m_Modifiers{ModifierNone};
		std::atomic<bool> m_BeingModified{false};

	public:
		MenuKey();

		int GetKey() const;
		int GetModifiers() const;
		bool IsBeingModified() const;
		bool Matches(WPARAM key) const;
		std::string GetLabel() const;

		void Draw();

		void SaveStateImpl(nlohmann::json& state) override;
		void LoadStateImpl(nlohmann::json& state) override;
	};

	inline MenuKey g_MenuKey;
}
