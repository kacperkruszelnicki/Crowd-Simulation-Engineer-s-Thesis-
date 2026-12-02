#pragma once
#include "sim/Cabin.hpp"
#include <functional>
#include <vector>

// Algorytm A* na siatce kabiny. Tablice tworzone raz, "czyszczone" licznikiem stamp_.
// Heurystyki: zero (Dijkstra), euklidesowa (domyślna), Manhattan, ważona.
// extraCost: dodatkowy koszt wejścia na komórkę (np. zajętą przez innego pasażera).

enum class Heuristic : unsigned char { Zero, Euclidean, Manhattan, Weighted };
const char* heuristicName(Heuristic h);

struct AStarStats
{
    long long calls = 0;
    long long expansions = 0;
    double milliseconds = 0.0;
};

class AStar
{
public:
    using ExtraCost = std::function<float(int cell)>;

    bool findPath(const Cabin& cabin, int start, int goal, std::vector<int>& outPath,
        float* outCost = nullptr, const ExtraCost& extraCost = nullptr);

    const AStarStats& stats() const { return stats_; }
    void resetStats() { stats_ = {}; }

    Heuristic heuristic = Heuristic::Euclidean;
    float weight = 2.0f;        

private:
    std::vector<float> g_;
    std::vector<int> parent_;
    std::vector<unsigned> seen_;
    std::vector<unsigned> closed_;
    unsigned stamp_ = 0;
    AStarStats stats_;
};