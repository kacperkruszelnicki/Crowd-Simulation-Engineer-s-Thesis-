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

    const std::vector<ExitSet> kExitSets = {
        {"L1",          true,  false, false, false, false, false},
        {"L1+L2",       true,  false, true,  false, false, false},
        {"L1+L2+LW+RW", true,  false, true,  false, true,  true },
        {"wszystkie_6", true,  true,  true,  true,  true,  true },
    };

    const std::vector<RuleSet> kRuleSets = {
        {"pelne",           true,  true,  true },
        {"bez_zakleszczen", true,  true,  false},
        {"tylko_astar",     true,  false, false},
        {"brak",            false, false, false},
    };

    // Jedna konfiguracja przebiegu. Wartości domyślne = konfiguracja bazowa.
    struct Setup {
        const char* experiment = "";
        int exitSet = 1;                 // L1+L2
        float luggage = 0.6f;
        int ruleSet = 0;                 // pelne
        int maxInAisle = 0;              // 0 = bez limitu
        float waitThreshold = 3.0f;
        float congestionPenalty = 3.0f;
        Heuristic heuristic = Heuristic::Euclidean;
        float loadFactor = 0.9f;
        int rows = 30;
        int seatsPerSide = 3;
    };

    constexpr double kTimeLimit = 1800.0;   // [s] symulacji – zabezpieczenie przed nieskończonym czekaniem
    constexpr double kDt = 1.0 / 60.0;      // ten sam krok co w oknie
}

