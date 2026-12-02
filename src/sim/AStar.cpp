#include "sim/AStar.hpp"
#include <algorithm>   
#include <chrono>    
#include <cmath>
#include <queue>

const char* heuristicName(Heuristic h)
{
    switch (h)
    {
    case Heuristic::Zero:      return "zero";
    case Heuristic::Euclidean: return "euklidesowa";
    case Heuristic::Manhattan: return "manhattan";
    case Heuristic::Weighted:  return "wazona";
    }
    return "?";
}

bool AStar::findPath(const Cabin& cabin, int start, int goal, std::vector<int>& outPath,
    float* outCost, const ExtraCost& extraCost)
{
    const auto t0 = std::chrono::steady_clock::now();
    ++stats_.calls;

    const int n = cabin.cellCount();
    if (static_cast<int>(g_.size()) != n)
    {
        g_.assign(n, 0.0f);
        parent_.assign(n, -1);
        seen_.assign(n, 0);
        closed_.assign(n, 0);
        stamp_ = 0;
    }
    ++stamp_; // "czyszczenie" tablic bez przechodzenia po nich

    const glm::vec2 goalPos = cabin.center(goal);
    auto heuristic = [&](int cell) -> float
        {
            const glm::vec2 d = goalPos - cabin.center(cell);
            switch (this->heuristic)
            {
            case Heuristic::Zero:      return 0.0f; // jak Dijkstra
            case Heuristic::Euclidean: return glm::length(d); // linia prosta (domyślna)
            case Heuristic::Manhattan: return std::abs(d.x) + std::abs(d.y); // ruch w 4 kierunkach
            case Heuristic::Weighted:  return weight * glm::length(d); // zawyżona: szybsza, bez gwarancji najkrótszej trasy
            }
            return 0.0f;
        };

    using Entry = std::pair<float, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open; // najmniejsze f na wierzchu, remis: mniejszy numer komórki

    g_[start] = 0.0f;
    parent_[start] = -1;
    seen_[start] = stamp_;
    open.push({ heuristic(start), start });
    bool found = false;
    while (!open.empty())
    {
        const int current = open.top().second; // komórka o najmniejszym f
        open.pop();
        if (closed_[current] == stamp_)
        {
            continue; // nieaktualny duplikat
        }
        closed_[current] = stamp_; // zamknięcie komórki
        ++stats_.expansions;

        if (current == goal) // test celu przy zdjęciu z kolejki
        {
            found = true;
            break;
        }

        cabin.forEachNeighbor(current, [&](int next, float cost)
            {
                if (closed_[next] == stamp_)
                    return; // sąsiad już zamknięty
                if (cabin.type(next) == CellType::Exit && next != goal)
                    return; // nie przez cudze wyjście
                float stepCost = cost;
                if (extraCost)
                    stepCost += extraCost(next); // np. koszt zajętej komórki
                const float tentative = g_[current] + stepCost;
                if (seen_[next] != stamp_ || tentative < g_[next])
                {
                    seen_[next] = stamp_;
                    g_[next] = tentative; // nowy, mniejszy koszt dojścia
                    parent_[next] = current; // komórka, z której przyszedł
                    open.push({ tentative + heuristic(next), next });
                }
            });
    }

    if (found)
    {
        outPath.clear();
        for (int c = goal; c != -1; c = parent_[c]) // odtworzenie trasy od celu
            outPath.push_back(c);
        std::reverse(outPath.begin(), outPath.end());
        if (outCost)
            *outCost = g_[goal];
    }

    stats_.milliseconds +=
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return found;
}