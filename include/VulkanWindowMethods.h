#pragma once

#include<vulkan/vulkan.h>
#include<vulkan/vulkan.hpp>
#include"WindowMethods.h"
class VulkanWindowMethods: public WindowMethods
{
public:

	virtual void CreateSurface(void* a, void* b, void* c, void* d) = 0;
	virtual const char* const* GetInstanceExtensions(uint32_t* a) = 0;
	virtual bool LoadAllLibrary(const char* path) = 0;

};
