#pragma once
#include"ComponentBase.h"
#include<iostream>
class C_Speaker : public Component
{
private:
public:
	C_Speaker() {};
	~C_Speaker() {};
	void Update() override
	{
		std::cout << " speak st\n";
	}

};
class C_Listener : public Component
{

public:

	C_Listener() = default;
	~C_Listener() = default;
	void Update() override
	{
		std::cout << " listen st\n";
	}
};