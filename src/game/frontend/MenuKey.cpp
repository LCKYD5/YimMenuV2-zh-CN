#include "MenuKey.hpp"
#include "core/commands/HotkeySystem.hpp"

#include <algorithm>

namespace YimMenu
{
	static bool IsBindableKey(int key)
	{
		if (key <= 0 || key >= VK_OEM_CLEAR)
			return false;

		switch (key)
		{
		case VK_LBUTTON:
		case VK_RBUTTON:
		case VK_MBUTTON:
		case VK_XBUTTON1:
		case VK_XBUTTON2:
		case VK_SHIFT:
		case VK_CONTROL:
		case VK_MENU:
		case VK_LWIN:
		case VK_RWIN:
		case VK_LSHIFT:
		case VK_RSHIFT:
		case VK_LCONTROL:
		case VK_RCONTROL:
		case VK_LMENU:
		case VK_RMENU:
			return false;
		default:
			return true;
		}
	}

	MenuKey::MenuKey() :
	    IStateSerializer("menu_key")
	{
	}

	int MenuKey::GetKey() const
	{
		return m_Key.load();
	}

	int MenuKey::GetModifiers() const
	{
		return m_Modifiers.load();
	}

	bool MenuKey::IsBeingModified() const
	{
		return m_BeingModified.load();
	}

	bool MenuKey::Matches(WPARAM key) const
	{
		if (key != static_cast<WPARAM>(m_Key.load()))
			return false;

		const int modifiers = m_Modifiers.load();
		if ((modifiers & ModifierCtrl) && !(GetKeyState(VK_CONTROL) & 0x8000))
			return false;
		if ((modifiers & ModifierShift) && !(GetKeyState(VK_SHIFT) & 0x8000))
			return false;
		if ((modifiers & ModifierAlt) && !(GetKeyState(VK_MENU) & 0x8000))
			return false;
		return true;
	}

	std::string MenuKey::GetLabel() const
	{
		const int modifiers = m_Modifiers.load();
		std::string label;
		if (modifiers & ModifierCtrl)
			label += g_HotkeySystem.GetHotkeyLabel(VK_CONTROL) + " + ";
		if (modifiers & ModifierShift)
			label += g_HotkeySystem.GetHotkeyLabel(VK_SHIFT) + " + ";
		if (modifiers & ModifierAlt)
			label += g_HotkeySystem.GetHotkeyLabel(VK_MENU) + " + ";
		label += g_HotkeySystem.GetHotkeyLabel(m_Key.load());
		return label;
	}

	void MenuKey::Draw()
	{
		ImGui::PushID("menu_key");
		ImGui::Button(I18n::Label("Menu Toggle Key").c_str());
		const bool active = ImGui::IsItemActive();
		m_BeingModified = active;

		if (active)
		{
			for (int key = 1; key < VK_OEM_CLEAR; ++key)
			{
				if (!IsBindableKey(key) || !(GetKeyState(key) & 0x8000))
					continue;

				int modifiers = ModifierNone;
				if (GetKeyState(VK_CONTROL) & 0x8000)
					modifiers |= ModifierCtrl;
				if (GetKeyState(VK_SHIFT) & 0x8000)
					modifiers |= ModifierShift;
				if (GetKeyState(VK_MENU) & 0x8000)
					modifiers |= ModifierAlt;

				if (m_Key.load() != key || m_Modifiers.load() != modifiers)
				{
					m_Key = key;
					m_Modifiers = modifiers;
					MarkStateDirty();
				}
				break;
			}
		}

		ImGui::SameLine(std::max(250.0f, ImGui::GetItemRectSize().x + 16.0f));
		ImGui::BeginGroup();
		if (active)
			ImGui::Text("%s", I18n::Text("Press any button..."));
		else
			ImGui::Text("%s", GetLabel().c_str());
		ImGui::EndGroup();

		ImGui::PopID();
		ImGui::Spacing();
	}

	void MenuKey::SaveStateImpl(nlohmann::json& state)
	{
		state["key"] = m_Key.load();
		state["modifiers"] = m_Modifiers.load();
	}

	void MenuKey::LoadStateImpl(nlohmann::json& state)
	{
		if (auto it = state.find("key"); it != state.end() && it->is_number_integer())
		{
			const int key = it->get<int>();
			if (IsBindableKey(key))
				m_Key = key;
		}

		if (auto it = state.find("modifiers"); it != state.end() && it->is_number_integer())
		{
			const int modifiers = it->get<int>();
			if ((modifiers & ~(ModifierCtrl | ModifierShift | ModifierAlt)) == 0)
				m_Modifiers = modifiers;
		}
	}
}
