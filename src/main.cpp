#include "App.hpp"
#include "benchmark/Benchmark.hpp"

#include <SDL3/SDL_main.h>  

#include <cstdlib>
#include <string>
#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {

    if (argc > 1 && std::string(argv[1]) == "--benchmark")
    {
        std::cout << "Seria pomiarów..." << std::endl;
        const BenchmarkSummary s = runDeplaningBenchmark(RESULTS_DIR "benchmark.csv");
        std::cout << "Symulacji: " << s.runs << ", nieukończonych: " << s.unfinished << ", czas: " << s.wallSeconds << " s" << std::endl;
        std::cout << "Zapisano: " << s.csvPath << std::endl;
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