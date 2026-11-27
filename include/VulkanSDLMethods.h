#pragma once
#include<SDL3/SDL.h>
#include<SDL3/SDL_vulkan.h>
#include<SDL3_image/SDL_image.h>// how 

#include<vulkan/vulkan.h>
#include<vulkan/vulkan.hpp>
#include"WindowMethods.h"
 class VulkanSDLMethods: public WindowMethods
{
public:

	void CreateSurface(void* window, void* instance, void* allocator, void* surface) override
	{
		SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(window),*static_cast<VkInstance*>(instance),nullptr,static_cast<VkSurfaceKHR*>(surface));
	}
	const char* const* GetInstanceExtensions(Uint32* extensionCount/*ref value, it ll be overloaded*/) override
	{
		return SDL_Vulkan_GetInstanceExtensions(extensionCount);
	}
	bool LoadAllLibrary(const char* path) override
	{
		
		return SDL_Vulkan_LoadLibrary(nullptr);
	}
};
