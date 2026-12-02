#include "sim/Deplaning.hpp"
#include <algorithm>
#include <limits>
#include <queue>

namespace 
{
	constexpr float kInf = std::numeric_limits<float>::infinity();
}

void Deplaning::reset(const CabinConfig& cabinConfig, std::uint32_t seed) // kabina i pasażerowie; ziarno -> powtarzalny przebieg
{
    cabin_.build(cabinConfig);
    astar_.resetStats();
    occupant_.assign(cabin_.cellCount(), -1);
    time_ = 0.0;
    inAisle_ = 0;

    stats_ = {};
    stats_.perExit.assign(cabin_.exits().size(), 0);

    computeDistanceFields(); // mapy odległości do każdych drzwi

    std::mt19937 rng(seed); // generator inicjowany ziarnem
    std::vector<int> seats = cabin_.seats();
    std::shuffle(seats.begin(), seats.end(), rng); // losowy wybór zajętych foteli
    const int count = static_cast<int>(seats.size() * std::clamp(params_.loadFactor, 0.0f, 1.0f) + 0.5f);
    seats.resize(count);
    std::sort(seats.begin(), seats.end());
    std::uniform_real_distribution<float> standUp(params_.standUpMin, std::max(params_.standUpMin, params_.standUpMax));
    std::uniform_real_distribution<float> luggage(params_.luggageMin, std::max(params_.luggageMin, params_.luggageMax));
    std::uniform_real_distribution<float> walk(params_.walkSpeedMin, std::max(params_.walkSpeedMin, params_.walkSpeedMax));
    std::bernoulli_distribution hasLuggage(std::clamp(params_.luggageProbability, 0.0f, 1.0f));

    p_ = {};
    auto resizeAll = [&](std::size_t n) 
        {
        p_.seat.resize(n); p_.cell.resize(n); p_.next.assign(n, -1); p_.exit.assign(n, -1);
        p_.path.assign(n, {}); p_.pathPos.assign(n, 0); p_.relocateUntil.assign(n, -1);
        p_.phase.assign(n, Phase::Seated); p_.progress.assign(n, 0.0f); p_.moveDuration.assign(n, 1.0f);
        p_.speed.resize(n); p_.standUpTime.resize(n); p_.luggageTime.resize(n); p_.luggageLeft.assign(n, 0.0f);
        p_.waitTime.assign(n, 0.0f); p_.retryTimer.assign(n, 0.0f); p_.totalWait.assign(n, 0.0f);
        p_.exitTime.assign(n, -1.0f); p_.hasLuggage.resize(n); p_.luggageDone.assign(n, 0);
        };
    resizeAll(seats.size());

    for (int i = 0; i < count; ++i) 
    {
        p_.seat[i] = seats[i];
        p_.cell[i] = seats[i];
        occupant_[seats[i]] = i;
        p_.speed[i] = walk(rng);
        p_.standUpTime[i] = standUp(rng);
        p_.hasLuggage[i] = hasLuggage(rng) ? 1 : 0;
        p_.luggageTime[i] = luggage(rng);
    }

    for (int i = 0; i < count; ++i)
        planToBestExit(i, false); // trasa początkowa bez kosztu zajętych komórek

    stats_.total = count;
    remaining_ = count;
    if (count == 0)
        stats_.evacuationTime = 0.0;
}

bool Deplaning::planToBestExit(int i, bool withCongestion) // A* do każdych drzwi, wybór najtańszej trasy
{
    const int start = p_.cell[i];
    float bestCost = kInf;
    int bestExit = -1;
    std::vector<int> bestPath;

    AStar::ExtraCost congestion = nullptr;
    if (withCongestion)
    {
        congestion = [this, i](int cell) // koszt komórki zajętej przez innego pasażera
            {
                const int o = occupant_[cell];
                return (o != -1 && o != i) ? params_.congestionPenalty : 0.0f;
            };
    }

    const auto& exits = cabin_.exits();
    for (int e = 0; e < static_cast<int>(exits.size()); ++e) 
    {
        float cost = 0.0f;
        if (astar_.findPath(cabin_, start, exits[e].cell, pathBuffer_, &cost, congestion) && cost < bestCost) 
        {
            bestCost = cost; // najtańsze drzwi do tej pory
            bestExit = e;
            bestPath = pathBuffer_;
        }
    }
    if (bestExit < 0)
        return false;

    if (!withCongestion && time_ == 0.0)
        stats_.initialRouteCost += bestCost;

    p_.exit[i] = bestExit;
    p_.path[i] = std::move(bestPath);
    p_.pathPos[i] = 0;
    p_.relocateUntil[i] = -1;
    return true;
}

