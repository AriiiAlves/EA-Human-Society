#include "GeneticAlgorithm.h"

namespace GeneticAlgorithm {
void validatePopulation(const Population& population) {
    if (population.size() != populationSize) {
        throw std::invalid_argument("A populacao deve conter 100 individuos");
    }
    for (const auto& chromosome : population) validateChromosome(chromosome);
}

void validateFitness(const Fitness& fitness) {
    if (fitness.size() != populationSize) {
        throw std::invalid_argument("E necessario um fitness por individuo");
    }
    for (double value : fitness) {
        if (!std::isfinite(value) || value < 0.0) {
            throw std::invalid_argument("Fitness deve ser finito e nao negativo");
        }
    }
}

Population initializePopulation(std::mt19937& generator, double minimum, double maximum) {
    // A largura tambem precisa ser representavel para o sorteio uniforme.
    if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
        minimum >= maximum || !std::isfinite(maximum - minimum)) {
        throw std::invalid_argument("Intervalo inicial invalido");
    }
    std::uniform_real_distribution<double> weight(minimum, maximum);
    Population population(populationSize,
                          Chromosome(Action::Count, std::vector<double>(Hormone::Count)));
    for (auto& chromosome : population) {
        for (auto& row : chromosome) {
            for (double& gene : row) gene = weight(generator);
        }
    }
    validatePopulation(population);
    return population;
}

Fitness evaluatePopulation(const Population& population, const Evaluator& evaluator) {
    validatePopulation(population);
    if (!evaluator) throw std::invalid_argument("Avaliador ausente");
    // Cada chamada retorna dados novos; zero e uma avaliacao valida.
    Fitness fitness = evaluator(population, evaluationDuration);
    validateFitness(fitness);
    return fitness;
}
}
