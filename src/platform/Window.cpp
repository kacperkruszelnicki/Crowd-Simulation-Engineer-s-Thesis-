#include <glad/glad.h>   
#include "platform/Window.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

Window::Window(const char* title, int width, int height)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        fail("SDL_Init");
    sdlInitialized_ = true;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    window_ = SDL_CreateWindow(title, width, height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_)
        fail("SDL_CreateWindow");

    context_ = SDL_GL_CreateContext(window_);
    if (!context_)
        fail("SDL_GL_CreateContext");

    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        fail("gladLoadGLLoader");

    glEnable(GL_MULTISAMPLE);
    setVSync(true);

    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    onPixelSizeChanged(w, h);

    std::cout << "OpenGL: " << (const char*)glGetString(GL_VERSION) << std::endl;
    std::cout << "Karta: " << (const char*)glGetString(GL_RENDERER) << std::endl;
}

Window::~Window() {
    destroy();
}

void Window::destroy() {
    if (context_) { SDL_GL_DestroyContext(context_); context_ = nullptr; }
    if (window_) { SDL_DestroyWindow(window_);      window_ = nullptr; }
    if (sdlInitialized_) { SDL_Quit(); sdlInitialized_ = false; }
}

void Window::fail(const char* what) {
    const std::string message = std::string(what) + ": " + SDL_GetError();
    destroy();
    throw std::runtime_error(message);
}

void Window::swapBuffers() {
    SDL_GL_SwapWindow(window_);
}

void Window::toggleFullscreen() {
    fullscreen_ = !fullscreen_;
    SDL_SetWindowFullscreen(window_, fullscreen_);
}

void Window::setVSync(bool enabled) {
    if (!SDL_GL_SetSwapInterval(enabled ? 1 : 0))
        std::cout << "VSync - blad: " << SDL_GetError() << std::endl;

    int interval = -99;
    SDL_GL_GetSwapInterval(&interval);
    std::cout << "VSync: " << (enabled ? "wl" : "wyl")
        << ", interwal = " << interval << std::endl;
}

void Window::onPixelSizeChanged(int width, int height) {
    size_ = { width, height };
    glViewport(0, 0, width, height);
}