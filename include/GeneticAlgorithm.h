#ifndef EA_HUMAN_SOCIETY_GENETIC_ALGORITHM_H
#define EA_HUMAN_SOCIETY_GENETIC_ALGORITHM_H

#include <chrono>
#include <array>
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

// Empates favorecem o indice original menor; toda a populacao e elegivel.
std::array<std::size_t, eliteCount> selectElites(const Fitness& fitness);
std::array<std::size_t, 3> sampleTournament(std::mt19937& generator);
std::size_t tournamentWinner(const Fitness& fitness,
                            const std::array<std::size_t, 3>& participants);
std::size_t selectParent(const Fitness& fitness, std::mt19937& generator);

// Os dois filhos sao iguais antes da mutacao; os pais permanecem intactos.
std::array<Chromosome, 2> arithmeticCrossover(const Chromosome& first, const Chromosome& second);
void validateSigma(double sigma);
// Operacao deterministica usada pela mutacao; nao limita a faixa dos genes.
double addMutationNoise(double gene, double noise);
void mutate(Chromosome& chromosome, double sigma, std::mt19937& generator);
}

#endif
