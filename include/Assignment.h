
#pragma once
#include<vector>
#include<typeindex>
#include<unordered_map>
#include<map>
#include<set>
#include<string>
#include<memory>
#include<iostream>
#include "Platform.h"
//Assign Component -> LoadData -> LoadWorld -> GameLoop

class SystemAssignment
{
private:
	static inline std::unordered_map< std::size_t, std::size_t > s_id_priority;
	static inline std::unordered_map< std::string, std::size_t > s_name_id;
	static inline std::vector<std::string> s_name;
	static inline std::size_t id_count{1};
public:
	//return name id
	static const std::size_t Add(const std::string& name, const std::size_t& priority)
	{
		if (s_name_id.find(name) == s_name_id.end())
		{
			s_name_id.emplace(name, id_count);
			s_id_priority.emplace(id_count, priority);
			s_name.push_back(name);
			id_count++;
			return id_count - 1;
		}
		else
		{
			return s_name_id[name];
		}
	}
	//return 0 if not exist
	static const std::size_t GetPriorityOf(const std::size_t& id)
	{
		return s_id_priority[id];
	
	}
	//return 0 if not exist
	static const std::size_t GetIDOf(const std::string& name)
	{
		return s_name_id[name];
	}
};
class ObjectTypeAssignment
{
private:
	static inline std::unordered_map< std::string, std::size_t > s_type_id;
	static inline std::vector< std::string > s_type;
	static inline std::size_t id_count{ 1 };
public:
	//return type id
	static const std::size_t Add(const std::string& type)
	{
		if (s_type_id.find(type) == s_type_id.end())
		{
			s_type_id[type] = id_count;
			s_type.push_back(type);
			id_count++;
			return id_count - 1;
		}
		else
		{
			return s_type_id[type];
		}
	
	}
	//return 0 if not exist
	static const std::size_t GetIDOf(const std::string& type)
	{
		return s_type_id[type];
	
	}
	static const std::vector< std::string >& GetTypeList() { return s_type; }

};

class ColliderAssignment
{
private:
	static inline std::set<std::pair<std::size_t,std::size_t>> s_pair;
public:
	static void Add(const std::string& type_1, const std::string& type_2)
	{
		std::size_t fi = ObjectTypeAssignment::GetIDOf(type_1);
		std::size_t se = ObjectTypeAssignment::GetIDOf(type_2);
		if (fi == 0 || se == 0)
		{
			std::cout << "Object Type: " << fi << " and " << se <<" havent assigned"<< std::endl;
			return;
		}

		if (s_pair.find(std::make_pair(fi, se)) == s_pair.end() && s_pair.find(std::make_pair(se, fi)) == s_pair.end())
		{
			s_pair.emplace(std::make_pair(fi, se));
		}
		
	}
	static const std::set<std::pair<std::size_t, std::size_t>>& GetPairSet() { return s_pair; }
};