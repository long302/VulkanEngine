#pragma once
#include"System.h"
#include"TestComponent.h"
class SS_Speaker: public SubSystem
{
public:
	SS_Speaker() {};
	void Update( float dt, Entity* entity_1, Entity* entity_2 = nullptr) override
	{
		auto speaker_ptr = entity_1->GetComponent<C_Speaker>();
		if (speaker_ptr)
		{
			std::cout << entity_1->GetName()<<": ";
			speaker_ptr->Update();
		}
	}
};
class SS_Listener: public SubSystem
{
public:
	SS_Listener() {};
	void Update(float dt, Entity* entity_1, Entity* entity_2 = nullptr) override
	{
		auto listener_ptr = entity_1->GetComponent<C_Listener>();
		if (listener_ptr)
		{
			std::cout << entity_1->GetName()<<": ";
			listener_ptr->Update();
		}
	}
};