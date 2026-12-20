#ifndef EA_HUMAN_SOCIETY_HORMONES_H
#define EA_HUMAN_SOCIETY_HORMONES_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

// Easy definitions
typedef uint16_t hormonType;
typedef int32_t stimulusType;
constexpr uint16_t hormonTypeMax = UINT16_MAX;

// Obs: use "inline" before functions and variables to avoid dulication in #include "Hormones.h" call.

namespace Hormone {
    enum : int {
        // Essential for survival behavior
        Cortisol       = 0,
        Melatonin      = 1,
        Adenosine      = 2,
        Ghrelin        = 3,
        Glucose        = 4,
        Insulin        = 5,
        Leptin         = 6,
        Vasopressin    = 7,
        Adrenaline     = 8,
        Noradrenaline  = 9,
        Dopamine       = 10,
        // Social and reproductive structure
        Testosterone   = 11,
        Estradiol      = 12,
        Progesterone   = 13,
        Oxytocin       = 14,
        Prolactin      = 15,
        Serotonin      = 16,   // Neuromodulator
        Endorphin      = 17,

        Count          = 18
    };
}

// uint16_t -> 0 to 65535 -> It represents: 0 to 655,35
inline constexpr hormonType H0 = hormonTypeMax / 2; // Homeostasis Referential.

using HormonalLevels = std::unordered_map<int, hormonType>;
inline const HormonalLevels defaultHormonalLevels = {
    // Essential for survival behavior
    {Hormone::Cortisol,      H0},
    {Hormone::Melatonin,     H0},
    {Hormone::Adenosine,     H0},
    {Hormone::Ghrelin,       H0},
    {Hormone::Glucose,       H0},
    {Hormone::Insulin,       H0},
    {Hormone::Leptin,        H0},
    {Hormone::Vasopressin,   H0},
    {Hormone::Adrenaline,    H0},
    {Hormone::Noradrenaline, H0},
    {Hormone::Dopamine,      H0},
    // Social and reproductive structure
    {Hormone::Testosterone,  H0},
    {Hormone::Estradiol,     H0},
    {Hormone::Progesterone,  H0},
    {Hormone::Oxytocin,      H0},
    {Hormone::Prolactin,     H0},
    {Hormone::Serotonin,     H0},   // Neuromodulator
    {Hormone::Endorphin,     H0},
};

/* USAGE

HormonalLevels a = defaultHormonalLevels;
HormonalLevels b = defaultHormonalLevels;

a[Hormone::Cortisol] += 5;   // b doesn't change
*/

using StimulusQueue = std::unordered_map<int, std::vector<stimulusType>>;
inline const StimulusQueue defaultStimulusQueue = {
    // Essential for survival behavior
    {Hormone::Cortisol,      {}},
    {Hormone::Melatonin,     {}},
    {Hormone::Adenosine,     {}},
    {Hormone::Ghrelin,       {}},
    {Hormone::Glucose,       {}},
    {Hormone::Insulin,       {}},
    {Hormone::Leptin,        {}},
    {Hormone::Vasopressin,   {}},
    {Hormone::Adrenaline,    {}},
    {Hormone::Noradrenaline, {}},
    {Hormone::Dopamine,      {}},
    // Social and reproductive structure
    {Hormone::Testosterone,  {}},
    {Hormone::Estradiol,     {}},
    {Hormone::Progesterone,  {}},
    {Hormone::Oxytocin,      {}},
    {Hormone::Prolactin,     {}},
    {Hormone::Serotonin,     {}},   // Neuromodulator
    {Hormone::Endorphin,     {}},
};

/* USAGE

StimulusQueue humanStimulusQueue = defaultStimulusQueue;
applyStimulus(humanStimulusQueue[Hormone::Cortisol], a, b, step, positive);

*/

inline void applyStimulus(std::vector<stimulusType>& E, double a, double b,
                          double step, bool positive){
    // a = Força
    // b = Amortecimento
    // h = Passo (de h=1 -> 1 em 1 s)
    // positive = positivo (true) / negativo (false)
    constexpr double pi = 3.14159265358979323846;

    // Invalid parameters must not start an unbounded loop.
    if (a < 0.0 || b <= 0.0 || step <= 0.0) return;

    for (std::size_t t = 0;; ++t) {
        const double phase = (static_cast<double>(t) * step) / b;
        if (phase > pi) break;

        double x = a * std::sin(phase);
        if(!positive) x = 0.0 - x;

        const auto value = static_cast<long long>(std::llround(x * 100.0));
        const auto boundedValue = std::clamp(value,
                                             static_cast<long long>(INT32_MIN),
                                             static_cast<long long>(INT32_MAX));
        if (t < E.size()) {
            const auto accumulated = static_cast<long long>(E[t]) + boundedValue;
            E[t] = static_cast<stimulusType>(std::clamp(
                accumulated, static_cast<long long>(INT32_MIN),
                static_cast<long long>(INT32_MAX)));
        } else {
            E.push_back(static_cast<stimulusType>(boundedValue));
        }
    }
}

inline void hormonalUpdate(HormonalLevels &hormonalLevels,
                           StimulusQueue &stimulusQueue, double step){
    if (step < 0.0) return;

    for(int i = 0; i < Hormone::Count; ++i){
        auto level = hormonalLevels.find(i);
        if (level == hormonalLevels.end()) level = hormonalLevels.emplace(i, H0).first;

        stimulusType stimulus = 0;
        auto queue = stimulusQueue.find(i);
        if (queue != stimulusQueue.end() && !queue->second.empty()) {
            stimulus = queue->second.front(); // Pick first value
            queue->second.erase(queue->second.begin()); // Pop first value
        }

        double newLevel = ((double) level->second + (double) stimulus +
            ((double) H0 - (double) level->second) * step);
        newLevel = std::clamp(newLevel, 0.0, static_cast<double>(hormonTypeMax));
        level->second = (hormonType) newLevel; // double to uint16_t: truncates (3.99 -> 3)
    }
}

#endif
