#include <glad/glad.h>
#include "App.hpp"
#include "benchmark/Benchmark.hpp"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

namespace 
{
    bool saveBmp(const std::string& path, int w, int h, const std::vector<unsigned char>& rgb) 
    {
        const int rowSize = (w * 3 + 3) & ~3;
        const int dataSize = rowSize * h;
        unsigned char header[54] = { 'B', 'M' };
        auto put32 = [&](int offset, int v) 
        {
            for (int k = 0; k < 4; ++k) header[offset + k] = static_cast<unsigned char>(v >> (8 * k));
        };
        put32(2, 54 + dataSize); put32(10, 54); put32(14, 40); put32(18, w); put32(22, h);
        header[26] = 1; header[28] = 24; put32(34, dataSize);

        std::ofstream f(path, std::ios::binary);
        if (!f)
            return false;
        f.write(reinterpret_cast<char*>(header), 54);
        std::vector<unsigned char> row(rowSize, 0);
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                row[x * 3 + 0] = rgb[(y * w + x) * 3 + 2];
                row[x * 3 + 1] = rgb[(y * w + x) * 3 + 1];
                row[x * 3 + 2] = rgb[(y * w + x) * 3 + 0];
            }
            f.write(reinterpret_cast<char*>(row.data()), rowSize);
        }
        return true;
    }

    double nowMs() 
    {
        return static_cast<double>(SDL_GetPerformanceCounter()) * 1000.0
            / static_cast<double>(SDL_GetPerformanceFrequency());
    }

    const glm::vec4 kSeated{ 0.33f, 0.47f, 0.75f, 1.0f };       
    const glm::vec4 kWalking{ 0.10f, 0.62f, 0.47f, 1.0f };      
    const glm::vec4 kWaiting{ 0.88f, 0.42f, 0.33f, 1.0f };      
    const glm::vec4 kWaitingInRow{ 0.62f, 0.70f, 0.90f, 1.0f }; 
    const glm::vec4 kLuggage{ 0.93f, 0.62f, 0.13f, 1.0f };      
    const glm::vec4 kRelocating{ 0.55f, 0.42f, 0.86f, 1.0f };   

    constexpr float kPassengerRadius = 0.19f;  

    ImVec4 toImVec4(const glm::vec4& c) { return { c.r, c.g, c.b, c.a }; }
}

Theme Theme::light() 
{
    return 
    {
        {0.95f, 0.96f, 0.97f, 1.0f},   // tło
        {0.68f, 0.71f, 0.77f, 1.0f},   // obrys kadłuba
        {1.00f, 1.00f, 1.00f, 1.0f},   // kadłub
        {0.92f, 0.93f, 0.95f, 1.0f},   // galley
        {0.96f, 0.97f, 0.98f, 1.0f},   // korytarz
        {0.81f, 0.86f, 0.93f, 1.0f},   // fotel
        {0.62f, 0.69f, 0.80f, 1.0f},   // oparcie
        {0.11f, 0.62f, 0.46f, 1.0f},   // drzwi otwarte
        {0.80f, 0.36f, 0.33f, 0.55f},  // drzwi zamknięte
        {0.33f, 0.29f, 0.72f, 0.85f},  // trasa
        {0.36f, 0.39f, 0.46f, 1.0f},   // etykiety
    };
}

Theme Theme::dark() 
{
    return 
    {
        {0.10f, 0.10f, 0.12f, 1.0f},
        {0.40f, 0.42f, 0.47f, 1.0f},
        {0.17f, 0.18f, 0.21f, 1.0f},
        {0.21f, 0.22f, 0.25f, 1.0f},
        {0.19f, 0.20f, 0.23f, 1.0f},
        {0.29f, 0.33f, 0.41f, 1.0f},
        {0.40f, 0.46f, 0.57f, 1.0f},
        {0.18f, 0.72f, 0.55f, 1.0f},
        {0.85f, 0.40f, 0.36f, 0.55f},
        {0.66f, 0.62f, 0.97f, 0.90f},
        {0.72f, 0.74f, 0.80f, 1.0f},
    };
}

