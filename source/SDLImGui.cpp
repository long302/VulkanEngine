#include"SDLImGui.h"
bool SDLImGui::Init(WindowPointer window, RendererPointer renderer)
{

	if (!renderer)
	{
		std::cerr << "renderer is null\n";
		return false;
	}
	this->renderer = SDL_CreateRenderer(window->GetWindow<SDL_Window>(), nullptr);
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui_ImplSDL3_InitForSDLRenderer(window->GetWindow<SDL_Window>(), this->renderer);
	ImGui_ImplSDLRenderer3_Init(this->renderer);
	return true;


}

void SDLImGui::Run()
{
	SDL_GetWindowSize(m_window->GetWindow<SDL_Window>(), &w, &h);
	ImGui_ImplSDLRenderer3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
	ImGui::SetNextWindowSize(ImVec2((float)w, (float)h));
	ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
	bool ref = true;
	ImGui::Begin("Lyn Engine",&ref, ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoResize);
	//enable create
//func.bind()
	//unable create
	ImGui::End();
	ImGui::Render();
	ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(),renderer );
	SDL_RenderPresent(renderer);
}

void SDLImGui::End()
{

	ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
	SDL_DestroyRenderer(renderer);

}



