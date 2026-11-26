#include "benchmark/Benchmark.hpp"
#include "sim/Deplaning.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {
    struct ExitSet {
        const char* name;
        bool l1, r1, l2, r2, lw, rw;
    };

    struct RuleSet {
        const char* name;
        bool replan, relocation, deadlocks;
    };

    constexpr double kTimeLimit = 1800.0;
}

BenchmarkSummary runDeplaningBenchmark(const std::string& csvPath, int seeds) {
    const auto wall0 = std::chrono::steady_clock::now();
    BenchmarkSummary summary;
    summary.csvPath = csvPath;

    std::filesystem::create_directories(std::filesystem::path(csvPath).parent_path());
    std::ofstream csv(csvPath);
    csv << "wyjscia,bagaz,reguly,seed,pasazerowie,czas_ewakuacji_s,ukonczono,"
        "astar_wywolania,astar_ms,przeplanowania,relokacje,zakleszczenia,"
        "max_w_korytarzu,sredni_czas_czekania_s,czas_obliczen_ms\n";

    const std::vector<ExitSet> exitSets = {
        {"L1",          true,  false, false, false, false, false},
        {"L1+L2",       true,  false, true,  false, false, false},
        {"L1+L2+LW+RW", true,  false, true,  false, true,  true },
        {"wszystkie_6", true,  true,  true,  true,  true,  true },
    };
    const std::vector<float> luggageLevels = { 0.0f, 0.3f, 0.6f, 0.9f };
    const std::vector<RuleSet> ruleSets = {
        {"pelne",           true,  true,  true },
        {"bez_zakleszczen", true,  true,  false},
        {"tylko_astar",     true,  false, false},
        {"brak",            false, false, false},
    };

    auto runOne = [&](const ExitSet& ex, float luggage, const RuleSet& rules, int seed) {
        CabinConfig cabin;
        cabin.exitFrontLeft = ex.l1;  cabin.exitFrontRight = ex.r1;
        cabin.exitRearLeft = ex.l2;   cabin.exitRearRight = ex.r2;
        cabin.exitWingLeft = ex.lw;   cabin.exitWingRight = ex.rw;

        Deplaning sim;
        sim.params().luggageProbability = luggage;
        sim.params().dynamicReplan = rules.replan;
        sim.params().relocation = rules.relocation;
        sim.params().resolveDeadlocks = rules.deadlocks;

        const auto t0 = std::chrono::steady_clock::now();
        sim.reset(cabin, static_cast<std::uint32_t>(seed));
        while (!sim.finished() && sim.time() < kTimeLimit)
            sim.step(1.0 / 60.0);
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

        const auto& s = sim.stats();
        const auto& a = sim.astarStats();
        double waitSum = 0.0;
        for (float w : sim.passengers().totalWait)
            waitSum += w;
        const double meanWait = s.total > 0 ? waitSum / s.total : 0.0;

        csv << ex.name << ',' << luggage << ',' << rules.name << ',' << seed << ',' << s.total << ','
            << (sim.finished() ? s.evacuationTime : sim.time()) << ',' << (sim.finished() ? 1 : 0) << ','
            << a.calls << ',' << a.milliseconds << ',' << s.replans << ',' << s.relocations << ','
            << s.deadlocks << ',' << s.maxInAisle << ',' << meanWait << ',' << ms << '\n';

        ++summary.runs;
        if (!sim.finished())
            ++summary.unfinished;
        };

    for (const auto& ex : exitSets)
        for (float luggage : luggageLevels)
            for (int seed = 1; seed <= seeds; ++seed)
                runOne(ex, luggage, ruleSets[0], seed);

    for (std::size_t r = 1; r < ruleSets.size(); ++r)
        for (int e : {1, 3})
            for (int seed = 1; seed <= seeds; ++seed)
                runOne(exitSets[e], 0.6f, ruleSets[r], seed);

    summary.wallSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - wall0).count();
    return summary;
}