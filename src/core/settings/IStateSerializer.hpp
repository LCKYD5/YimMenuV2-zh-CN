#pragma once

namespace YimMenu
{
	class IStateSerializer
	{
		std::string m_SerComponentName;
		std::atomic<bool> m_IsDirty;

	public:
		IStateSerializer(const std::string& name);
		virtual void SaveStateImpl(nlohmann::json& state) = 0;
		virtual void LoadStateImpl(nlohmann::json& state) = 0;

		inline void SaveState(nlohmann::json& state)
		{
			// Clear before taking the snapshot so a concurrent edit stays dirty.
			m_IsDirty.store(false);
			try
			{
				SaveStateImpl(state);
			}
			catch (...)
			{
				m_IsDirty.store(true);
				throw;
			}
		}

		inline void LoadState(nlohmann::json& state)
		{
			m_IsDirty.store(false);
			LoadStateImpl(state);
		}

		inline bool IsStateDirty()
		{
			return m_IsDirty.load();
		}

		inline void MarkStateDirty()
		{
			m_IsDirty.store(true);
		}

		inline const std::string& GetSerializerComponentName()
		{
			return m_SerComponentName;
		}
	};
}