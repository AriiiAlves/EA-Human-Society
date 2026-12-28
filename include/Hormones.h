#ifndef EA_HUMAN_SOCIETY_HORMONES_H
#define EA_HUMAN_SOCIETY_HORMONES_H

#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>
#include <vector>

// Note: "inline" avoids duplicate definitions when this header is included in several files.

// Basic types
typedef double hormonType;   // Level, from hormonTypeMin to hormonTypeMax
typedef double stimulusType; // Level units added in one step (negative lowers the level)

// Scale: change only hormonTypeMax. Everything else follows it.
inline constexpr hormonType hormonTypeMin = 0.0;
inline constexpr hormonType hormonTypeMax = 200.0; // H0 = 100, so a level reads as a % of H0
inline constexpr stimulusType stimulusTypeMin = -hormonTypeMax;
inline constexpr stimulusType stimulusTypeMax = hormonTypeMax;
inline constexpr hormonType H0 = hormonTypeMax / 2.0; // Homeostasis reference level

// Others
inline constexpr double hormonePi = 3.14159265358979323846;
inline constexpr double secondsPerMinute = 60.0;

// For better programming interpretability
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

// ---------------------- Hormone parameters ----------------------

/* DECAY RATE

- Decay rate per minute: k = ln2 / half-life. Half-lives range from 2.2 min
    - Ex: Adrenaline half-life = 2.2 min. 100 -> 50 -> 25 in 4.4 min.
- The decay is exponential: N(t) = N0 · e^(-k·t)
    - 1/2 = e^(-k · T)   (T = time to get 1/2)
    - k = ln2 / T
*/

inline constexpr double kDecay[Hormone::Count] = {
    0.00642, // Cortisol        half-life 108 min
    0.01759, // Melatonin       half-life 39.4 min
    0.00064, // Adenosine       not used by Process S: applySleepEffect() cancels it every step
    0.06301, // Ghrelin         half-life 11 min
    0.01155, // Glucose         effective 60 min
    0.13863, // Insulin         half-life 5 min
    0.02784, // Leptin          half-life 24.9 min
    0.02876, // Vasopressin     half-life 24.1 min
    0.31507, // Adrenaline      half-life 2.2 min
    0.27726, // Noradrenaline   half-life 2.5 min
    0.34657, // Dopamine        half-life 2 min (proxy)
    0.01155, // Testosterone    effective 60 min
    0.03466, // Estradiol
    0.05776, // Progesterone
    0.06730, // Oxytocin        half-life 10.3 min
    0.01873, // Prolactin       half-life 37 min
    0.00048, // Serotonin       effective 24 h (proxy)
    0.01873, // Endorphin       half-life 37 min
};

inline constexpr double largestDecay() {
    double largest = 0.0;
    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
        if (kDecay[hormone] > largest) largest = kDecay[hormone];
    }
    return largest;
}

// Explicit Euler (ODE) needs k*h < 1. The fastest decay (dopamine) sets the limit: about 173 s per step.
inline constexpr double maxStableStepSeconds = secondsPerMinute / largestDecay();
inline constexpr double calibratedStepSeconds = secondsPerMinute;

inline bool isStableStep(double stepSeconds) {
    return std::isfinite(stepSeconds) && stepSeconds > 0.0 &&
           stepSeconds < maxStableStepSeconds;
}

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

// Level each hormone returns to.
using HormonalBaseline = std::array<double, Hormone::Count>;
inline constexpr HormonalBaseline defaultHormonalBaseline = {
    H0, H0, H0, H0, H0, H0, H0, H0, H0,
    H0, H0, H0, H0, H0, H0, H0, H0, H0,
};

// ---------------------- Stimulus structure ----------------------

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
applyStimulus(humanStimulusQueue, Hormone::Cortisol, 0.10, positive, peakMinutes, step, latency);

*/

