#pragma once
#include"GameWorld.h"
class Engine
{
private:
    Engine() = default;

public:
    ~Engine() = default;

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    Engine(Engine&&) = delete;
    Engine& operator=(Engine&&) = delete;

    static Engine& GetInstance()
    {
        static Engine s_instance;
        return s_instance;
    }
    //UI editor
    Engine& Run();
    Engine& CreateNewProject();
    Engine& Build();
    Engine& End();
};