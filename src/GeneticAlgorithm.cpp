#include "GeneticAlgorithm.h"
#include <algorithm>
#include <numeric>
#include <utility>

namespace GeneticAlgorithm {
Population nextGeneration(const Population& population, const Fitness& fitness,
                          double sigma, std::mt19937& generator) {
    validatePopulation(population);
    validateFitness(fitness);
    validateSigma(sigma);
    Population next;
    next.reserve(populationSize);
    for (auto elite : selectElites(fitness)) next.push_back(population[elite]);

    // So os filhos passam pelos operadores. A populacao dos pais fica intacta.
    for (std::size_t pair = 0; pair < parentPairs; ++pair) {
        const auto first = selectParent(fitness, generator);
        const auto second = selectParent(fitness, generator);
        auto children = arithmeticCrossover(population[first], population[second]);
        for (auto& child : children) {
            mutate(child, sigma, generator);
            next.push_back(std::move(child));
        }
    }
    return next;
}

EvolutionResult evolve(const Configuration& configuration, const Evaluator& evaluator) {
    validateSigma(configuration.sigma);
    if (!evaluator) throw std::invalid_argument("Avaliador ausente");
    std::mt19937 generator(configuration.seed);
    EvolutionResult result;
    result.population = initializePopulation(generator, configuration.initialMinimum,
                                            configuration.initialMaximum);
    for (std::size_t generation = 0;; ++generation) {
        // A proxima geracao contem somente genes. Nenhuma vida e herdada.
        result.fitness = evaluatePopulation(result.population, evaluator);
        double mean = 0.0;
        std::size_t count = 0;
        for (double value : result.fitness) {
            // Media incremental evita somar 100 pontuacoes potencialmente grandes.
            mean += (value - mean) / static_cast<double>(++count);
        }
        const double best = *std::max_element(result.fitness.begin(), result.fitness.end());
        result.history.push_back({generation, best, mean});
        if (generation == configuration.transitions) break;
        result.population = nextGeneration(result.population, result.fitness,
                                           configuration.sigma, generator);
        result.fitness.clear(); // Vazio significa pendente; zero continua sendo valido.
    }
    return result;
}

std::array<Chromosome, 2> arithmeticCrossover(const Chromosome& first, const Chromosome& second) {
    validateChromosome(first);
    validateChromosome(second);
    Chromosome child = first;
    // Goes through every row: the instinct row has PrimitiveAction::Count genes and
    // each action row has Hormone::Count. Both shapes were validated above.
    for (std::size_t row = 0; row < child.size(); ++row) {
        for (std::size_t gene = 0; gene < child[row].size(); ++gene) {
            // Dividir antes de somar evita overflow para pais grandes de mesmo sinal.
            child[row][gene] = first[row][gene] / 2.0 + second[row][gene] / 2.0;
        }
    }
    validateChromosome(child);
    return {child, child};
}

void validateSigma(double sigma) {
    if (!std::isfinite(sigma) || sigma < 0) {
        throw std::invalid_argument("Sigma deve ser finito e nao negativo");
    }
}

double addMutationNoise(double gene, double noise) {
    if (!std::isfinite(gene) || !std::isfinite(noise) || !std::isfinite(gene + noise)) {
        throw std::overflow_error("Mutacao produziu valor nao finito");
    }
    return gene + noise;
}

void mutate(Chromosome& chromosome, double sigma, std::mt19937& generator) {
    validateChromosome(chromosome);
    validateSigma(sigma);
    // normal_distribution exige desvio padrao positivo.
    if (sigma == 0.0) return;
    std::bernoulli_distribution shouldMutate(mutationProbability);
    std::normal_distribution<double> noise(0.0, sigma);
    // A copia evita deixar um cromossomo parcialmente alterado se houver erro numerico.
    Chromosome mutated = chromosome;
    for (auto& row : mutated) {
        for (double& gene : row) {
            if (shouldMutate(generator)) gene = addMutationNoise(gene, noise(generator));
        }
    }
    chromosome = std::move(mutated);
}

std::array<std::size_t, eliteCount> selectElites(const Fitness& fitness) {
    validateFitness(fitness);
    std::array<std::size_t, populationSize> indices{};
    std::iota(indices.begin(), indices.end(), 0);
    std::stable_sort(indices.begin(), indices.end(), [&](auto first, auto second) {
        return fitness[first] > fitness[second];
    });
    return {indices[0], indices[1]};
}

std::array<std::size_t, 3> sampleTournament(std::mt19937& generator) {
    std::array<std::size_t, populationSize> candidates{};
    std::iota(candidates.begin(), candidates.end(), 0);
    // Embaralhamento parcial: tres sorteios sem reposicao, sem tentativas repetidas.
    // Um novo torneio recomeca com todos, inclusive os elites.
    for (std::size_t i = 0; i < 3; ++i) {
        std::uniform_int_distribution<std::size_t> draw(i, populationSize - 1);
        std::swap(candidates[i], candidates[draw(generator)]);
    }
    return {candidates[0], candidates[1], candidates[2]};
}

std::size_t tournamentWinner(const Fitness& fitness,
                            const std::array<std::size_t, 3>& participants) {
    validateFitness(fitness);
    for (std::size_t i = 0; i < participants.size(); ++i) {
        if (participants[i] >= populationSize) {
            throw std::invalid_argument("Participante fora da populacao");
        }
        for (std::size_t j = 0; j < i; ++j) {
            if (participants[i] == participants[j]) {
                throw std::invalid_argument("Participantes devem ser distintos");
            }
        }
    }
    auto winner = participants[0];
    for (auto candidate : participants) {
        if (fitness[candidate] > fitness[winner] ||
            (fitness[candidate] == fitness[winner] && candidate < winner)) {
            winner = candidate;
        }
    }
    return winner;
}

std::size_t selectParent(const Fitness& fitness, std::mt19937& generator) {
    return tournamentWinner(fitness, sampleTournament(generator));
}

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
    // Row 0: instinct gains. Other rows: action weights, in [minimum, maximum].
    Chromosome shape(chromosomeRows, std::vector<double>(Hormone::Count));
    shape[instinctRow].assign(PrimitiveAction::Count, 0.0);
    Population population(populationSize, shape);
    // The instinct gains have their own range (Chromosome.h).
    std::uniform_real_distribution<double> gain(instinctGainMin, instinctGainMax);
    for (auto& chromosome : population) {
        for (std::size_t row = 0; row < chromosome.size(); ++row) {
            for (double& gene : chromosome[row]) gene = row == instinctRow ? gain(generator) : weight(generator);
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
