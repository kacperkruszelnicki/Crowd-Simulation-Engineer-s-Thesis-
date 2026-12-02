#pragma once

#include <SDL3/SDL.h>
#include <glm/glm.hpp>

// Okno SDL3 z kontekstem OpenGL 3.3 core (funkcje OpenGL ładowane przez glad),
// synchronizacja pionowa i tryb pełnoekranowy.

class Window
{
public:
	Window(const char* title, int width, int height);
	~Window();

	Window(const Window&) = delete;
	Window& operator=(const Window&) = delete;

	void swapBuffers();
	void toggleFullscreen();
	void setVSync(bool enabled);
	void onPixelSizeChanged(int width, int height);

	glm::ivec2 pixelSize() const { return size_; }
	float pixelDensity() const { return SDL_GetWindowPixelDensity(window_); }
	SDL_Window* sdlWindow() const { return window_; }
	SDL_GLContext glContext() const { return context_; }

private:
	void destroy();
	[[noreturn]] void fail(const char* what);

	SDL_Window* window_ = nullptr;
	SDL_GLContext context_ = nullptr;
	bool sdlInitialized_ = false;
	bool fullscreen_ = false;
	glm::ivec2 size_{ 0, 0 };
};