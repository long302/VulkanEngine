#pragma once
#include"ComponentBase.h"
class EntityManager;
class Entity
{
protected:
	static inline std::size_t s_id{ 0 };
	std::size_t m_id{};
	std::string m_name{ "None" };
	std::string m_state{ "None" };
	std::unordered_map< std::string, std::shared_ptr<Component>> m_components;
	Entity() { m_id = s_id++; }
public:
	
	~Entity() {};
	Entity& SetName(const std::string& name) { m_name = name; return *this; }
	Entity& SetState(const std::string& state) { m_state = state; return *this; }
	const std::size_t& GetID() { return m_id; }
	const std::string& GetName() { return m_name; }
	const std::string& GetState() { return m_state; }
	template <typename T>
	bool Has()
	{
		if (m_components.find(ComponentAssignment::GetTypeOf(typeid(T))) != m_components.end()
			&& typeid(*m_components[ComponentAssignment::GetTypeOf(typeid(T))]) == typeid(T)) return true;
		else return false;
	}

	template <typename T>
	Entity& AddComponent()
	{
		if (m_components.find(ComponentAssignment::GetTypeOf(typeid(T))) != m_components.end())
		{
			std::cout << m_name << " had " << ComponentAssignment::GetTypeOf(typeid(T)) << " " << std::endl;
			__debugbreak();
			return *this;
		}
		
		m_components[ComponentAssignment::GetTypeOf(typeid(T))] = std::shared_ptr<Component>(new T);
		return *this;
	}
	friend EntityManager;
};