#include "EngineCore.h"
//just a temp function
EngineCore& EngineCore::Load(const char* path)
{
    //option designed
    WindowPointer window = WindowPointer(new SDLWindow);
    if (!window->Init())
        std::cout << "Init window fail\n";
    else  std::cout << "Init window success\n";

    window->CreateMyWindow(path,1500, 750,SDL_WINDOW_VULKAN|SDL_WINDOW_RESIZABLE);
    if (!window->GetWindow<SDL_Window>())
        std::cout << "Create window fail\n";
    else  std::cout << "Create window success\n";
    
    CameraPointer camera = CameraPointer(new MyCamera);
    camera->SetForward({ 0,1,0 }).SetFOV(45.0f).SetPosition({ 0,0,0 }).SetResolution(1500, 750).SetSensitivity(0.1f).SetUpAxis({ 0,0,1 });

    RendererPointer renderer = RendererPointer(new VulkanRenderer);
    renderer->SetCamera(camera);
    WindowMethodsPointer methods = WindowMethodsPointer(new VulkanSDLMethods);
    if (!renderer->Init(window, methods,camera, RendererType::Vulkan))
        std::cout << "Init renderer fail\n";
    else std::cout << "Init renderer success\n";
   
    m_scence = ScencePointer(new Scence);
    m_scence->Init(path, window, renderer, camera);
    return *this;
}

EngineCore& EngineCore::Run(const char* path)
{
    Load(path);
    m_scence->Start();
    std::jthread collideDetectThread{ [&]()
      {
          m_scence->DetectCollision();
      }
    };
    std::jthread updateSystemThread{ [&]() 
        {
            m_scence->UpdateSystem(dt); 
        } 
    };
  
    std::jthread renderThread{ [&]() 
        {
            m_scence->UpdateRenderer();
        } 
    };
    //Update event need to be in main thread//
    m_scence->UpdateEvent();

    collideDetectThread.join();
    updateSystemThread.join();
    renderThread.join();

    m_scence->End();
    SDL_Quit();
    return *this;

};


