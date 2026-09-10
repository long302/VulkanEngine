#pragma once
#include"VulkanInstance.h"
class VulkanWindow
{
private:
	SDL_Window* window{ nullptr };
public:
	VulkanWindow() {};
	~VulkanWindow() {};
	void CreateWindow(const char* title, int width, int height)
	{
		window = SDL_CreateWindow(title, width, height, SDL_WINDOW_VULKAN|SDL_WINDOW_RESIZABLE);
	}
	SDL_Window* GetWindow() const
	{
		return window;
	}
	void Cleanup()
	{
		SDL_DestroyWindow(window);
	}
};
class MyApplication
{
private:
	VulkanWindow window;
	VulkanInstance vulkan_instance;

public:
	MyApplication() {};
	~MyApplication() {};
	void InitWindow()
	{
		SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
		MIX_Init();
		TTF_Init();
		window.CreateWindow("Test Window", WIDTH, HEIGHT);
	}
	void InitVulkan()
	{
		vulkan_instance.CreateInstance();
		vulkan_instance.CreateSurface(window.GetWindow());
		vulkan_instance.PickPhysicalDevice();
		vulkan_instance.CreateLogicalDevice();
		vulkan_instance.CreateSwapChain();
		vulkan_instance.CreateImageViews();
		vulkan_instance.CreateDescriptorSetLayout();
		vulkan_instance.CreateGraphicsPipeline();
		vulkan_instance.CreateCommandPool();
		vulkan_instance.CreateVertexBuffer();
		vulkan_instance.CreateIndexBuffer();
		vulkan_instance.CreateUniformBuffers();
		vulkan_instance.CreateDescriptorPool();
		vulkan_instance.CreateDescriptorSets();
		vulkan_instance.CreateCommandBuffer();
		vulkan_instance.CreateSyncObjects();
		
	}
	void MainLoop()
	{
		bool running = true;
		SDL_Event event;
		while (running)
		{
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_EVENT_QUIT)
				{
					running = false;
				}
			}
			vulkan_instance.DrawFrame();

		}
		vulkan_instance.WaitForGPU();
		
	}
	void Cleanup() 
	{
		window.Cleanup();
		SDL_Quit();
	}
	void Run() 
	{
		InitWindow();
		InitVulkan();
		MainLoop();
		Cleanup();
	}
};