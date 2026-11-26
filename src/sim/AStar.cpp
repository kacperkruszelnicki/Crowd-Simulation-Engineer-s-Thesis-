#include "sim/AStar.hpp"
#include <algorithm>   
#include <chrono>    
#include <queue>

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
    ++stamp_;

    const glm::vec2 goalPos = cabin.center(goal);
    auto heuristic = [&](int cell) { return glm::length(goalPos - cabin.center(cell)); };

    using Entry = std::pair<float, int>; 
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;

    g_[start] = 0.0f;
    parent_[start] = -1;
    seen_[start] = stamp_;
    open.push({ heuristic(start), start });
    bool found = false;
    while (!open.empty())
    {
        const int current = open.top().second;
        open.pop();
        if (closed_[current] == stamp_)
        {
            continue;
        }
        closed_[current] = stamp_;
        ++stats_.expansions;

        if (current == goal)
        {
            found = true;
            break;
        }

        cabin.forEachNeighbor(current, [&](int next, float cost)
        {
                if (closed_[next] == stamp_)
                    return;
                if (cabin.type(next) == CellType::Exit && next != goal)
                    return;
                float stepCost = cost;
                if (extraCost)
                    stepCost += extraCost(next);
                const float tentative = g_[current] + stepCost;
                if (seen_[next] != stamp_ || tentative < g_[next])
                {
                    seen_[next] = stamp_;
                    g_[next] = tentative;
                    parent_[next] = current;
                    open.push({ tentative + heuristic(next), next });
                }
        });
    }

    if (found) 
    {
        outPath.clear();
        for (int c = goal; c != -1; c = parent_[c])
            outPath.push_back(c);
        std::reverse(outPath.begin(), outPath.end());
        if (outCost)
            *outCost = g_[goal];
    }

    stats_.milliseconds +=
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return found;
}

