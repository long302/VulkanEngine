#pragma once
#include"SystemManager.h"
#include"MyRenderer.h"
#include<atomic>
#include<thread>
#include<SDL3/SDL.h>//just for event, need to abstract
class EngineCore;
//

class Scence
{
private:
    WindowPointer m_window = nullptr;
    RendererPointer m_renderer = nullptr;
    EntityManager& entity_man{ EntityManager::GetInstance() };
    SystemManager& system_man{ SystemManager::GetInstance() };
    std::string m_name{};
    SDL_Event m_event{};
    CameraPointer m_camera{};
   
    //option
    std::atomic<bool> o_collide_detect{false};
    std::atomic<bool> o_system{ false };
    std::atomic<bool> o_render{ false };
    std::atomic<bool> o_pause{ false };

    bool LoadEntity();
    bool LoadSystem();
    bool LoadCollidePair();
    Scence() = default;
    Scence& SetCamera(CameraPointer camera) { m_camera = camera; return *this; }
    Scence& SetRenderer(RendererPointer renderer) { m_renderer = renderer; return *this; }
    Scence& SetWindow(WindowPointer window) { m_window = window; return *this; }
    Scence& SetName(const std::string& name) { m_name = name; return *this; }
public:
    ~Scence() = default;

    CameraPointer GetCamera() { return m_camera; }
    RendererType GetRendererType() { return m_renderer->GetType(); }
    WindowPointer GetWindow() { return m_window; }
    const std::string& GetName() { return m_name; }
    Scence& Init(const std::string& name,WindowPointer window, RendererPointer renderer, CameraPointer camera);
    Scence& Start();
    Scence& DetectCollision();
    Scence& UpdateSystem(float dt);
    Scence& UpdateEvent();
    Scence& Pause();
    Scence& UpdateRenderer();
    Scence& End();
    
    friend EngineCore;
};