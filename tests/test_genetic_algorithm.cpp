#include "GeneticAlgorithm.h"
#include "TestSupport.h"
#include <limits>

namespace GA = GeneticAlgorithm;

int main() {
    std::mt19937 generator(42);
    auto population = GA::initializePopulation(generator);
    GA::validatePopulation(population);
    for (const auto& chromosome : population) {
        for (const auto& row : chromosome) {
            for (double gene : row) check(gene >= -12.8 && gene <= 12.7, "Faixa inicial");
        }
    }
    std::mt19937 repeated(42);
    check(population == GA::initializePopulation(repeated), "Semente inicial");
    expectError([&] { GA::initializePopulation(generator, 1, 1); });
    expectError([&] { GA::initializePopulation(generator, 2, 1); });
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    expectError([&] { GA::initializePopulation(generator, nan, 1); });
    expectError([&] { GA::initializePopulation(generator, 0, infinity); });
    expectError([&] { GA::validatePopulation({}); });
    auto malformed = population;
    malformed[0][0].clear();
    expectError([&] { GA::validatePopulation(malformed); });
    auto fitness = GA::evaluatePopulation(population, [](const auto& people, auto duration) {
        check(people.size() == 100, "Populacao enviada");
        check(duration.count() == 300, "Tempo simulado");
        return GA::Fitness(people.size(), 0.0);
    });
    check(fitness == GA::Fitness(100, 0), "Zero e valido");
    expectError([&] { GA::evaluatePopulation(population, {}); });
    expectError([&] {
        GA::evaluatePopulation(population, [](const auto&, auto) { return GA::Fitness{}; });
    });
    for (double invalid : {-1.0, infinity, nan}) {
        fitness[0] = invalid;
        expectError([&] { GA::validateFitness(fitness); });
    }
}
