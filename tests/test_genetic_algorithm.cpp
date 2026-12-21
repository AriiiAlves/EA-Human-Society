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
    Chromosome first(Action::Count, std::vector<double>(Hormone::Count, -2.0));
    Chromosome second(Action::Count, std::vector<double>(Hormone::Count, 5.0));
    const auto firstBefore = first;
    const auto secondBefore = second;
    auto children = GA::arithmeticCrossover(first, second);
    check(children[0] == children[1], "Filhos iguais antes da mutacao");
    for (const auto& row : children[0]) {
        for (double gene : row) check(gene == 1.5, "Media por gene");
    }
    check(first == firstBefore && second == secondBefore, "Pais preservados");
    first[0][0] = std::numeric_limits<double>::max();
    second[0][0] = first[0][0];
    check(GA::arithmeticCrossover(first, second)[0][0][0] == first[0][0], "Media sem overflow");
    expectError([&] { GA::arithmeticCrossover({}, second); });
    check(GA::mutationProbability == 1.0 / (Action::Count * Hormone::Count), "Probabilidade");
    const auto unmutated = children[0];
    GA::mutate(children[0], 0.0, generator);
    check(children[0] == unmutated, "Sigma zero");
    check(GA::addMutationNoise(12.7, 0.25) > 12.7, "Sem saturacao superior");
    check(GA::addMutationNoise(-12.8, -0.25) < -12.8, "Sem saturacao inferior");
    check(GA::addMutationNoise(0, 0.125) == 0.125, "Ruido fracionario");
    expectError<std::overflow_error>([&] { GA::addMutationNoise(first[0][0], first[0][0]); });
    for (double invalidSigma : {-1.0, nan, infinity}) {
        expectError([&] { GA::mutate(children[0], invalidSigma, generator); });
    }
    std::mt19937 mutationA(123), mutationB(123);
    GA::mutate(children[0], 0.3, mutationA);
    GA::mutate(children[1], 0.3, mutationB);
    check(children[0] == children[1], "Mutacao reproduzivel");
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
    // A ordem original resolve empates mesmo se os participantes vierem invertidos.
    fitness.assign(100, 1.0);
    fitness[99] = 3.0;
    fitness[40] = 2.0;
    check(GA::selectElites(fitness) == std::array<std::size_t, 2>{99, 40}, "Elites");
    check(GA::tournamentWinner(fitness, {99, 0, 40}) == 99, "Vencedor");
    check(GA::tournamentWinner(fitness, {10, 9, 8}) == 8, "Empate torneio");
    // Cada indice, incluindo extremos e elites, pode vencer um torneio.
    for (std::size_t i = 0; i < 100; ++i) {
        fitness.assign(100, 0.0);
        fitness[i] = 1;
        check(GA::tournamentWinner(fitness, {i, (i + 1) % 100, (i + 2) % 100}) == i,
              "Elegibilidade");
        const auto participants = GA::sampleTournament(generator);
        check(participants[0] < 100 && participants[1] < 100 && participants[2] < 100,
              "Indices do sorteio");
        check(participants[0] != participants[1] && participants[0] != participants[2] &&
              participants[1] != participants[2], "Sem reposicao");
    }
    fitness.assign(100, 0.0);
    check(GA::selectElites(fitness) == std::array<std::size_t, 2>{0, 1}, "Empate elites");
    expectError([&] { GA::tournamentWinner(fitness, {0, 0, 1}); });
    expectError([&] { GA::tournamentWinner(fitness, {0, 1, 100}); });
    for (double invalid : {-1.0, infinity, nan}) {
        fitness[0] = invalid;
        expectError([&] { GA::validateFitness(fitness); });
    }
}
