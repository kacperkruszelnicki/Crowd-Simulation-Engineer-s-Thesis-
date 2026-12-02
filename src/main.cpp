#include "App.hpp"
#include "benchmark/Benchmark.hpp"

#include <SDL3/SDL_main.h>  

#include <cstdlib>
#include <string>
#include <exception>
#include <iostream>

// Punkt wejścia programu.
//   bez argumentów                    - okno z symulacją wysiadania z samolotu,
//   --benchmark [E1..E7|all] [ziarna] - seria pomiarów bez okna, wyniki w results/,
//   --zrzut t                         - symulacja do chwili t [s], zrzut do figures/ i koniec.

int main(int argc, char* argv[]) {

    if (argc > 1 && std::string(argv[1]) == "--benchmark")
    {
        const std::string which = argc > 2 ? argv[2] : "all";
        const int seeds = argc > 3 ? std::atoi(argv[3]) : 10;
        std::cout << "Seria pomiarów " << which << ", ziaren: " << seeds << "..." << std::endl;
        const BenchmarkSummary s = runDeplaningBenchmark(RESULTS_DIR "benchmark_" + which + ".csv", seeds, which);
        std::cout << "Symulacji: " << s.runs << ", nieukończonych: " << s.unfinished << ", czas: " << s.wallSeconds << " s" << std::endl;
        std::cout << "Zapisano: " << s.csvPath << std::endl;
        return 0;  
    }

    double screenshotAt = -1.0;
    if (argc > 2 && std::string(argv[1]) == "--zrzut")
        screenshotAt = std::atof(argv[2]);

    try
    {
        App app(screenshotAt);
        app.run();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Blad: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}