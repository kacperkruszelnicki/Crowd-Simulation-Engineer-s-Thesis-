#pragma once
#include "platform/Window.hpp"
#include "render/AgentRenderer.hpp"
#include "render/Camera2D.hpp"
#include "render/LineRenderer.hpp"
#include "render/ShapeRenderer.hpp"
#include "sim/Deplaning.hpp"
#include <cstdint>
#include <string>
#include <vector>

// Moduł aplikacji: pętla główna ze stałym krokiem symulacji (akumulator, kDt = 1/60 s),
// obsługa zdarzeń, rysowanie sceny warstwami, panel Dear ImGui i zrzuty ekranu.


struct Theme {
    glm::vec4 background, fuselageEdge, fuselage, galley, aisle, seat, seatBack;
    glm::vec4 exitOpen, exitClosed, path, label;
    static Theme light();
    static Theme dark();
};

class App {
public:
    explicit App(double autoScreenshotAt = -1.0);
    ~App();
    void run();

private:
    void processEvents();
    void handleEvent(const SDL_Event& e);
    void update(double frameTime);
    void render();

    void resetSimulation();
    void fitCamera();
    void buildAirframeLines();
    void buildCabinShapes();
    void buildPassengers();
    void buildPaths();
    void drawLabels();
    void drawUi();
    void drawHoverTooltip();
    void saveScreenshot();
    int findPassengerAt(glm::vec2 world) const;
    glm::vec4 passengerColor(int i) const;
    std::string seatName(int cell) const;

    Window window_;
    AgentRenderer agentRenderer_;
    ShapeRenderer shapeRenderer_;
    LineRenderer lineRenderer_;
    Camera2D camera_;
    Deplaning sim_;
    CabinConfig cabinConfig_;

    static constexpr double kDt = 1.0 / 60.0;
    static constexpr double kMaxFrameTime = 0.25;
    static constexpr int kMaxStepsPerFrame = 300;
    bool running_ = true;
    bool paused_ = false;
    bool stepOnce_ = false;
    bool vsync_ = true;
    float simSpeed_ = 5.0f;
    double accumulator_ = 0.0;
    int seed_ = 1;
    bool darkTheme_ = false;
    bool showLabels_ = true;
    bool showAllPaths_ = false;
    bool showAirframe_ = true;
    RenderMode renderMode_ = RenderMode::Instanced;
    Theme theme_ = Theme::light();
    glm::vec2 mouseWorld_{ 0.0f };
    int hovered_ = -1;

    std::vector<AgentInstance> instances_;

    double frameTimeMs_ = 0.0;
    double simStepMs_ = 0.0;
    double renderCpuMs_ = 0.0;
    std::string benchmarkMessage_;
    bool screenshotRequested_ = false;
    int screenshotCounter_ = 0;
    double autoScreenshotAt_ = -1.0;
};