App::App(double autoScreenshotAt)
    : window_("CrowdSim - wychodzenie z samolotu", 1280, 720)
    , autoScreenshotAt_(autoScreenshotAt)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForOpenGL(window_.sdlWindow(), window_.glContext());
    ImGui_ImplOpenGL3_Init("#version 330");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    resetSimulation();
}

App::~App() 
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void App::resetSimulation() 
{
    sim_.reset(cabinConfig_, static_cast<std::uint32_t>(seed_));
    accumulator_ = 0.0;
    hovered_ = -1;
    fitCamera();
}

void App::fitCamera() 
{
    camera_.viewport = glm::vec2(window_.pixelSize());
    const Cabin& cabin = sim_.cabin();
    const float half = cabin.fuselageMax().y;
    glm::vec2 lo{ cabin.fuselageMin().x - half * 2.0f, -half - 1.2f };
    glm::vec2 hi{ cabin.fuselageMax().x + half * 2.6f, half + 1.2f };
    camera_.fit(lo, hi, 0.95f);
}

void App::run() 
{
    const double frequency = static_cast<double>(SDL_GetPerformanceFrequency());
    Uint64 previous = SDL_GetPerformanceCounter();
    while (running_) 
    {
        const Uint64 now = SDL_GetPerformanceCounter();
        double frameTime = static_cast<double>(now - previous) / frequency;
        previous = now;
        frameTimeMs_ = frameTime * 1000.0;
        if (frameTime > kMaxFrameTime)
            frameTime = kMaxFrameTime;

        processEvents();
        if (autoScreenshotAt_ >= 0.0) 
        {
            while (sim_.time() < autoScreenshotAt_ && !sim_.finished())
                sim_.step(kDt);
            screenshotRequested_ = true;
            running_ = false;
        }
        else 
        {
            update(frameTime);
        }
        render();
    }
}

void App::processEvents() 
{
    SDL_Event e;
    while (SDL_PollEvent(&e))
        handleEvent(e);
}

void App::handleEvent(const SDL_Event& e) 
{
    ImGui_ImplSDL3_ProcessEvent(&e);
    const ImGuiIO& io = ImGui::GetIO();
    const float density = window_.pixelDensity();

    if (e.type == SDL_EVENT_QUIT)
        running_ = false;
    if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) 
    {
        window_.onPixelSizeChanged(e.window.data1, e.window.data2);
        camera_.viewport = glm::vec2(window_.pixelSize());
    }
    
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && !io.WantCaptureKeyboard) 
    {
        switch (e.key.key) 
        {
        case SDLK_ESCAPE: running_ = false;            break;
        case SDLK_F11:    window_.toggleFullscreen();  break;
        case SDLK_SPACE:  paused_ = !paused_;          break;
        case SDLK_N:      stepOnce_ = true;            break;
        case SDLK_R:      resetSimulation();           break;
        case SDLK_F:      fitCamera();                 break;
        case SDLK_F12:    screenshotRequested_ = true; break;
        default: break;
        }
    }

    if (io.WantCaptureMouse)
        return;
    if (e.type == SDL_EVENT_MOUSE_MOTION) 
    {
        mouseWorld_ = camera_.screenToWorld(glm::vec2(e.motion.x, e.motion.y) * density);
        if (e.motion.state & SDL_BUTTON_LMASK)
            camera_.panPixels(glm::vec2(e.motion.xrel, e.motion.yrel) * density);
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL)
        camera_.zoomAt(glm::vec2(e.wheel.mouse_x, e.wheel.mouse_y) * density, std::pow(1.15f, e.wheel.y));
}