void Deplaning::computeDistanceFields() // Dijkstra od drzwi: koszt drogi z każdej komórki
{
    const auto& exits = cabin_.exits();
    const int n = cabin_.cellCount();
    distField_.assign(exits.size(), std::vector<float>(n, kInf));

    using Entry = std::pair<float, int>;
    for (std::size_t e = 0; e < exits.size(); ++e) 
    {
        std::vector<float>& dist = distField_[e];
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
        dist[exits[e].cell] = 0.0f;
        open.push({ 0.0f, exits[e].cell });
        while (!open.empty()) 
        {
            const auto [d, u] = open.top();
            open.pop();
            if (d > dist[u])
                continue; // nieaktualny wpis kolejki
            cabin_.forEachNeighbor(u, [&](int v, float) 
                {
                if (cabin_.type(v) == CellType::Exit)
                    return;
                const float nd = d + cabin_.moveCost(v, u); // koszt od sąsiada do komórki (droga DO drzwi)
                if (nd < dist[v]) 
                {
                    dist[v] = nd;
                    open.push({ nd, v });
                }
                });
        }
    }
}

void Deplaning::step(double dtSeconds) 
{
    if (finished())
        return;
    const float dt = static_cast<float>(dtSeconds);
    time_ += dtSeconds;

    order_.clear();
    for (int i = 0; i < static_cast<int>(p_.size()); ++i)
        if (p_.phase[i] != Phase::Exited)
            order_.push_back(i);
    auto key = [this](int i) 
        {
        const int c = p_.next[i] != -1 ? p_.next[i] : p_.cell[i];
        return p_.exit[i] >= 0 ? distanceToExit(p_.exit[i], c) : kInf;
        };
    std::sort(order_.begin(), order_.end(), [&](int a, int b) // kolejność aktualizacji: od najbliższych drzwi
        {
        const float ka = key(a), kb = key(b);
        return ka != kb ? ka < kb : a < b; // remis: mniejszy numer pasażera
        });

    for (int i : order_)
        update(i, dt);

    stats_.maxInAisle = std::max(stats_.maxInAisle, inAisle_);
    if (finished() && stats_.evacuationTime < 0.0)
        stats_.evacuationTime = time_;
}

void Deplaning::update(int i, float dt) 
{
    switch (p_.phase[i]) 
    {
    case Phase::Seated:
        if (time_ >= p_.standUpTime[i]) // czeka na swój czas wstania
            p_.phase[i] = Phase::Moving;
        return;

    case Phase::Luggage:
        p_.luggageLeft[i] -= dt; // odliczanie wyjmowania bagażu
        if (p_.luggageLeft[i] <= 0.0f) 
        {
            p_.luggageDone[i] = 1;
            p_.phase[i] = Phase::Moving;
        }
        return;

    case Phase::Moving:
        if (p_.next[i] != -1) 
        {
            p_.progress[i] += dt / p_.moveDuration[i]; // postęp przejścia między komórkami
            if (p_.progress[i] >= 1.0f)
                arrive(i);
        }
        else 
        {
            tryAdvance(i, dt); // stoi w komórce: ruch albo czekanie
        }
        return;

    case Phase::Exited:
        return;
    }
}

int Deplaning::nextOnPath(int i) const 
{
    const auto& path = p_.path[i];
    const int pos = p_.pathPos[i] + 1;
    return pos < static_cast<int>(path.size()) ? path[pos] : -1;
}
 
