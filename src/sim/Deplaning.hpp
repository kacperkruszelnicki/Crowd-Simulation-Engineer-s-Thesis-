#pragma once
#include "sim/AStar.hpp"
#include "sim/Cabin.hpp"
#include <glm/glm.hpp>
#include <cstdint>
#include <random>
#include <vector>

// Symulacja wysiadania: tworzenie pasażerów (ziarno -> powtarzalny przebieg),
// krok symulacji (aktualizacja po kolei od najbliższych drzwi), rezerwacja komórek,
// reguły zatorów (zakleszczenia, ponowne A*, wolne miejsce) i statystyki.

enum class Phase : unsigned char { Seated, Moving, Luggage, Exited };

struct DeplaningParams {
    float loadFactor = 0.9f;           
    float standUpMin = 0.5f;           
    float standUpMax = 6.0f;
    float luggageProbability = 0.6f;   
    float luggageMin = 5.0f;           
    float luggageMax = 12.0f;
    float walkSpeedMin = 0.8f;         
    float walkSpeedMax = 1.2f;
    float seatSpeedFactor = 0.5f;      

    float waitThreshold = 3.0f;        
    float congestionPenalty = 3.0f;    
    int maxInAisle = 0;
    int relocationRadius = 12;         

    bool dynamicReplan = true;         
    bool relocation = true;            
    bool resolveDeadlocks = true;      
};

struct DeplaningStats {
    int total = 0;
    int exited = 0;
    std::vector<int> perExit;          
    double evacuationTime = -1.0;      
    int replans = 0;
    int relocations = 0;
    int deadlocks = 0;
    int maxInAisle = 0;
    double initialRouteCost = 0.0;
};

struct Passengers {
    std::vector<int> seat;             
    std::vector<int> cell;             
    std::vector<int> next;             
    std::vector<int> exit;             
    std::vector<std::vector<int>> path;   
    std::vector<int> pathPos;          
    std::vector<int> relocateUntil;    
    std::vector<Phase> phase;
    std::vector<float> progress;       
    std::vector<float> moveDuration;   
    std::vector<float> speed;          
    std::vector<float> standUpTime;    
    std::vector<float> luggageTime;    
    std::vector<float> luggageLeft;
    std::vector<float> waitTime;       
    std::vector<float> retryTimer;     
    std::vector<float> totalWait;      
    std::vector<float> exitTime;       
    std::vector<unsigned char> hasLuggage;
    std::vector<unsigned char> luggageDone;

    std::size_t size() const { return seat.size(); }
};

class Deplaning
{
public:
    void reset(const CabinConfig& cabinConfig, std::uint32_t seed);
    void step(double dt);

    bool finished() const { return remaining_ == 0; }
    int remaining() const { return remaining_; }
    double time() const { return time_; }

    const Cabin& cabin() const { return cabin_; }
    const Passengers& passengers() const { return p_; }
    DeplaningParams& params() { return params_; }
    const DeplaningStats& stats() const { return stats_; }
    const AStarStats& astarStats() const { return astar_.stats(); }
    AStar& astar() { return astar_; }
    int occupant(int cell) const { return occupant_[cell]; }
    int inAisle() const { return inAisle_; }

    glm::vec2 position(int i) const;
    glm::vec2 direction(int i) const;
    bool isWaiting(int i) const { return p_.phase[i] == Phase::Moving && p_.waitTime[i] > 0.4f; }
    bool isRelocating(int i) const { return p_.relocateUntil[i] >= 0; }

private:
    void update(int i, float dt);
    void tryAdvance(int i, float dt);
    void startMove(int i, int to);
    void arrive(int i);
    int nextOnPath(int i) const;

    bool planToBestExit(int i, bool withCongestion);
    bool relocate(int i, bool allowBackwards, int avoidPathOf);
    void computeDistanceFields();
    float distanceToExit(int exitIndex, int cell) const { return distField_[exitIndex][cell]; }

    Cabin cabin_;
    AStar astar_;
    DeplaningParams params_;
    DeplaningStats stats_;
    Passengers p_;

    std::vector<int> occupant_;                    
    std::vector<std::vector<float>> distField_;    
    std::vector<int> order_;                      
    std::vector<int> pathBuffer_;

    std::vector<int> bfsParent_;
    std::vector<int> bfsDepth_;
    std::vector<unsigned> bfsSeen_;
    std::vector<int> bfsQueue_;
    unsigned bfsStamp_ = 0;

    double time_ = 0.0;
    int remaining_ = 0;
    int inAisle_ = 0;
};