void App::update(double frameTime) // stały krok symulacji z akumulatorem
{
    int steps = 0;
    const double t0 = nowMs();
    if (!paused_) 
    {
        accumulator_ += frameTime * simSpeed_; // czas klatki x prędkość symulacji
        while (accumulator_ >= kDt && !sim_.finished()) // tyle kroków kDt, ile mieści się w akumulatorze
        {
            sim_.step(kDt);
            accumulator_ -= kDt;
            if (++steps >= kMaxStepsPerFrame) 
            {
                accumulator_ = 0.0; // limit kroków na klatkę: porzucenie zaległego czasu
                break;
            }
        }
        if (sim_.finished())
            accumulator_ = 0.0;
    }
    else if (stepOnce_) 
    {
        sim_.step(kDt); // pojedynczy krok w trakcie pauzy
        ++steps;
    }
    stepOnce_ = false;
    if (steps > 0)
        simStepMs_ = (nowMs() - t0) / steps;

    hovered_ = findPassengerAt(mouseWorld_);
}

void App::render() 
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
    if (autoScreenshotAt_ < 0.0) 
    {
        drawUi();
        drawHoverTooltip();
    }
    drawLabels();
    ImGui::Render();

    const double t0 = nowMs();
    const glm::vec4& bg = theme_.background;
    glClearColor(bg.r, bg.g, bg.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT); // bez bufora głębokości: o wierzchu decyduje kolejność

    const glm::mat4 viewProj = camera_.viewProj();
    buildAirframeLines(); // 1. obrys kadłuba i skrzydeł
    lineRenderer_.draw(viewProj);
    buildCabinShapes(); // 2. elementy kabiny
    shapeRenderer_.draw(viewProj, camera_.pixelsPerMeter);
    buildPaths(); // 3. trasy pasażerów
    lineRenderer_.draw(viewProj);
    buildPassengers(); // 4. pasażerowie
    agentRenderer_.draw(instances_, viewProj, camera_.pixelsPerMeter, renderMode_);
    renderCpuMs_ = nowMs() - t0; 

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); // 5. panel na samym końcu
    if (screenshotRequested_) 
    {
        saveScreenshot();
        screenshotRequested_ = false;
    }
    window_.swapBuffers();
}

void App::buildAirframeLines() 
{

    lineRenderer_.clear();
    if (!showAirframe_)
        return;
    const Cabin& c = sim_.cabin();
    const float half = c.fuselageMax().y;
    const float right = c.fuselageMax().x + half * 2.6f;

    float wingX = (c.fuselageMin().x + c.fuselageMax().x) * 0.5f;
    for (int col = 0; col < c.width(); ++col)
        if (c.columnKind(col) == ColumnKind::ExitRow)
            wingX = c.columnX(col);

    auto trapezoid = [&](float rootLead, float rootTrail, float tipLead, float tipTrail, float span) 
    {
        for (float side : {1.0f, -1.0f}) 
        {
            const glm::vec2 a{ rootLead, side * half }, b{ tipLead, side * (half + span) };
            const glm::vec2 d{ tipTrail, side * (half + span) }, e{ rootTrail, side * half };
            lineRenderer_.add(a, b, theme_.fuselageEdge);
            lineRenderer_.add(b, d, theme_.fuselageEdge);
            lineRenderer_.add(d, e, theme_.fuselageEdge);
        }
    };
    trapezoid(wingX - 3.0f, wingX + 3.5f, wingX + 4.0f, wingX + 6.0f, 15.0f);
    trapezoid(right - 4.5f, right - 1.2f, right - 1.8f, right - 0.4f, 5.5f);
}

