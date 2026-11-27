#include "Scence.h"
#include "Timer.h"
#include "Platform.h"
#include"TestComponent.h"
#include"TestSubSystem.h"
bool Scence::LoadEntity()
{		
	//load by file.elyn
	//1. Attrib -- pos, shape, model,...
	//2. Component -- 
	EPosition pos;
	pos.SetPosition({ 0,0,0 });
	
	auto entity = entity_man.AddRawEntity("P1","Player",pos, EShape::Capsule(1.0f, 1.0f));
	entity->AddComponent<C_Speaker>();

	pos.SetPosition({ 1,0,0 });
	entity = entity_man.AddRawEntity("P2", "Player", pos, EShape::Capsule(1.0f, 1.0f));
	entity->AddComponent<C_Listener>();

	pos.SetPosition({ 0,1,0 });
	entity = entity_man.AddRawEntity("P3", "Enermy", pos, EShape::Capsule(1.0f, 1.0f));
	entity->AddComponent<C_Listener>();
	return true;
}

bool Scence::LoadSystem()
{
	//load by file.slyn
	//1. System
	//2. SubSystem
	auto system = system_man.AddRawSystem("speak",1);
	system->AddSubSystem<SS_Speaker>();
	system = system_man.AddRawSystem("listen", 2);
	system->AddSubSystem<SS_Listener>();
	return true;
}

bool Scence::LoadCollidePair()
{
	ColliderAssignment::Add("Player", "Enermy");
	
	return true;
}

Scence& Scence::Init(const std::string& name, WindowPointer window, RendererPointer renderer, CameraPointer camera)
{
	SetName(name).SetWindow(window).SetRenderer(renderer).SetCamera(camera);
	return *this;
}

Scence& Scence::Start()
{
	o_render = o_system = o_collide_detect = LoadEntity() && LoadSystem()&&LoadCollidePair();

	if (!o_system) std::cout << "Load fail, cant run\n";

	return *this;
}

Scence& Scence::DetectCollision()
{
	while(o_collide_detect)
	{
		auto& entities_set = ColliderAssignment::GetPairSet();
		for (auto& p : entities_set)
		{
			for (auto& entity_1 : entity_man.GetEntitiesByTypeID(p.first))
			{
				for (auto& entity_2 : entity_man.GetEntitiesByTypeID(p.second))
				{
					if (p.first == p.second && entity_1->GetID() >= entity_2->GetID())
					{		
							continue;
					}
					if (EShape::CheckCollision(entity_1->GetEPosition(), entity_1->GetEShape(), entity_2->GetEPosition(), entity_2->GetEShape()))
					{

						auto& s1 = entity_1->GetCollideState();
						auto& s2 = entity_2->GetCollideState();

						s1.is_collided = true;
						s1.typeid_object_collide = entity_2->GetTypeId();
						s1.pos_object_collide = entity_2->GetEPosition().GetPosition();

						s2.is_collided = true;
						s2.typeid_object_collide = entity_1->GetTypeId();
						s2.pos_object_collide = entity_1->GetEPosition().GetPosition();
					}
					else
					{
						entity_1->GetCollideState().is_collided = false;
						entity_2->GetCollideState().is_collided = false;
					}
				}
			}
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	}
	return *this;
}

Scence& Scence::UpdateSystem(float dt)
{
	while (o_system)
	{
		for (auto& entities : entity_man.GetEntitiesTypeIDMap())
		{
			for (auto& entity : entities.second)
			{
				system_man.UpdateSystems(dt,entity.get());
			}
		}
		while (o_pause) {}
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	}
	return *this;
}
//have to put in main thread
Scence& Scence::UpdateEvent()
{
	while(o_render&&o_system)
	{
		while (SDL_PollEvent(&m_event))
		{
			switch (m_event.type)
			{
			case SDL_EVENT_QUIT:
				End();
				break;

			case SDL_EVENT_KEY_DOWN:
				if (m_event.key.key == SDLK_ESCAPE)
					o_system = o_render = false;
				break;

			case SDL_EVENT_MOUSE_WHEEL:
				m_camera->Zoom(m_event.wheel.y);
				break;

			case SDL_EVENT_MOUSE_MOTION:
				if (SDL_GetMouseState(nullptr, nullptr) &
					SDL_BUTTON_MASK(SDL_BUTTON_RIGHT))
				{
					auto& mut = m_camera->GetMutex();
					std::unique_lock<std::shared_mutex> lock{ mut };
					m_camera->Rotate(
						static_cast<float>(-m_event.motion.xrel),
						static_cast<float>(-m_event.motion.yrel)
					);
				}
				break;
			}
		}

		const bool* keys = SDL_GetKeyboardState(nullptr);

		{
			auto& mut = m_camera->GetMutex();
			std::unique_lock<std::shared_mutex> lock{mut};
			if (keys[SDL_SCANCODE_W]) m_camera->MoveFront();
			if (keys[SDL_SCANCODE_S]) m_camera->MoveBack();
			if (keys[SDL_SCANCODE_A]) m_camera->MoveLeft();
			if (keys[SDL_SCANCODE_D]) m_camera->MoveRight();
			if (keys[SDL_SCANCODE_E]) m_camera->MoveUp();
			if (keys[SDL_SCANCODE_Q]) m_camera->MoveDown();
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}

	return *this;
}
Scence& Scence::Pause()
{
	o_pause = !o_pause; return *this;
}
Scence& Scence::UpdateRenderer()
{
	while (o_render)
	{
		m_renderer->DrawFrame();
		std::this_thread::sleep_for(std::chrono::milliseconds(10));

	}
	return *this;
}

Scence& Scence::End()
{
	o_collide_detect = o_system = o_render = o_pause = false;
	m_renderer->WaitForGPU();
	m_window->DeleteMyWindow();
	return *this;
}
