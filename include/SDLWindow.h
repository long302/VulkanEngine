#pragma once
#include"MyWindow.h"
#include<SDL3/SDL.h>

class SDLWindow : public MyWindow
{

public:
	SDLWindow() = default;
	bool Init() override
	{
		return SDL_Init(SDL_INIT_VIDEO);
	}
	void CreateMyWindow(const char* title, int width, int height, uint64_t flags) override
	{

		if (!had_created)
		{
			had_created = true;
			m_window = SDL_CreateWindow(title, width, height, flags);
			m_type = WindowType::SDL;
		}


	}
	void DeleteMyWindow() override
	{
		if (had_created)
		{
			SDL_DestroyWindow(static_cast<SDL_Window*>(m_window));
			had_created = false;
		}
	}

};