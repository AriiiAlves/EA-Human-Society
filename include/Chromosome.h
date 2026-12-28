#ifndef EA_HUMAN_SOCIETY_CHROMOSOME_H
#define EA_HUMAN_SOCIETY_CHROMOSOME_H

#include <cmath>
#include <stdexcept>
#include <vector>
#include "Actions.h"
#include "Hormones.h"

// Cada gene já representa o peso efetivo: não há escala inteira / 10.
// Row 0: the instinct gains, one per PrimitiveAction (Human::instinctBehavior()).
// Rows 1 to 12: the Utility AI weights, [1 + action][hormone] (Human::takeAction()).
using Chromosome = std::vector<std::vector<double>>;
inline constexpr std::size_t instinctRow = 0;
inline constexpr std::size_t firstActionRow = 1;
inline constexpr std::size_t chromosomeRows = firstActionRow + ActiveAction::Count;
inline constexpr std::size_t geneCount =
    PrimitiveAction::Count + ActiveAction::Count * Hormone::Count;

// Instinct gains: drawn in [0.5, 1.5], and clamped to it when read, so evolution
// can make an individual sleep earlier or later, but cannot switch an instinct off.
// Mutation may still take the gene itself outside the range.
inline constexpr double instinctGainMin = 0.5;
inline constexpr double instinctGainMax = 1.5;
// Pressure of a drive where putting it off starts to cost (drive = 1, gain = 1), in Utility AI
// score units. With action weights drawn in [-12.8, 12.7], the score of the best of
// the 12 actions is ahead of any given action by 25 at the median (Monte Carlo at
// rest: P75 37, P90 48, P99 67; with the 5 actions of now, P50 16). So the median
// individual yields when a need starts to cost;
// with pressure = drive^2, P90 yields at drive 1.39 and P99 at 1.63. If evolution
// grows the action weights, the instinct weighs relatively less.  D
inline constexpr double instinctPressureScale = 25.0;

inline void validateChromosome(const Chromosome& chromosome) {
    if (chromosome.size() != chromosomeRows) {
        throw std::invalid_argument("Quantidade incorreta de acoes no cromossomo");
    }
    for (std::size_t row = 0; row < chromosome.size(); ++row) {
        const std::size_t expected = row == instinctRow
            ? static_cast<std::size_t>(PrimitiveAction::Count) : static_cast<std::size_t>(Hormone::Count);
        if (chromosome[row].size() != expected) {
            throw std::invalid_argument(row == instinctRow
                ? "Wrong number of instinct weights in the chromosome"
                : "Quantidade incorreta de hormonios no cromossomo");
        }
        for (double weight : chromosome[row]) {
            if (!std::isfinite(weight)) {
                throw std::invalid_argument("Genes devem ser finitos");
            }
        }
    }
}

#endif
