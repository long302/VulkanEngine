#pragma once
#include"Entity.h"
using EntityPointer = std::shared_ptr<Entity>  ;
using EntityIDMap = std::unordered_map<std::size_t, std::shared_ptr<Entity>>;

class EntityManager
{
private:
	EntityIDMap m_entities_id;
	EntityManager() {};
public:
	~EntityManager() {};

	EntityManager(EntityManager&&) = delete;
	EntityManager(const EntityManager&) = delete;
	void operator=(const EntityManager&) = delete;
	void operator=( EntityManager&&) = delete;
	static EntityManager& GetInstance()
	{
		static EntityManager s_instance;
		return s_instance;
	}
	EntityPointer AddRawEntity(const std::string& name)
	{
		std::shared_ptr<Entity> entity{ new Entity };
		m_entities_id[entity->GetID()] = entity;
		return entity;
	}

	EntityPointer GetEntityByID(const std::size_t& id)
	{
		if (m_entities_id.find(id) == m_entities_id.end())
		{
			__debugbreak();
			return nullptr;
		}
		else return m_entities_id[id];
	}
	EntityIDMap& GetEntitiesIDMap() { return m_entities_id; }
	EntityManager& DeleteEntityByID(const std::size_t& id)
	{

		m_entities_id.erase(id);
		return *this;
	}

	
};