/* STIMULUS

FIRST PART: Gain (a) Definition

- a = strength * (k[hormone] + 1/(2b)), in fractions of H0
- strength -> How much to raise or lower, from 0.0 to 1.0 (0.30 = about 30% of H0)
- k[hormone] -> Recovers fractions lost per minute
- 2b -> sin area (how much do we want to raise)

SECOND PART: Adds a half-sine stimulus to the queue

E(n) = a * sin(n*h / b) * h * H0,  for 0 <= n*h <= pi*b

- a = gain, from the first part (>= 0)
- b = duration, in minutes (> 0)
- latency = Delay to start stimulus, in minutes (>= 0)
- step = Simulation step, in seconds
- positive = true raises the level, false lowers it

*/
inline void applyStimulus(StimulusQueue &stimulusQueue, int hormone, double strength, bool positive, 
                          double peakMinutes, double step, double latency=0.0){
    // Invalid parameters check
    if(hormone < 0 || hormone >= Hormone::Count) return;
    if (!std::isfinite(strength) || strength < 0.0 || strength > 1.0) return;
    if (!std::isfinite(latency) || latency < 0.0) return;
    if (!std::isfinite(step) || step <= 0.0) return;
    if (!std::isfinite(peakMinutes) || peakMinutes <= 0.0) return;

    // FIRST PART: Gain (a) definition
    
    const double b = 2.0 * peakMinutes / hormonePi;
    std::vector<stimulusType> *E = &stimulusQueue[hormone];

    // This stimulus is capable to raise to 2H0 or 0 (negative stimulus).
    // TODO: More reliable fullStimulus.
    // In fractions of H0: multiplying by H0 only at the end avoids overflow.
    double fullStimulus = kDecay[hormone] + 1.0 / (2.0 * b);

    const double a = strength * fullStimulus;

    // SECOND PART: Stimulus Application

    double h = step / secondsPerMinute; // step (seconds) in minutes
    
    auto offset = (std::size_t) (std::llround(latency / h)); // Integer offset
    if(offset > E->size()) E->resize(offset, 0); // No stimulus during the latency (fill with zeros)

    for (int t = 0;; ++t) {
        double phase = ((double)(t) * h) / b;
        if (phase > hormonePi) break; // 0 <= n*h <= pi*b

        double x = a * std::sin(phase) * h * H0; // Main stimulus formula
        if(!positive) x = 0.0 - x; // Signal invertion (if negative)

        // MIN <= value <= MAX
        stimulusType value = std::clamp(x, stimulusTypeMin, stimulusTypeMax);

        std::size_t idx = offset + t; // Effective index (includes latency offset)

        // Add to an existing stimulus, or append a new one
        if (idx < E->size()) {
            // MIN <= total <= MAX
            (*E)[idx] = std::clamp((*E)[idx] + value, stimulusTypeMin, stimulusTypeMax);
        } else {
            E->push_back(value);
        }
    }
}

/* Sustain Stimulus (plateau).

At each step, inserts:

a × H0 × k × h -> Fix hormone leakage ("a" controls the level).

- a x H0 = shift.

The value is constant. It is a square wave.

      Stimulus                           H(t)
   ┌──────────────┐                   ___________
   │              │                 /             \
   │              │                /               \
───┘              └───         ___/                 \____
  starts          ends           starts            ends
*/
inline void applyPersistentStimulus(StimulusQueue &stimulusQueue, int hormone, double shift, double minutes, double step) {
	if (hormone < 0 || hormone >= Hormone::Count || !std::isfinite(shift)) return;
	if (!std::isfinite(minutes) || minutes <= 0.0) return;
	if (!std::isfinite(step) || step <= 0.0) return;

	// At the plateau, each step must replace exactly what decays: shift * k * h.
	const double h = step / secondsPerMinute;
	const stimulusType value = shift * kDecay[hormone] * h;
	const auto steps = (std::size_t) (std::llround(minutes / h));

	std::vector<stimulusType>& E = stimulusQueue[hormone];
	if (E.size() < steps) E.resize(steps, 0);
	for (std::size_t i = 0; i < steps; ++i) {
		E[i] = std::clamp(E[i] + value, stimulusTypeMin, stimulusTypeMax);
	}
}

// H[n+1] = H[n] + E[n] + (H0 - H[n]) * k * h
inline void hormonalUpdate(HormonalLevels &hormonalLevels,
                           StimulusQueue &stimulusQueue, double step,
                           const HormonalBaseline& baseline = defaultHormonalBaseline){
    if (!std::isfinite(step) || step < 0.0) return;

    const double h = step / secondsPerMinute; // step (seconds) in minutes

    // Iters over each hormone level
    for(int i = 0; i < Hormone::Count; ++i){
        // Capped at 1 so that large steps reach the baseline without overshooting.
        double kh = std::min(1.0, kDecay[i] * h);
        // H[n+1] = H[n] + (H0 - H[n]) * k * h
        double newLevel = hormonalLevels[i] + (baseline[i] - hormonalLevels[i]) * kh;

        if(stimulusQueue[i].size() > 0){
            // H[n+1] = H[n] + E[n] + (H0 - H[n]) * k * h
            newLevel += stimulusQueue[i].front();

            // Remove queue's first value
            stimulusQueue[i].erase(stimulusQueue[i].begin());
        }

        // min <= newLevel <= max. Not rounded: slow hormones change by less than 1 unit per step.
        hormonalLevels[i] = std::clamp(newLevel, hormonTypeMin, hormonTypeMax); // Update hormonal level
    }
}

#endif
