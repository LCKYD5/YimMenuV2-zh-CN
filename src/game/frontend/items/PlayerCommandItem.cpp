#include "Items.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"

namespace YimMenu
{
	PlayerCommandItem::PlayerCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<PlayerCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void PlayerCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", I18n::Text("Unknown!"));
			return;
		}

		const ScopedWidgetID playerScope(Players::GetSelected().GetId());
		if (ImGui::Button(I18n::Label((m_LabelOverride ? *m_LabelOverride : m_Command->GetLabel()).c_str(), "cmd:" + m_Command->GetName()).c_str()))
		{
			FiberPool::Push([this] {
				if (Players::GetSelected().IsValid())
					m_Command->Call(Players::GetSelected());
			});
		}

		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", I18n::Text(m_Command->GetDescription().c_str()));
		}
	}
}