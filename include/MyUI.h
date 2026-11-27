#pragma once
#include"MyWindow.h"
#include"MyRenderer.h"

class MyUI
{
protected:
	WindowPointer m_window{ nullptr };
	RendererPointer m_renderer{ nullptr };
public:
	virtual bool Init(WindowPointer window, RendererPointer renderer) = 0;
	virtual void Run() = 0;
	virtual void End() = 0;

};
using UIPointer = std::shared_ptr<MyUI>;