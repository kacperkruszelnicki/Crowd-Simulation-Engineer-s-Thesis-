#pragma once
#include <string>

struct BenchmarkSummary {
    int runs = 0;
    int unfinished = 0;        
    double wallSeconds = 0.0;  
    std::string csvPath;
};

BenchmarkSummary runDeplaningBenchmark(const std::string& csvPath, int seeds = 5);

