#pragma once
#include<memory>
class UIComponent
{
protected:
	bool m_active{ false };
public:

	UIComponent() = default;
	~UIComponent() = default;
	virtual bool IsActive() = 0;
	virtual void Active() = 0;
	virtual void Unactive() = 0;

};
using UIComponentPointer = std::shared_ptr<UIComponent>;