#pragma once
#include"System.h"

using SystemPointer = std::shared_ptr<System>;
using SystemVec = std::vector< SystemPointer>;
class SystemManager
{
private:
	SystemVec m_systems;
	SystemManager() {}
public:
	~SystemManager() {}
	SystemManager(SystemManager&&) = delete;
	SystemManager(const SystemManager&) = delete;
	void operator=(const SystemManager&) = delete;
	void operator=( SystemManager&&) = delete;
	static SystemManager& GetInstance()
	{
		static SystemManager s_instance;
		return s_instance;
	}
	
	SystemPointer AddRawSystem(const std::size_t& priority)
	{
		SystemPointer system { new System };
		SystemAssignment::AddNewAssignment(system->GetID(),priority);
		auto it = std::find_if(m_systems.begin(), m_systems.end(), [&priority](SystemPointer system)
			{
				return priority < system->GetPriority();
			});
		m_systems.insert(it, system);
		return system;
	}

	SystemPointer& AddCustomSystem(const std::size_t& priority)
	{

	}
	SystemManager& UpdateSystems(EntityManager& entity_man)
	{
		for (auto& system : m_systems)
		{
			for (auto& [id, entity] : entity_man.GetEntitiesIDMap())
			{
				system->Update(entity);
			}
		}
		return *this;
	}

};