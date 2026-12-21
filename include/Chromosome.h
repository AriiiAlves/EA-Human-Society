#ifndef EA_HUMAN_SOCIETY_CHROMOSOME_H
#define EA_HUMAN_SOCIETY_CHROMOSOME_H

#include <cmath>
#include <stdexcept>
#include <vector>
#include "Actions.h"
#include "Hormones.h"

// Cada gene já representa o peso efetivo: não há escala inteira / 10.
using Chromosome = std::vector<std::vector<double>>;
inline constexpr std::size_t geneCount = Action::Count * Hormone::Count;

inline void validateChromosome(const Chromosome& chromosome) {
    if (chromosome.size() != Action::Count) {
        throw std::invalid_argument("Quantidade incorreta de acoes no cromossomo");
    }
    for (const auto& weights : chromosome) {
        if (weights.size() != Hormone::Count) {
            throw std::invalid_argument("Quantidade incorreta de hormonios no cromossomo");
        }
        for (double weight : weights) {
            if (!std::isfinite(weight)) {
                throw std::invalid_argument("Genes devem ser finitos");
            }
        }
    }
}

#endif
