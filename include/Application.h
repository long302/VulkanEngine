#pragma once
#include"VulkanInstance.h"
class MyApplication
{
private:
	WindowPointer window;
	VulkanInstance vulkan_instance;

public:
	MyApplication() {};
	~MyApplication() {};
	void InitWindow()
	{
		SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
		window->CreateMyWindow("name",WIDTH, HEIGHT, SDL_WINDOW_VULKAN|SDL_WINDOW_RESIZABLE);
		
	}
	void InitVulkan()
	{
		vulkan_instance.CreateInstance();
		vulkan_instance.CreateSurface(window);
		vulkan_instance.PickPhysicalDevice();
		vulkan_instance.CreateLogicalDevice();
		vulkan_instance.CreateSwapChain();
		vulkan_instance.CreateImageViews();
		vulkan_instance.CreateTextureSampler();
		vulkan_instance.CreateDescriptorSetLayout();
		vulkan_instance.CreateColorResources();
		vulkan_instance.CreateDepthResources();
		vulkan_instance.CreateGraphicsPipeline();
		vulkan_instance.CreateCommandPool();
		vulkan_instance.CreateTextureImage();
		vulkan_instance.CreateTextureImageView();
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