BenchmarkSummary runDeplaningBenchmark(const std::string& csvPath, int seeds, const std::string& which) {
    const auto wall0 = std::chrono::steady_clock::now();
    BenchmarkSummary summary;
    summary.csvPath = csvPath;

    std::filesystem::create_directories(std::filesystem::path(csvPath).parent_path());
    std::ofstream csv(csvPath);
    csv << "eksperyment,wyjscia,bagaz,reguly,limit_korytarza,prog_czekania_s,koszt_tloku_m,heurystyka,"
        "zapelnienie,rzedy,fotele_na_strone,seed,pasazerowie,czas_ewakuacji_s,ukonczono,"
        "astar_wywolania,astar_rozwiniete,astar_ms,sredni_koszt_trasy_m,przeplanowania,relokacje,"
        "zakleszczenia,max_w_korytarzu,sredni_czas_czekania_s,kroki,czas_obliczen_ms,ms_na_krok\n";

    auto runOne = [&](const Setup& su, int seed) {
        const ExitSet& ex = kExitSets[su.exitSet];
        const RuleSet& rules = kRuleSets[su.ruleSet];

        CabinConfig cabin;
        cabin.rows = su.rows;
        cabin.seatsPerSide = su.seatsPerSide;
        cabin.exitFrontLeft = ex.l1;  cabin.exitFrontRight = ex.r1;
        cabin.exitRearLeft = ex.l2;   cabin.exitRearRight = ex.r2;
        cabin.exitWingLeft = ex.lw;   cabin.exitWingRight = ex.rw;
        if (cabin.wingExitAfterRow >= cabin.rows)       
            cabin.wingExitAfterRow = cabin.rows / 2;

        Deplaning sim;
        DeplaningParams& prm = sim.params();
        prm.luggageProbability = su.luggage;
        prm.dynamicReplan = rules.replan;
        prm.relocation = rules.relocation;
        prm.resolveDeadlocks = rules.deadlocks;
        prm.maxInAisle = su.maxInAisle;
        prm.waitThreshold = su.waitThreshold;
        prm.congestionPenalty = su.congestionPenalty;
        prm.loadFactor = su.loadFactor;
        sim.astar().heuristic = su.heuristic;  

        const auto t0 = std::chrono::steady_clock::now();
        sim.reset(cabin, static_cast<std::uint32_t>(seed));
        long long steps = 0;
        while (!sim.finished() && sim.time() < kTimeLimit) {
            sim.step(kDt);
            ++steps;
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();

        const auto& s = sim.stats();
        const auto& a = sim.astarStats();
        double waitSum = 0.0;
        for (float w : sim.passengers().totalWait)
            waitSum += w;
        const double meanWait = s.total > 0 ? waitSum / s.total : 0.0;
        const double meanRoute = s.total > 0 ? s.initialRouteCost / s.total : 0.0;

        csv << su.experiment << ',' << ex.name << ',' << su.luggage << ',' << rules.name << ','
            << su.maxInAisle << ',' << su.waitThreshold << ',' << su.congestionPenalty << ','
            << heuristicName(su.heuristic) << ',' << su.loadFactor << ',' << su.rows << ','
            << su.seatsPerSide << ',' << seed << ',' << s.total << ','
            << (sim.finished() ? s.evacuationTime : sim.time()) << ',' << (sim.finished() ? 1 : 0) << ','
            << a.calls << ',' << a.expansions << ',' << a.milliseconds << ',' << meanRoute << ','
            << s.replans << ',' << s.relocations << ',' << s.deadlocks << ',' << s.maxInAisle << ','
            << meanWait << ',' << steps << ',' << ms << ',' << (steps > 0 ? ms / steps : 0.0) << '\n';

        ++summary.runs;
        if (!sim.finished())
            ++summary.unfinished;
        };

    auto runAllSeeds = [&](const Setup& su) {
        for (int seed = 1; seed <= seeds; ++seed)
            runOne(su, seed);
        };
    auto wanted = [&](const char* name) { return which == "all" || which == name; };

    // E1: drzwi x bagaż (pełne reguły).
    if (wanted("E1"))
        for (int e = 0; e < static_cast<int>(kExitSets.size()); ++e)
            for (float luggage : { 0.0f, 0.3f, 0.6f, 0.9f }) {
                Setup su; su.experiment = "E1"; su.exitSet = e; su.luggage = luggage;
                runAllSeeds(su);
            }

    // E2: zestawy reguł (bagaż 0.6, L1+L2 i wszystkie 6 drzwi). "pelne" też, żeby E2 był kompletny.
    if (wanted("E2"))
        for (int r = 0; r < static_cast<int>(kRuleSets.size()); ++r)
            for (int e : { 1, 3 }) {
                Setup su; su.experiment = "E2"; su.ruleSet = r; su.exitSet = e;
                runAllSeeds(su);
            }

    // E3: limit osób w korytarzu (0 = bez limitu).
    if (wanted("E3"))
        for (int limit : { 0, 5, 10, 15, 20, 25 }) {
            Setup su; su.experiment = "E3"; su.maxInAisle = limit;
            runAllSeeds(su);
        }

    // E4: wrażliwość – zmieniamy jeden parametr naraz, drugi zostaje bazowy.
    if (wanted("E4")) {
        for (float threshold : { 1.0f, 3.0f, 5.0f, 10.0f }) {
            Setup su; su.experiment = "E4_prog"; su.waitThreshold = threshold;
            runAllSeeds(su);
        }
        for (float penalty : { 0.0f, 1.0f, 3.0f, 6.0f }) {
            Setup su; su.experiment = "E4_koszt"; su.congestionPenalty = penalty;
            runAllSeeds(su);
        }
    }

    // E5: heurystyki A*.
    if (wanted("E5"))
        for (Heuristic h : { Heuristic::Zero, Heuristic::Euclidean, Heuristic::Manhattan, Heuristic::Weighted }) {
            Setup su; su.experiment = "E5"; su.heuristic = h;
            runAllSeeds(su);
        }

    // E6: zapełnienie samolotu.
    if (wanted("E6"))
        for (float load : { 0.5f, 0.7f, 0.9f, 1.0f }) {
            Setup su; su.experiment = "E6"; su.loadFactor = load;
            runAllSeeds(su);
        }

    // E7: wydajność – rozmiar kabiny, pełny samolot, wszystkie drzwi.
    if (wanted("E7"))
        for (int perSide : { 3, 4 })
            for (int rows : { 15, 30, 45, 60 }) {
                Setup su; su.experiment = "E7"; su.rows = rows; su.seatsPerSide = perSide;
                su.loadFactor = 1.0f; su.exitSet = 3;
                runAllSeeds(su);
            }

    summary.wallSeconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - wall0).count();
    return summary;
}