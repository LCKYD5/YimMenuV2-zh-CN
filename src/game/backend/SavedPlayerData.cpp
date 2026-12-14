#include "SavedPlayerData.hpp"

namespace YimMenu
{
	std::string_view YimMenu::FetchedPlayerData::GameStateToString(GameState state)
	{
		if (state == GameState::INVALID)
			return I18n::Text("Invalid");

		if (state < GameState::INVALID || state >= GameState::MAX)
			return I18n::Text("Hidden by Modder");

		static constexpr std::array game_states =
		    {
		        "Invite Only",
		        "Friends Only",
		        "Closed Crew",
		        "Crew",
		        "Job",
		        "Public",
		    };

		return I18n::Text(game_states[static_cast<int>(state)]);
	}

	std::string_view FetchedPlayerData::MissionTypeToString(MissionType type)
	{
		switch (type)
		{
		case MissionType::NONE: return I18n::Text("None");
		case MissionType::MISSION: return I18n::Text("Mission");
		case MissionType::DEATHMATCH: return I18n::Text("Deathmatch");
		case MissionType::RACE: return I18n::Text("Race");
		case MissionType::SURVIVAL: return I18n::Text("Survival");
		case MissionType::GANG_ATTACK: return I18n::Text("Gang Attack");
		case MissionType::GOLF: return I18n::Text("Golf");
		case MissionType::TENNIS: return I18n::Text("Tennis");
		case MissionType::SHOOTING_RANGE: return I18n::Text("Shooting Range");
		}

		return I18n::Text("Unknown");
	}
}