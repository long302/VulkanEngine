#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#include"SDLImGui.h"
#include"VulkanRenderer.h"
#include"EngineCore.h"
#include<SDL3/SDL_vulkan.h>
#define SDL_INCLUDE_VULKAN

int main()
{
	EngineCore& engine{ EngineCore::GetInstance() };
	engine.Run("Test");

	return 0;
}