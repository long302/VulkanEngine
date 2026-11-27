#pragma once
class WindowMethods
{
protected:
	uint32_t type = 0;
public:
	virtual void CreateSurface(void* a, void* b, void* c, void* d) = 0;
	virtual const char* const* GetInstanceExtensions(uint32_t* a) = 0;
	virtual bool LoadAllLibrary(const char* path) = 0;
	uint32_t GetType() { return type; }
};
using WindowMethodsPointer = std::shared_ptr<WindowMethods>;