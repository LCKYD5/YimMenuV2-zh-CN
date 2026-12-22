#pragma once
#include "core/settings/IStateSerializer.hpp"
#include <mutex>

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
		using Clock = std::chrono::steady_clock;
		// Publish key and modifiers together, including during serialization.
		std::atomic<unsigned int> m_Binding{VK_INSERT};
		std::mutex m_InputMutex;
		bool m_BeingModified = false;
		bool m_DrawnThisFrame = false;
		Clock::time_point m_CaptureStarted{};
		Clock::time_point m_LastDraw{};
		int m_CaptureKey = 0;
		int m_CaptureModifiers = ModifierNone;
		int m_PendingToggleKey = 0;

		void CancelCaptureLocked();
		void ExpireCaptureLocked(Clock::time_point now);
		void SetBinding(int key, int modifiers);

	public:
		MenuKey();
		bool IsBeingModified();
		bool HandleMessage(UINT msg, WPARAM wparam, LPARAM lparam, bool menuOpen);
		std::string GetLabel() const;
		void Draw();
		void EndFrame();

		void SaveStateImpl(nlohmann::json& state) override;
		void LoadStateImpl(nlohmann::json& state) override;
	};

	inline MenuKey g_MenuKey;
}