void App::buildCabinShapes() 
{
    shapeRenderer_.clear();
    const Cabin& c = sim_.cabin();
    const CabinConfig& cfg = c.config();
    const float pitch = cfg.seatPitch;
    const float half = c.fuselageMax().y;

    const float left = c.fuselageMin().x - half * 2.0f;
    const float right = c.fuselageMax().x + half * 2.6f;
    const glm::vec2 bodyCenter{ (left + right) * 0.5f, 0.0f };
    const glm::vec2 bodyHalf{ (right - left) * 0.5f, half };
    shapeRenderer_.add(bodyCenter, bodyHalf + glm::vec2(0.08f), theme_.fuselageEdge, half + 0.08f);
    shapeRenderer_.add(bodyCenter, bodyHalf, theme_.fuselage, half);

    if(showAirframe_) 
    {
        for (int col = 0; col < c.width(); ++col) 
        {
            if (c.columnKind(col) != ColumnKind::SeatRow)
                continue;
            for (float side : {1.0f, -1.0f})
                shapeRenderer_.add({ c.columnX(col), side * (half - 0.09f) }, { 0.13f, 0.035f },
                    theme_.fuselageEdge, 0.035f);
        }
        for (float side : {1.0f, -1.0f})
            shapeRenderer_.add({ left + half * 0.75f, side * half * 0.32f }, { 0.28f, half * 0.18f },
                theme_.seatBack, 0.12f);
    }

    const float floorTop = c.laneY(1) + cfg.seatWidth * 0.5f;
    const float floorBottom = c.laneY(c.height() - 2) - cfg.seatWidth * 0.5f;
    for (int col = 0; col < c.width(); ++col) 
    {
        if (c.columnKind(col) == ColumnKind::SeatRow)
            continue;
        shapeRenderer_.add({ c.columnX(col), (floorTop + floorBottom) * 0.5f },
            { pitch * 0.5f, (floorTop - floorBottom) * 0.5f }, theme_.galley, 0.0f);
    }

    const float aisleLeft = c.columnX(cfg.galleyColumns) - pitch * 0.5f;
    const float aisleRight = c.columnX(c.width() - 1 - cfg.galleyColumns) + pitch * 0.5f;
    shapeRenderer_.add({ (aisleLeft + aisleRight) * 0.5f, 0.0f },
        { (aisleRight - aisleLeft) * 0.5f, cfg.aisleWidth * 0.5f }, theme_.aisle, 0.0f);

    for (int seat : c.seats()) 
    {
        const glm::vec2 p = c.center(seat);
        shapeRenderer_.add(p + glm::vec2(-pitch * 0.04f, 0.0f), { pitch * 0.30f, cfg.seatWidth * 0.40f },
            theme_.seat, 0.06f);
        shapeRenderer_.add(p + glm::vec2(pitch * 0.30f, 0.0f), { pitch * 0.07f, cfg.seatWidth * 0.42f },
            theme_.seatBack, 0.04f);
    }

    auto door = [&](int col, bool topSide, bool open) 
        {
        const float y = topSide ? half : -half;
        shapeRenderer_.add({ c.columnX(col), y }, { pitch * 0.42f, 0.09f },
            open ? theme_.exitOpen : theme_.exitClosed, 0.04f);
        };
    door(0, false, cfg.exitFrontLeft);
    door(0, true, cfg.exitFrontRight);
    door(c.width() - 1, false, cfg.exitRearLeft);
    door(c.width() - 1, true, cfg.exitRearRight);
    for (int col = 0; col < c.width(); ++col) 
    {
        if (c.columnKind(col) == ColumnKind::ExitRow) 
        {
            door(col, false, cfg.exitWingLeft);
            door(col, true, cfg.exitWingRight);
        }
    }
}

glm::vec4 App::passengerColor(int i) const 
{
    const Passengers& p = sim_.passengers();
    if (p.phase[i] == Phase::Seated)  return kSeated;
    if (p.phase[i] == Phase::Luggage) return kLuggage;
    if (sim_.isRelocating(i))         return kRelocating;
    if (sim_.isWaiting(i))
        return sim_.cabin().type(p.cell[i]) == CellType::Seat ? kWaitingInRow : kWaiting;
    return kWalking;
}

void App::buildPassengers() 
{
    const Passengers& p = sim_.passengers();
    instances_.clear();
    for (int i = 0; i < static_cast<int>(p.size()); ++i) 
    {
        if (p.phase[i] == Phase::Exited)
            continue;
        AgentInstance inst;
        inst.position = sim_.position(i);
        inst.direction = sim_.direction(i);
        inst.color = passengerColor(i);
        inst.radius = (i == hovered_) ? kPassengerRadius * 1.25f : kPassengerRadius;
        instances_.push_back(inst);
    }
}

