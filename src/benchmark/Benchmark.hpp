#pragma once
#include <string>

// Tryb pomiarowy: eksperymenty E1-E7, każda konfiguracja dla ziaren 1..N,
// symulacja bez rysowania z krokiem 1/60 s, jeden wiersz CSV (27 kolumn) na przebieg.

struct BenchmarkSummary {
    int runs = 0;
    int unfinished = 0;
    double wallSeconds = 0.0;
    std::string csvPath;
};

BenchmarkSummary runDeplaningBenchmark(const std::string& csvPath, int seeds = 10,
    const std::string& which = "all");