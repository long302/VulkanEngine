#pragma once
#include"SystemManager.h"

class GameWorld
{
private:
    EntityManager& entity_man{ EntityManager::GetInstance() };
    std::size_t priority{0};
    GameWorld() = default;

public:
    ~GameWorld() = default;

    GameWorld(const GameWorld&) = delete;
    GameWorld& operator=(const GameWorld&) = delete;

    GameWorld(GameWorld&&) = delete;
    GameWorld& operator=(GameWorld&&) = delete;

    static GameWorld& GetInstance()
    {
        static GameWorld s_instance;
        return s_instance;
    }
    template<typename T>
    GameWorld& RegisterSystem(const std::size_t& priority)
    {
        SystemAssignment::AddNewAssignment(typeid(T),priority );
        return *this;
    }
    GameWorld& RegisterComponent();

    };