void App::buildPaths() 
{
    lineRenderer_.clear();
    const Passengers& p = sim_.passengers();
    const Cabin& c = sim_.cabin();

    auto addPath = [&](int i, const glm::vec4& color) 
        {
        glm::vec2 prev = sim_.position(i);
        const auto& path = p.path[i];
        for (int k = p.pathPos[i] + 1; k < static_cast<int>(path.size()); ++k) 
        {
            const glm::vec2 pt = c.center(path[k]);
            lineRenderer_.add(prev, pt, color);
            prev = pt;
        }
        };

    if (showAllPaths_) 
    {
        glm::vec4 faint = theme_.path;
        faint.a = 0.18f;
        for (int i = 0; i < static_cast<int>(p.size()); ++i)
            if (p.phase[i] != Phase::Exited)
                addPath(i, faint);
    }
    if (hovered_ >= 0)
        addPath(hovered_, theme_.path);
}

void App::drawLabels() 
{
    if (!showLabels_)
        return;
    const Cabin& c = sim_.cabin();
    const CabinConfig& cfg = c.config();
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const ImU32 color = ImGui::ColorConvertFloat4ToU32(toImVec4(theme_.label));
    const float density = window_.pixelDensity();
    const float ppm = camera_.pixelsPerMeter;

    auto text = [&](glm::vec2 world, const char* s) 
        {
        const glm::vec2 px = camera_.worldToScreen(world) / density;
        const ImVec2 size = ImGui::CalcTextSize(s);
        dl->AddText({ px.x - size.x * 0.5f, px.y - size.y * 0.5f }, color, s);
        };

    const float half = c.fuselageMax().y;
    const int every = ppm >= 30.0f ? 1 : (ppm >= 15.0f ? 5 : 10);
    char buf[16];

    for (int col = 0; col < c.width(); ++col) 
    {
        const int row = c.rowNumber(col);
        if (row > 0 && (row == 1 || row % every == 0)) 
        {
            std::snprintf(buf, sizeof(buf), "%d", row);
            text({ c.columnX(col), half + 0.45f }, buf);
        }
        if (c.columnKind(col) == ColumnKind::ExitRow && ppm >= 15.0f)
            text({ c.columnX(col), half + 0.45f }, "EXIT");
    }

    if (ppm >= 20.0f) 
    {
        const float x = c.columnX(cfg.galleyColumns) - cfg.seatPitch * 0.85f;
        for (int lane = 1; lane < c.height() - 1; ++lane) 
        {
            const char letter = c.seatLetter(lane);
            if (letter) 
            {
                buf[0] = letter;
                buf[1] = 0;
                text({ x, c.laneY(lane) }, buf);
            }
        }
    }
    for (const ExitInfo& ex : c.exits()) 
    {
        const glm::vec2 p = c.center(ex.cell);
        text({ p.x, p.y > 0.0f ? half + 0.45f : -half - 0.45f }, ex.name.c_str());
    }
}

