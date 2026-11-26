cmake_minimum_required(VERSION 3.20)
project(CrowdSim LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- SDL3: okno, kontekst OpenGL, wejście. Statycznie = wszystko w jednym .exe
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON  CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.4.20
    GIT_SHALLOW    TRUE)

# --- glm: wektory i macierze
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
    GIT_SHALLOW    TRUE)

# --- Dear ImGui: panel diagnostyczny
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.93.0
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(SDL3 glm imgui)

# --- glad: loader OpenGL 3.3 (pliki z glad.dav1d.de)
add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

# --- ImGui nie ma własnego CMake, więc sami robimy z jego plików bibliotekę
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3-static)

# --- Nasz program: każdy nowy plik .cpp dopisujesz tutaj
add_executable(CrowdSim
    src/main.cpp
    src/App.cpp
    src/platform/Window.cpp
    src/render/Shader.cpp
    src/render/AgentRenderer.cpp
    src/render/LineRenderer.cpp
    src/render/ShapeRenderer.cpp
    src/sim/Cabin.cpp
    src/sim/AStar.cpp
    src/sim/Deplaning.cpp
    src/benchmark/Benchmark.cpp)

# Dzięki temu piszesz np. #include "platform/Window.hpp" z każdego miejsca
target_include_directories(CrowdSim PRIVATE src)

# Pełna ścieżka do folderu assets/ – Visual Studio uruchamia program z out/build/...,
# więc ścieżka względna "assets/..." nie zadziałałaby.
target_compile_definitions(CrowdSim PRIVATE
    ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets/"
    RESULTS_DIR="${CMAKE_SOURCE_DIR}/results/"          # wyniki serii pomiarów (CSV)
    FIGURES_DIR="${CMAKE_SOURCE_DIR}/docs/figures/")    # zrzuty ekranu (F12, --zrzut)
target_link_libraries(CrowdSim PRIVATE glad glm::glm imgui SDL3::SDL3-static)

# Ostrzeżenia kompilatora – traktuj je poważnie
if(MSVC)
    target_compile_options(CrowdSim PRIVATE /W4 /utf-8)
else()
    target_compile_options(CrowdSim PRIVATE -Wall -Wextra)
endif()