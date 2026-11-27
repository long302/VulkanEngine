#pragma once
#include"ImGuiMaterials.h"
#include"MyUI.h"
#include<SDL3/SDL.h>
#include<imgui_impl_sdl3.h>
#include<imgui_impl_sdlrenderer3.h>
class SDLImGui : public MyUI
{
	int w, h;
	SDL_Renderer* renderer;
public:
	bool Init(WindowPointer window,RendererPointer renderer) override;
	void Run() override;
	void End() override;
};
