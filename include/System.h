#pragma once
#include"EntityManager.h"

class SystemManager;
class System;
class SubSystem
{
protected:
	bool o_active{ true };
	void Active() { o_active = true; }
	void UnActive() { o_active = false; }
	SubSystem() {}
public:
	~SubSystem() {}

	virtual void Update(float dt, Entity* entity_1, Entity* entity_2 = nullptr) = 0;
	friend System;
};

using SubSystemPointer = std::shared_ptr<SubSystem>;
using SubSystemVec = std::vector<SubSystemPointer>;
class System
{
protected:
	std::string m_name{ "None" };
	SubSystemVec m_subsystems;

	std::size_t m_id{};
	bool o_active{ true };
	System() { }
	void SetName(const std::string& name) { m_name = name; }
	void SetID(std::size_t id) { m_id = id; }

	
public:
	~System() = default;
	std::size_t GetID() const { return m_id; }
	const std::string& GetName() { return m_name; }
	std::size_t GetID() { return m_id; }
	const std::size_t GetPriority() { return SystemAssignment::GetPriorityOf(this->m_id); }
	template<typename T>
	requires std::derived_from<T, SubSystem>
	System& AddSubSystem()
	{
		m_subsystems.emplace_back(new T);
		return *this;
	}
	virtual void Update( float dt, Entity* entity_1, Entity* entity_2 = nullptr)
	{
		if(o_active)
		{
			for (auto& ss : m_subsystems)
			{
				ss->Update(dt, entity_1, entity_2);
			}

		}
	}
	
	friend SystemManager;
};