void Deplaning::tryAdvance(int i, float dt)  // ruch albo czekanie i reguły zatorów
{
    const int here = p_.cell[i];
    const int next = nextOnPath(i);
    if (next == -1) 
    {
        p_.waitTime[i] += dt;
        return;
    }

    const bool enteringAisle = cabin_.type(next) == CellType::Aisle && cabin_.type(here) == CellType::Seat;
    const bool aisleFull = enteringAisle && params_.maxInAisle > 0 && inAisle_ >= params_.maxInAisle; // limit osób w korytarzu
     
    const int blocker = occupant_[next];
    if (blocker == -1 && !aisleFull) 
    {
        startMove(i, next); // komórka wolna: ruch
        return;
    }

    p_.waitTime[i] += dt; // komórka zajęta: czekanie
    p_.totalWait[i] += dt;
    if (aisleFull)
        return; // pełny korytarz: tylko czekanie

    if (params_.resolveDeadlocks && p_.phase[blocker] == Phase::Moving && p_.next[blocker] == -1 
        && nextOnPath(blocker) == here)  // zakleszczenie: blokujący czeka na komórkę pasażera i
    {
        const int yielder = std::max(i, blocker); // ustępuje większy numer
        const int other = std::min(i, blocker);
        if (relocate(yielder, true, other) || relocate(other, true, yielder))
            ++stats_.deadlocks;
        return;
    }

    p_.retryTimer[i] += dt; // reguły najwyżej raz na próg czekania
    if (p_.retryTimer[i] < params_.waitThreshold)
        return;
    p_.retryTimer[i] = 0.0f;

    if (params_.dynamicReplan && cabin_.exits().size() > 1 && cabin_.type(here) != CellType::Seat) 
    {
        ++stats_.replans;
        planToBestExit(i, true); // A* z kosztem zajętych komórek
        const int newNext = nextOnPath(i);
        if (newNext != -1 && occupant_[newNext] == -1)
            return; // nowa trasa jest wolna
    }
    if (params_.relocation)
        relocate(i, false, -1); // najbliższe wolne miejsce
}

void Deplaning::startMove(int i, int to) 
{
    const int from = p_.cell[i];
    p_.next[i] = to;
    occupant_[to] = i; // rezerwacja komórki docelowej
    p_.progress[i] = 0.0f;
    p_.waitTime[i] = 0.0f;
    p_.retryTimer[i] = 0.0f;

    const bool inRow = cabin_.type(from) == CellType::Seat || cabin_.type(to) == CellType::Seat;
    const float speed = p_.speed[i] * (inRow ? params_.seatSpeedFactor : 1.0f); // w rzędzie foteli wolniej
    const float distance = glm::length(cabin_.center(to) - cabin_.center(from));
    p_.moveDuration[i] = std::max(distance / speed, 0.05f); // nigdy zero, bo przez nią dzielimy

    if (cabin_.type(to) == CellType::Aisle && cabin_.type(from) != CellType::Aisle)
        ++inAisle_;
}

void Deplaning::arrive(int i) 
{
    const int from = p_.cell[i];
    const int to = p_.next[i];
    occupant_[from] = -1; // zwolnienie poprzedniej komórki
    p_.cell[i] = to;
    p_.next[i] = -1;
    p_.progress[i] = 0.0f;
    ++p_.pathPos[i];

    if (cabin_.type(from) == CellType::Aisle && cabin_.type(to) != CellType::Aisle)
        --inAisle_;
    if (p_.relocateUntil[i] >= 0 && p_.pathPos[i] >= p_.relocateUntil[i])
        p_.relocateUntil[i] = -1;

    if (cabin_.type(to) == CellType::Exit) 
    {
        p_.phase[i] = Phase::Exited; // pasażer opuścił samolot
        occupant_[to] = -1;
        p_.exitTime[i] = static_cast<float>(time_);
        ++stats_.perExit[p_.exit[i]];
        ++stats_.exited;
        --remaining_;
        return;
    }

    if (cabin_.type(to) == CellType::Aisle && p_.hasLuggage[i] && !p_.luggageDone[i]) 
    {
        p_.phase[i] = Phase::Luggage; // pierwsze wejście do korytarza z bagażem
        p_.luggageLeft[i] = p_.luggageTime[i];
    }
}

