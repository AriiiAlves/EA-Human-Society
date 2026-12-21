#include "GeneticAlgorithm.h"
#include <cmath>
#include <exception>
#include <iostream>

namespace GA = GeneticAlgorithm;

// Avaliador artificial: premia pesos proximos de zero. Nao representa vida,
// nao executa o corpo e nao valida as premissas biologicas da simulacao.
GA::Fitness artificialEvaluation(const GA::Population& population,
                                 std::chrono::seconds duration) {
    if (duration != GA::evaluationDuration) {
        throw std::invalid_argument("Duracao inesperada");
    }
    GA::Fitness fitness;
    for (const auto& chromosome : population) {
        double score = 0.0;
        for (const auto& row : chromosome) {
            for (double gene : row) {
                // Parcela em [0, 1], sem quadrados que possam causar overflow.
                score += 1.0 / (1.0 + std::abs(gene));
            }
        }
        fitness.push_back(score / geneCount);
    }
    return fitness;
}

int main() {
    try {
        // Sigma 0.5 e apenas um exemplo; nao foi calibrado biologicamente.
        GA::Configuration configuration{0.5};
        configuration.seed = 42;
        configuration.transitions = 5;
        std::cout << "Demonstracao de AG: avaliacao ARTIFICIAL, sem pontos de vida reais.\n"
                  << "100 individuos; contrato de 300 segundos simulados por episodio.\n";
        const auto result = GA::evolve(configuration, artificialEvaluation);
        for (const auto& summary : result.history) {
            std::cout << "Geracao " << summary.generation
                      << ": melhor=" << summary.bestFitness
                      << ", media=" << summary.meanFitness << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Falha no AG: " << error.what() << '\n';
        return 1;
    }
}
