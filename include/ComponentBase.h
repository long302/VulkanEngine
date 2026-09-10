#pragma once
#include"Assignment.h"
class Component
{
public:
	Component() = default;
	~Component() = default;
	virtual void Update() = 0;
	virtual const std::string& GetType() { return ComponentAssignment::GetTypeOf(typeid(*this)); }
};
