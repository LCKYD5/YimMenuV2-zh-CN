#include "MenuKey.hpp"
#include "core/commands/HotkeySystem.hpp"

namespace YimMenu
{
	static bool IsBindableKey(int key)
	{
		if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z')
		    || (key >= VK_NUMPAD0 && key <= VK_DIVIDE) || (key >= VK_F1 && key <= VK_F24)
		    || (key >= VK_PRIOR && key <= VK_DOWN))
			return true;

		switch (key)
		{
		case VK_BACK:
		case VK_TAB:
		case VK_RETURN:
		case VK_PAUSE:
		case VK_CAPITAL:
		case VK_SPACE:
		case VK_SNAPSHOT:
		case VK_INSERT:
		case VK_DELETE:
		case VK_NUMLOCK:
		case VK_SCROLL:
		case VK_OEM_1:
		case VK_OEM_PLUS:
		case VK_OEM_COMMA:
		case VK_OEM_MINUS:
		case VK_OEM_PERIOD:
		case VK_OEM_2:
		case VK_OEM_3:
		case VK_OEM_4:
		case VK_OEM_5:
		case VK_OEM_6:
		case VK_OEM_7:
		case VK_OEM_8:
		case VK_OEM_102:
			return true;
		default:
			return false;
		}
	}

	// Num Lock off turns keypad digits into non-extended navigation keys.
	// Do not mistake keypad 0 for the dedicated Insert key, for example.
	static bool IsKeypadNavigationAlias(int key, LPARAM lparam)
	{
		return ((key >= VK_PRIOR && key <= VK_DOWN) || key == VK_INSERT || key == VK_DELETE)
		    && !(static_cast<ULONG_PTR>(lparam) & (1ULL << 24));
	}

	static int CurrentModifiers()
	{
		int modifiers = MenuKey::ModifierNone;
		if (GetKeyState(VK_CONTROL) & 0x8000)
			modifiers |= MenuKey::ModifierCtrl;
		if (GetKeyState(VK_SHIFT) & 0x8000)
			modifiers |= MenuKey::ModifierShift;
		if (GetKeyState(VK_MENU) & 0x8000)
			modifiers |= MenuKey::ModifierAlt;
		return modifiers;
	}

	static unsigned int PackBinding(int key, int modifiers)
	{
		return static_cast<unsigned int>(key) | (static_cast<unsigned int>(modifiers) << 8);
	}

	MenuKey::MenuKey() :
	    IStateSerializer("menu_key")
	{
	}

	void MenuKey::SetBinding(int key, int modifiers)
	{
		const auto binding = PackBinding(key, modifiers);
		if (m_Binding.exchange(binding) != binding)
			MarkStateDirty();
	}

	void MenuKey::CancelCaptureLocked()
	{
		m_BeingModified = false;
		m_CaptureKey = 0;
		m_CaptureModifiers = ModifierNone;
	}

	void MenuKey::ExpireCaptureLocked(Clock::time_point now)
	{
		if (m_BeingModified && (now - m_CaptureStarted >= std::chrono::seconds(10)
		    || now - m_LastDraw >= std::chrono::seconds(2)))
			CancelCaptureLocked();
	}

	bool MenuKey::IsBeingModified()
	{
		std::lock_guard lock(m_InputMutex);
		ExpireCaptureLocked(Clock::now());
		return m_BeingModified;
	}

	bool MenuKey::HandleMessage(UINT msg, WPARAM wparam, LPARAM lparam, bool menuOpen)
	{
		std::lock_guard lock(m_InputMutex);
		ExpireCaptureLocked(Clock::now());

		if (msg == WM_KILLFOCUS || (msg == WM_ACTIVATEAPP && !wparam))
		{
			CancelCaptureLocked();
			m_PendingToggleKey = 0;
			return false;
		}

		if (!menuOpen && m_BeingModified)
			CancelCaptureLocked();

		const bool down = msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN;
		const bool up = msg == WM_KEYUP || msg == WM_SYSKEYUP;
		if (!down && !up)
			return false;

		const int key = static_cast<int>(wparam);
		if (IsKeypadNavigationAlias(key, lparam))
			return false;

		// Ignore autorepeat; use the modifiers at initial key-down.
		if (down && (static_cast<ULONG_PTR>(lparam) & (1ULL << 30)))
			return false;

		if (m_BeingModified)
		{
			if (down && key == VK_ESCAPE)
				CancelCaptureLocked();
			else if (down && m_CaptureKey == 0 && IsBindableKey(key))
			{
				m_CaptureKey = key;
				m_CaptureModifiers = CurrentModifiers();
			}
			else if (up && m_CaptureKey == key)
			{
				SetBinding(m_CaptureKey, m_CaptureModifiers);
				CancelCaptureLocked();
			}
			// The captured release never opens or closes the menu.
			return false;
		}

		if (down)
		{
			const int modifiers = CurrentModifiers();
			const auto binding = PackBinding(key, modifiers);
			const bool backup = key == VK_OEM_5 && modifiers == ModifierCtrl;
			if (binding == m_Binding.load() || backup)
				m_PendingToggleKey = key;
		}
		else if (up && m_PendingToggleKey == key)
		{
			m_PendingToggleKey = 0;
			return true;
		}
		return false;
	}

	std::string MenuKey::GetLabel() const
	{
		const auto binding = m_Binding.load();
		const int modifiers = static_cast<int>(binding >> 8);
		std::string label;
		if (modifiers & ModifierCtrl)
			label += g_HotkeySystem.GetHotkeyLabel(VK_CONTROL) + " + ";
		if (modifiers & ModifierShift)
			label += g_HotkeySystem.GetHotkeyLabel(VK_SHIFT) + " + ";
		if (modifiers & ModifierAlt)
			label += g_HotkeySystem.GetHotkeyLabel(VK_MENU) + " + ";
		label += g_HotkeySystem.GetHotkeyLabel(static_cast<int>(binding & 0xff));
		return label;
	}

	void MenuKey::Draw()
	{
		{
			std::lock_guard lock(m_InputMutex);
			const auto now = Clock::now();
			ExpireCaptureLocked(now);
			m_LastDraw = now;
			m_DrawnThisFrame = true;
		}

		ImGui::PushID("menu_key");
		const bool capturing = IsBeingModified();
		if (ImGui::Button(I18n::Label("Menu Toggle Key").c_str()))
		{
			std::lock_guard lock(m_InputMutex);
			CancelCaptureLocked();
			m_PendingToggleKey = 0;
			m_BeingModified = true;
			m_CaptureStarted = Clock::now();
		}
		ImGui::SameLine();
		ImGui::TextUnformatted(GetLabel().c_str());
		ImGui::SameLine();
		if (ImGui::Button(I18n::Label("Reset menu key").c_str()))
		{
			std::lock_guard lock(m_InputMutex);
			CancelCaptureLocked();
			m_PendingToggleKey = 0;
			SetBinding(VK_INSERT, ModifierNone);
		}
		if (capturing)
		{
			ImGui::TextWrapped("%s", I18n::Text("Press a key combination (Esc to cancel)"));
			ImGui::SameLine();
			if (ImGui::Button(I18n::Label("Cancel key capture").c_str()))
			{
				std::lock_guard lock(m_InputMutex);
				CancelCaptureLocked();
			}
		}
		ImGui::Text("%s: %s", I18n::Text("Backup menu key"), "Ctrl + \\");
		ImGui::PopID();
		ImGui::Spacing();
	}

	void MenuKey::EndFrame()
	{
		std::lock_guard lock(m_InputMutex);
		if (!m_DrawnThisFrame)
			CancelCaptureLocked();
		m_DrawnThisFrame = false;
	}

	void MenuKey::SaveStateImpl(nlohmann::json& state)
	{
		const auto binding = m_Binding.load();
		state["key"] = binding & 0xff;
		state["modifiers"] = binding >> 8;
	}

	void MenuKey::LoadStateImpl(nlohmann::json& state)
	{
		int key = VK_INSERT;
		int modifiers = ModifierNone;
		const auto keyIt = state.find("key");
		const auto modIt = state.find("modifiers");
		if (keyIt != state.end() && keyIt->is_number_integer()
		    && *keyIt > 0 && *keyIt < VK_OEM_CLEAR
		    && modIt != state.end() && modIt->is_number_integer()
		    && *modIt >= 0 && *modIt <= (ModifierCtrl | ModifierShift | ModifierAlt)
		    && IsBindableKey(keyIt->get<int>()))
		{
			key = keyIt->get<int>();
			modifiers = modIt->get<int>();
		}
		m_Binding.store(PackBinding(key, modifiers));
	}
}
