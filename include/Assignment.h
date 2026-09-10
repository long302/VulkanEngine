#pragma once
#include<vector>
#include<typeindex>
#include<unordered_map>
#include<map>
#include<string>
#include<memory>
#include<iostream>
//Assign Component -> LoadData -> LoadWorld -> GameLoop
class ComponentAssignment
{
private:
	static std::unordered_map< std::type_index, std::string > s_component_type;
public:
	static void AddNewAssignment(const std::type_index& type_index, const std::string& type)
	{
		if (s_component_type.find(type_index) == s_component_type.end())
			s_component_type[type_index] = type;
		else
		{
			std::cout << type_index.name() << " had assigned " << std::endl;
			__debugbreak();
		}
	}
	static const std::string& GetTypeOf(const std::type_index& type_index)
	{
		if (s_component_type.find(type_index) != s_component_type.end()) return s_component_type[type_index];
		else
		{
			std::cout << type_index.name() << " havent assigned yet " << std::endl;
			__debugbreak();
			return "None";
		}
	}
};
class SystemAssignment
{
private:
	static std::unordered_map< std::size_t, std::size_t > s_system_priority;
public:
	static void AddNewAssignment(const std::size_t& id, const std::size_t& priority)
	{
		if (s_system_priority.find(id) == s_system_priority.end())
			s_system_priority[id] = priority;
		else
		{
			std::cout << "SystemID: "<<id << " had assigned " << std::endl;
			__debugbreak();
		}
	}
	static const std::size_t& GetPriorityOf(const std::size_t& id)
	{
		if (s_system_priority.find(id) != s_system_priority.end()) return s_system_priority[id];
		else
		{
			std::cout << "SystemID: " << id << " havent assigned yet " << std::endl;
			__debugbreak();
			return 0;
		}
	}
};