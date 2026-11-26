#pragma once
#include "sim/Cabin.hpp"
#include <functional>
#include <vector>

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

private:
    std::vector<float> g_;
    std::vector<int> parent_;
    std::vector<unsigned> seen_;
    std::vector<unsigned> closed_;
    unsigned stamp_ = 0;
    AStarStats stats_;
};

