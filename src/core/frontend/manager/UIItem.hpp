#pragma once
#include "core/util/Joaat.hpp"
#include <imgui.h>
#include <memory>

namespace YimMenu
{
	// Preferably, all items should be saved in a global instance to make UI elements searchable
	class UIItem
	{
	public:
		virtual void Draw() = 0;
		virtual bool CanDraw()
		{
			return true;
		}
	};

	// Scope IDs by the live instance. Never persist a pointer as a configuration ID.
	class ScopedWidgetID
	{
	public:
		explicit ScopedWidgetID(const void* instance) { ImGui::PushID(instance); }
		explicit ScopedWidgetID(int value) { ImGui::PushID(value); }
		ScopedWidgetID(const ScopedWidgetID&) = delete;
		ScopedWidgetID& operator=(const ScopedWidgetID&) = delete;
		~ScopedWidgetID() { ImGui::PopID(); }
	};

	// Callers retain their CanDraw/layout rules. Identical keys repeated in one
	// scope still conflict by design. Keep ImGui diagnostics enabled and give
	// a genuinely repeated widget a distinct, stable instance suffix.
	inline void DrawItem(const std::shared_ptr<UIItem>& item)
	{
		if (!item)
			return;

		const ScopedWidgetID scope(item.get());
		item->Draw();
	}
}
