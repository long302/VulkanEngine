#pragma once
#include"System.h"
#include <algorithm>
using SystemPointer = std::shared_ptr<System>;
using SystemVec = std::vector<SystemPointer>;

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
	//priority need to diff 0 else return nullptr
	SystemPointer AddRawSystem(const std::string& name,const std::size_t& priority)
	{
		if (priority == 0) return nullptr;
		SystemPointer system { new System };
		system->SetName(name);
		system->SetID(SystemAssignment::Add(name,priority));
		auto it = std::find_if(m_systems.begin(), m_systems.end(), [&priority](SystemPointer system)
			{
				return priority < system->GetPriority();
			});
		m_systems.insert(it, system);
		return system;
	}
	template<typename T>
	requires std::derived_from<T, System>
	SystemPointer AddCustomSystem(const std::string& name,const std::size_t& priority)
	{
		if (priority == 0) return nullptr;
		SystemPointer system{ new T };
		system->SetName(name);
		system->SetID(SystemAssignment::Add(name, priority));
		auto it = std::find_if(m_systems.begin(), m_systems.end(), [&priority](SystemPointer system)
			{
				return priority < system->GetPriority();
			});
		m_systems.insert(it, system);
		return system;
	}
	SystemManager& UpdateSystems(float dt, Entity* entity_1, Entity* entity_2 = nullptr)
	{
		for (auto& system : m_systems)
		{
			system->Update(dt, entity_1,entity_2);
		}
		return *this;
	}

};