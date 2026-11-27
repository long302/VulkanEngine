#pragma once
#include"MyWindow.h"
#include"MyCamera.h"
#include"WindowMethods.h"
#include"SyncData.h"
#include<memory>
#include<iostream>
enum class RendererType
{
	NONE,
	SDL,
	Vulkan
};

class MyRenderer
{
protected:
	CameraPointer m_camera = nullptr;
	WindowPointer m_window = nullptr;
	WindowMethodsPointer m_methods = nullptr;

	void* m_renderer = nullptr;
	RendererType m_type = RendererType::NONE;


	const std::string  MODEL_PATH = "assets/models/viking_room.obj";
	const std::string  TEXTURE_PATH = "assets/textures/viking_room.png";
	virtual void SetType() = 0;
public:
	//Set first, use second
	void SetCamera(CameraPointer camera)
	{
		m_camera = camera;
	}
	RendererType GetType() { return m_type; }
	virtual bool Init(WindowPointer window, WindowMethodsPointer methods, CameraPointer camera, RendererType type) = 0;
	virtual void DrawFrame() = 0;
	virtual void WaitForGPU() = 0;
	template<typename T>
	T* GetRenderer()
	{
		return static_cast<T*>(m_renderer);
	}
};
using RendererPointer = std::shared_ptr<MyRenderer>;
