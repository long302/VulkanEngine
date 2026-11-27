#pragma once
#include"Entity.h"
#include "Platform.h"

using EntityPointer = std::shared_ptr<Entity>  ;
using EntityVector = std::vector<EntityPointer>;
using EntityIDMap = std::unordered_map<std::size_t,EntityPointer>;
using EntityTypeIDMap = std::unordered_map<std::size_t, EntityVector>;
//ID: ID of entity: ex: entity has ID is {(size_t)ID}
// TypeID: ID Type of entity : ex: entities has Type is {(String)ObjectTypeAssigment::getType(TypeID)}
//Manage Entity --Instance-- -> add(Raw or Custom entity), deleteById, update, 
class EntityManager
{
private:
	EntityIDMap m_entities_id;
	EntityTypeIDMap m_entities_type;
	EntityManager() {};
public:
	~EntityManager() {};

	EntityManager(EntityManager&&) = delete;
	EntityManager(const EntityManager&) = delete;
	void operator=(const EntityManager&) = delete;
	void operator=(EntityManager&&) = delete;
	static EntityManager& GetInstance()
	{
		static EntityManager s_instance;
		return s_instance;
	}
	//Had set all attrib
	EntityPointer AddRawEntity(const std::string& name, const std::string& type, const EPosition& pos, const EShape& shape)
	{
		ObjectTypeAssignment::Add(type);

		std::shared_ptr<Entity> entity{ new Entity };
		entity->SetName(name);
		entity->SetType(type);
		entity->SetPosition(pos);
		entity->SetShape(shape);
		m_entities_id[entity->GetID()] = entity;
		m_entities_type[entity->GetTypeId()].push_back(entity) ;
		return entity;
	}

	EntityPointer GetEntityByID(const std::size_t& id)
	{
		if (m_entities_id.find(id) == m_entities_id.end())
		{
			DEBUG_BREAK();	
			return nullptr;
		}
		else return m_entities_id[id];
	}
	EntityIDMap& GetEntitiesIDMap() { return m_entities_id; }
	std::vector<EntityPointer>& GetEntitiesByTypeID(std::size_t id)
	{
		return m_entities_type[id];
	}
	EntityTypeIDMap& GetEntitiesTypeIDMap() { return m_entities_type; }
	//Delete all entities has state == "RM"
	EntityManager& DeleteRMEntity()
	{
		for (auto& pair : m_entities_type)
		{
			EntityVector& entities = pair.second;
			for (std::size_t i = 0; i < entities.size(); i++)
			{
				if (entities[i]->GetControlState().state == "RM")
				{
					m_entities_id.erase(entities[i]->GetID());
					std::cout << "Entity has ID: " << entities[i]->GetID() << " had been deleted\n";
					entities.erase(entities.begin() + i);
					i--;
				}
			}
		}
		return *this;
	}
};