bool Deplaning::relocate(int i, bool allowBackwards, int avoidPathOf) // BFS do wolnej komórki, potem A* do tych samych drzwi
{
    if (p_.next[i] != -1 || p_.exit[i] < 0)
        return false;

    const int n = cabin_.cellCount();
    if (static_cast<int>(bfsSeen_.size()) != n) 
    {
        bfsSeen_.assign(n, 0);
        bfsParent_.assign(n, -1);
        bfsDepth_.assign(n, 0);
        bfsStamp_ = 0;
    }
    ++bfsStamp_;

    const int start = p_.cell[i];
    const float startDist = distanceToExit(p_.exit[i], start);

    auto onOtherPath = [&](int cell) 
    {
        if (avoidPathOf < 0)
            return false;
        const auto& path = p_.path[avoidPathOf];
        return std::find(path.begin() + p_.pathPos[avoidPathOf], path.end(), cell) != path.end();
    };

    bfsQueue_.clear();
    bfsQueue_.push_back(start);
    bfsSeen_[start] = bfsStamp_;
    bfsParent_[start] = -1;
    bfsDepth_[start] = 0;

    int target = -1;
    for (std::size_t head = 0; head < bfsQueue_.size() && target == -1; ++head) 
    {
        const int u = bfsQueue_[head];
        if (bfsDepth_[u] >= params_.relocationRadius) // ograniczony zasięg (domyślnie 12)
            continue;
        cabin_.forEachNeighbor(u, [&](int v, float) 
            {
            if (target != -1 || bfsSeen_[v] == bfsStamp_)
                return;
            if (occupant_[v] != -1 || cabin_.type(v) == CellType::Exit) // tylko przez wolne komórki, nie przez wyjścia
                return;
            bfsSeen_[v] = bfsStamp_;
            bfsParent_[v] = u;
            bfsDepth_[v] = bfsDepth_[u] + 1;
            bfsQueue_.push_back(v);

            const bool ok = allowBackwards ? !onOtherPath(v) // zakleszczenie: nie na trasę drugiej osoby
                : distanceToExit(p_.exit[i], v) < startDist - 0.01f; // zwykły zator: tylko bliżej drzwi
            if (ok)
                target = v;
            });
    }
    if (target == -1)
        return false;

    std::vector<int> path;
    for (int c = target; c != -1; c = bfsParent_[c])
        path.push_back(c);
    std::reverse(path.begin(), path.end());
    const int relocateEnd = static_cast<int>(path.size()) - 1;

    if (!astar_.findPath(cabin_, target, cabin_.exits()[p_.exit[i]].cell, pathBuffer_))
        return false;
    path.insert(path.end(), pathBuffer_.begin() + 1, pathBuffer_.end());

    p_.path[i] = std::move(path);
    p_.pathPos[i] = 0;
    p_.relocateUntil[i] = relocateEnd;
    p_.retryTimer[i] = 0.0f;
    ++stats_.relocations;
    return true;
}

glm::vec2 Deplaning::position(int i) const 
{
    const glm::vec2 a = cabin_.center(p_.cell[i]);
    if (p_.next[i] == -1)
        return a;
    return glm::mix(a, cabin_.center(p_.next[i]), p_.progress[i]);
}

glm::vec2 Deplaning::direction(int i) const 
{
    if (p_.next[i] == -1)
        return glm::vec2(0.0f);
    const glm::vec2 d = cabin_.center(p_.next[i]) - cabin_.center(p_.cell[i]);
    const float len = glm::length(d);
    return len > 1e-4f ? d / len : glm::vec2(0.0f);
}
    