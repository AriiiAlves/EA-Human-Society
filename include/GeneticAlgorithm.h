#ifndef EA_HUMAN_SOCIETY_GENETIC_ALGORITHM_H
#define EA_HUMAN_SOCIETY_GENETIC_ALGORITHM_H

#include <chrono>
#include <functional>
#include <random>
#include "Chromosome.h"

namespace GeneticAlgorithm {
inline constexpr std::size_t populationSize = 100;
inline constexpr std::size_t eliteCount = 2;
inline constexpr std::size_t parentPairs = (populationSize - eliteCount) / 2;
inline constexpr std::chrono::seconds evaluationDuration{300};
inline constexpr double mutationProbability = 1.0 / geneCount;

using Population = std::vector<Chromosome>;
using Fitness = std::vector<double>;

// O avaliador reinicia o episodio, simula a populacao inteira e retorna os
// pontos de vida na mesma ordem. A duracao e simulada, nunca uma espera real.
using Evaluator = std::function<Fitness(const Population&, std::chrono::seconds)>;

void validatePopulation(const Population& population);
void validateFitness(const Fitness& fitness);

// Faixa efetiva legada: pesos inteiros [-128, 127] divididos por dez.
Population initializePopulation(std::mt19937& generator,
                                double minimum = -12.8, double maximum = 12.7);
Fitness evaluatePopulation(const Population& population, const Evaluator& evaluator);
}

#endif