void App::saveScreenshot() 
{
    const glm::ivec2 size = window_.pixelSize();
    std::vector<unsigned char> pixels(static_cast<std::size_t>(size.x) * size.y * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size.x, size.y, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    std::filesystem::create_directories(FIGURES_DIR);
    char name[64];
    std::string path;
    if (autoScreenshotAt_ >= 0.0) 
    {
        std::snprintf(name, sizeof(name), "kabina_t%04.0fs.bmp", sim_.time());
        path = std::string(FIGURES_DIR) + name;
    }
    else 
    {
        do 
        {
            std::snprintf(name, sizeof(name), "zrzut_%03d.bmp", ++screenshotCounter_);
            path = std::string(FIGURES_DIR) + name;
        } while (std::filesystem::exists(path));
    }
    benchmarkMessage_ = saveBmp(path, size.x, size.y, pixels) ? "Zapisano " + path : "Blad zapisu " + path;
}

int App::findPassengerAt(glm::vec2 world) const 
{
    const Passengers& p = sim_.passengers();
    int best = -1;
    float bestDist2 = (kPassengerRadius * 1.6f) * (kPassengerRadius * 1.6f);
    for (int i = 0; i < static_cast<int>(p.size()); ++i) 
    {
        if (p.phase[i] == Phase::Exited)
            continue;
        const glm::vec2 d = sim_.position(i) - world;
        const float d2 = glm::dot(d, d);
        if (d2 < bestDist2) 
        {
            bestDist2 = d2;
            best = i;
        }
    }
    return best;
}

std::string App::seatName(int cell) const 
{
    const Cabin& c = sim_.cabin();
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d%c", c.rowNumber(c.col(cell)), c.seatLetter(c.lane(cell)));
    return buf;
}

void App::drawHoverTooltip() 
{
    if (hovered_ < 0 || ImGui::GetIO().WantCaptureMouse)
        return;
    const Passengers& p = sim_.passengers();
    const int i = hovered_;
    const char* state = "idzie";
    if (p.phase[i] == Phase::Seated)       state = "siedzi";
    else if (p.phase[i] == Phase::Luggage) state = "wyjmuje bagaz";
    else if (sim_.isRelocating(i))         state = "idzie na wolne miejsce";
    else if (sim_.isWaiting(i))
        state = sim_.cabin().type(p.cell[i]) == CellType::Seat ? "czeka w rzedzie na miejsce w korytarzu"
        : "czeka (nastepna komorka zajeta)";

    const int remainingCells = static_cast<int>(p.path[i].size()) - 1 - p.pathPos[i];
    ImGui::BeginTooltip();
    ImGui::Text("Pasazer #%d, fotel %s", i, seatName(p.seat[i]).c_str());
    ImGui::Text("Stan: %s", state);
    ImGui::Text("Wyjscie: %s, do przejscia: %d komorek",
        p.exit[i] >= 0 ? sim_.cabin().exits()[p.exit[i]].name.c_str() : "-", remainingCells);
    ImGui::Text("Wstaje po: %.1f s   bagaz: %s", p.standUpTime[i], p.hasLuggage[i] ? "tak" : "nie");
    ImGui::Text("Laczne czekanie: %.1f s", p.totalWait[i]);
    ImGui::EndTooltip();
}

void App::drawUi() 
{
    ImGui::SetNextWindowPos({ 10, 10 }, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({ 360, 0 }, ImGuiCond_FirstUseEver);
    ImGui::Begin("Wychodzenie z samolotu");

    const DeplaningStats& st = sim_.stats();
    const Cabin& cabin = sim_.cabin();

    ImGui::Text("Czas: %.1f s   w samolocie: %d / %d", sim_.time(), sim_.remaining(), st.total);
    if (st.evacuationTime >= 0.0)
        ImGui::TextColored(toImVec4(kWalking), "Wszyscy wyszli po %.1f s (%.1f min)", st.evacuationTime, st.evacuationTime / 60.0);
    if (cabin.exits().empty())
        ImGui::TextColored(toImVec4(kWaiting), "Brak otwartych drzwi!");
    for (std::size_t e = 0; e < cabin.exits().size(); ++e) 
    {
        if (e > 0)
            ImGui::SameLine();
        ImGui::Text("%s: %d", cabin.exits()[e].name.c_str(), st.perExit[e]);
    }

    ImGui::Checkbox("Pauza [Spacja]", &paused_);
    ImGui::SameLine();
    if (ImGui::Button("Krok [N]"))
        stepOnce_ = true;
    ImGui::SameLine();
    if (ImGui::Button("Reset [R]"))
        resetSimulation();
    ImGui::SliderFloat("Predkosc", &simSpeed_, 1.0f, 50.0f, "x%.0f", ImGuiSliderFlags_Logarithmic);
    ImGui::InputInt("Ziarno", &seed_);

    ImGui::SeparatorText("Legenda");
    auto legend = [](const char* id, const glm::vec4& c, const char* label) {
        ImGui::ColorButton(id, toImVec4(c), ImGuiColorEditFlags_NoTooltip, { 12, 12 });
        ImGui::SameLine();
        ImGui::TextUnformatted(label);
        };
    legend("##s", kSeated, "siedzi");               ImGui::SameLine(170); legend("##w", kWalking, "idzie");
    legend("##q", kWaitingInRow, "czeka w rzedzie"); ImGui::SameLine(170); legend("##c", kWaiting, "czeka w korytarzu");
    legend("##l", kLuggage, "wyjmuje bagaz");       ImGui::SameLine(170); legend("##r", kRelocating, "idzie na wolne miejsce");

    if (ImGui::CollapsingHeader("Samolot i drzwi (po zmianie: Reset)", ImGuiTreeNodeFlags_DefaultOpen)) 
    {
        ImGui::SliderInt("Rzedy", &cabinConfig_.rows, 5, 60);
        ImGui::SliderInt("Fotele na strone", &cabinConfig_.seatsPerSide, 2, 4);
        ImGui::SliderInt("Rzad wyjsc nad skrzydlem po rzedzie", &cabinConfig_.wingExitAfterRow, 0, cabinConfig_.rows - 1);
        ImGui::SliderFloat("Zapelnienie", &sim_.params().loadFactor, 0.1f, 1.0f, "%.2f");
        ImGui::Text("Drzwi:");
        ImGui::Checkbox("L1", &cabinConfig_.exitFrontLeft);  ImGui::SameLine();
        ImGui::Checkbox("R1", &cabinConfig_.exitFrontRight); ImGui::SameLine();
        ImGui::Checkbox("L2", &cabinConfig_.exitRearLeft);   ImGui::SameLine();
        ImGui::Checkbox("R2", &cabinConfig_.exitRearRight);
        ImGui::Checkbox("LW", &cabinConfig_.exitWingLeft);   ImGui::SameLine();
        ImGui::Checkbox("RW", &cabinConfig_.exitWingRight);
    }

    DeplaningParams& prm = sim_.params();
    if (ImGui::CollapsingHeader("Pasazerowie (po zmianie: Reset)")) 
    {
        ImGui::DragFloatRange2("Wstawanie [s]", &prm.standUpMin, &prm.standUpMax, 0.1f, 0.0f, 30.0f);
        ImGui::SliderFloat("Z bagazem", &prm.luggageProbability, 0.0f, 1.0f, "%.2f");
        ImGui::DragFloatRange2("Bagaz [s]", &prm.luggageMin, &prm.luggageMax, 0.1f, 0.0f, 30.0f);
        ImGui::DragFloatRange2("Predkosc [m/s]", &prm.walkSpeedMin, &prm.walkSpeedMax, 0.01f, 0.3f, 2.0f);
        ImGui::SliderFloat("Wolniej miedzy fotelami", &prm.seatSpeedFactor, 0.2f, 1.0f, "x%.2f");
    }

    if (ImGui::CollapsingHeader("Reguly zatorow (od razu)", ImGuiTreeNodeFlags_DefaultOpen)) 
    {
        ImGui::SliderFloat("Prog czekania [s]", &prm.waitThreshold, 0.5f, 15.0f, "%.1f");
        ImGui::SliderInt("Limit osob w korytarzu (0 = brak)", &prm.maxInAisle, 0, 60);
        ImGui::Checkbox("Ponowne A* z kosztem tloku", &prm.dynamicReplan);
        ImGui::SliderFloat("Koszt zajetej komorki [m]", &prm.congestionPenalty, 0.0f, 10.0f, "%.1f");
        ImGui::Checkbox("Najblizsze wolne miejsce", &prm.relocation);
        ImGui::SliderInt("Zasieg szukania [komorki]", &prm.relocationRadius, 1, 30);
        ImGui::Checkbox("Rozwiazywanie zakleszczen", &prm.resolveDeadlocks);
    }


    if (ImGui::CollapsingHeader("A* (po zmianie: Reset)"))
    {
        AStar& astar = sim_.astar();
        int h = static_cast<int>(astar.heuristic);
        ImGui::Combo("Heurystyka", &h, "zero (Dijkstra)\0euklidesowa\0manhattan\0wazona\0");
        astar.heuristic = static_cast<Heuristic>(h);
        if (astar.heuristic == Heuristic::Weighted)
            ImGui::SliderFloat("Waga", &astar.weight, 1.0f, 5.0f, "x%.1f");
    }

    if (ImGui::CollapsingHeader("Statystyki", ImGuiTreeNodeFlags_DefaultOpen)) 
    {
        const AStarStats& a = sim_.astarStats();
        ImGui::Text("A*: %lld wywolan, %lld rozwinietych komorek, %.1f ms", a.calls, a.expansions, a.milliseconds);
        ImGui::Text("Ponowne A*: %d   wolne miejsce: %d   zakleszczenia: %d", st.replans, st.relocations, st.deadlocks);
        ImGui::Text("W korytarzu: %d (maks. %d)", sim_.inAisle(), st.maxInAisle);
        double waitSum = 0.0;
        for (float w : sim_.passengers().totalWait)
            waitSum += w;
        ImGui::Text("Sredni czas czekania: %.1f s", st.total > 0 ? waitSum / st.total : 0.0);
        ImGui::Text("FPS: %.0f   krok: %.3f ms   rysowanie: %.2f ms", ImGui::GetIO().Framerate, simStepMs_, renderCpuMs_);
        ImGui::Text("Wywolania rysowania pasazerow: %d", agentRenderer_.lastDrawCalls());
    }

    if (ImGui::CollapsingHeader("Widok")) 
    {
        if (ImGui::Checkbox("Ciemny motyw", &darkTheme_))
            theme_ = darkTheme_ ? Theme::dark() : Theme::light();
        ImGui::Checkbox("Etykiety", &showLabels_);
        ImGui::Checkbox("Skrzydla i okna", &showAirframe_);
        ImGui::Checkbox("Trasy wszystkich", &showAllPaths_);
        int mode = renderMode_ == RenderMode::Instanced ? 0 : 1;
        ImGui::RadioButton("Instancyjny", &mode, 0);
        ImGui::SameLine();
        ImGui::RadioButton("Klasyczny", &mode, 1);
        renderMode_ = mode == 0 ? RenderMode::Instanced : RenderMode::Naive;
        if (ImGui::Checkbox("VSync", &vsync_))
            window_.setVSync(vsync_);
        ImGui::TextDisabled("LPM: przesun  kolko: zoom  F: dopasuj  F11: pelny ekran");
    }

    if (ImGui::CollapsingHeader("Seria pomiarow")) {
        static int experiment = 1;
        static const char* kExperiments[] = { "all", "E1", "E2", "E3", "E4", "E5", "E6", "E7" };
        ImGui::TextWrapped("Uruchamia serie symulacji bez rysowania (10 ziaren na konfiguracje) "
            "i zapisuje wyniki do results/benchmark_<eksperyment>.csv. Okno zatrzyma sie na czas pomiaru.");
        ImGui::Combo("Eksperyment", &experiment, kExperiments, IM_ARRAYSIZE(kExperiments));
        if (ImGui::Button("Uruchom serie")) {
            const std::string which = kExperiments[experiment];
            const BenchmarkSummary s = runDeplaningBenchmark(RESULTS_DIR "benchmark_" + which + ".csv", 10, which);
            char buf[256];
            std::snprintf(buf, sizeof(buf), "Gotowe: %d symulacji (%d nieukonczonych) w %.1f s",
                s.runs, s.unfinished, s.wallSeconds);
            benchmarkMessage_ = buf;
        }
        if (!benchmarkMessage_.empty())
            ImGui::TextWrapped("%s", benchmarkMessage_.c_str());
    }

    ImGui::End();
}