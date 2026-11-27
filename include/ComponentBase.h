#pragma once
//base for component 
#include<memory>
class Component
{
protected:
	std::size_t m_id{};
	static inline std::size_t s_id{ 1 };
public:
	Component() { m_id = s_id++; }
	~Component() = default;
	virtual void Update() = 0;
	const std::size_t GetID() const { return m_id; }
};

