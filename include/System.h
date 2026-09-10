#pragma once
#include"EntityManager.h"
class SystemManager;
class System;
class SubSystem
{
protected:
	SubSystem() {}
public:
	~SubSystem() {}
	virtual void Update(EntityPointer entity) = 0;
	friend System;
};
using SubSystemPointer = std::shared_ptr<SubSystem>;
using SubSystemMap = std::unordered_map<std::type_index, SubSystemPointer>;
class System
{
protected:
	static inline std::size_t s_id{0};
	SubSystemMap m_subsystems;
	std::size_t m_id;
	System() { m_id = s_id++; }
public:
	~System() = default;
	std::size_t GetID() const { return m_id; }
	template<typename T>
	System& AddSubSystem()
	{
		m_subsystems[typeid(T)] = SubSystemPointer(new T);
		return *this;
	}
	virtual void Update(EntityPointer entity)
	{
		for (auto& [type_index, sub_system] : m_subsystems)
		{
			sub_system->Update(entity);
		}
	}
	std::size_t GetPriority() { return SystemAssignment::GetPriorityOf(this->m_id); }
	friend SystemManager;
};