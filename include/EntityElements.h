#pragma once
#include "ComponentBase.h"
#include "EShape.h"
#include "Platform.h"
#include "Assignment.h"


using ComponentPointer = std::shared_ptr<Component>;
using ComponentLocate = std::unordered_map<std::type_index, std::size_t>;
using ComponentVector = std::vector<ComponentPointer>;
struct ECollideState
{
	bool is_collided{ false };
	std::size_t typeid_object_collide{};
	Vec3 pos_object_collide{};
};
struct EControlState
{
	std::string state{ "None" };
};


//Object for game like player, enermy, ....
class ComponentPacket
{
private:
	ComponentLocate m_index;
	ComponentVector m_components;
public:
	template <typename T>
	requires std::derived_from<T,Component>
	void Add()
	{
		const std::type_index& type = typeid(T);
		if (m_index.find(type) == m_index.end())
		{
			m_components.emplace_back(new T);
			m_index[type] = m_components.size() - 1;
		}
	}
	template <typename T>
	requires std::derived_from<T, Component>
	ComponentPointer Get()
	{
		const std::type_index& type = typeid(T);
		if (m_index.find(type) != m_index.end())
		{
			return m_components[m_index[type]];
		}
		return nullptr;
	}
};