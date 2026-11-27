#pragma once
#include"Scence.h"
#include"VulkanSDLMethods.h"
#include"VulkanRenderer.h"
#include"SDLWindow.h"
#include"SDLImGui.h"
using ScencePointer = std::shared_ptr<Scence>;

class EngineCore
{
private:
    
    ScencePointer m_scence;
    float dt = 0.0f;

    //pfunc
    EngineCore& Load(const char* path);
    EngineCore() = default;
public:
    ~EngineCore() = default;
    EngineCore(const EngineCore&) = delete;
    EngineCore& operator=(const EngineCore&) = delete;

    EngineCore(EngineCore&&) = delete;
    EngineCore& operator=(EngineCore&&) = delete;

    static EngineCore& GetInstance()
    {
        static EngineCore s_instance;
        return s_instance;
    }
    //engine -> cung cap phuong thuc chay, auto garbage collect
    EngineCore& Run(const char* path);
};