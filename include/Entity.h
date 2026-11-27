#pragma once

#include "EntityElements.h"
class EntityManager;

class Entity
{
protected:
	static inline std::size_t s_id{ 1 };
	std::size_t m_id{};
	std::size_t m_typeid{ 0 };

	std::string m_name{ "None" };
	std::string m_type{ "None" };

	EControlState m_state{};
	ECollideState m_collide_state{};

	EPosition m_pos{};
	EShape m_shape{};

	ComponentPacket m_component_packet;
	Entity() { m_id = s_id++; }
	Entity& SetName(const std::string& name) { m_name = name; return *this; }
	Entity& SetType(const std::string& type) { m_type = type; m_typeid = ObjectTypeAssignment::GetIDOf(type); return *this; }
	Entity& SetPosition(const EPosition& pos) { m_pos = pos; return *this; }
	Entity& SetShape(const EShape& shape) { m_shape = shape; return *this; }
public:	
	~Entity() {};
	

	const std::size_t& GetID() { return m_id; }
	const std::string& GetName() { return m_name; }
	const std::size_t& GetTypeId() { return m_typeid; }
	EControlState& GetControlState() { return m_state; }
	ECollideState& GetCollideState() { return m_collide_state; }
	const EPosition& GetEPosition() { return m_pos; }
	const EShape& GetEShape() { return m_shape; }

	template <typename T>
	requires std::derived_from<T, Component>
	Entity& AddComponent()
	{	
		m_component_packet.Add<T>();
		return *this;
	}
	template <typename T>
	requires std::derived_from<T, Component>
	std::shared_ptr<T> GetComponent()
	{
		return std::dynamic_pointer_cast<T>(m_component_packet.Get<T>());
	}
	friend EntityManager;
};