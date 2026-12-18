#include <unordered_map>
#include <cstdint>

// Easy definitions
typedef uint16_t hormonType;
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
hormonType H0 = hormonTypeMax / 2; // Homeostasis Referential.

using HormonalLevels = std::unordered_map<int, hormonType>;
const HormonalLevels defaultHormonalLevels = {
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

std::vector<hormonType> E; // Empty vector

using StimulusQueue = std::unordered_map<int, std::vector<hormonType>>;
const StimulusQueue defaultStimulusQueue = {
    // Essential for survival behavior
    {Hormone::Cortisol,      E},
    {Hormone::Melatonin,     E},
    {Hormone::Adenosine,     E},
    {Hormone::Ghrelin,       E},
    {Hormone::Glucose,       E},
    {Hormone::Insulin,       E},
    {Hormone::Leptin,        E},
    {Hormone::Vasopressin,   E},
    {Hormone::Adrenaline,    E},
    {Hormone::Noradrenaline, E},
    {Hormone::Dopamine,      E},
    // Social and reproductive structure
    {Hormone::Testosterone,  E},
    {Hormone::Estradiol,     E},
    {Hormone::Progesterone,  E},
    {Hormone::Oxytocin,      E},
    {Hormone::Prolactin,     E},
    {Hormone::Serotonin,     E},   // Neuromodulator
    {Hormone::Endorphin,     E},
};

void applyStimulus(std::vector<hormonType> &E, double a, double b, double step, bool positive){
    double x; 
    double t = 0;
    // a = Força
    // b = Amortecimento
    // h = Passo (de h=1 -> 1 em 1 s)
    // positive = positivo (true) / negativo (false)

    while((x = a * sin((t * step) / b)) >= 0){
        if(x > (double) hormonTypeMax / 100.0){
            std::cout << "[applyStimulus] WARNING: hormonType doesn't support " << x << std::endl;
            x = (double) hormonTypeMax / 100.0;
        }
        if(!positive) x = 0.0 - x;
        if(t < E.size()) E[t] += (hormonType) (x * 100); // Incrementa no respectivo lugar da fila temporal
        else E.push_back((hormonType) (x * 100));
        t++;
    }
}

/* USAGE

StimulusQueue humanStimulusQueue = defaultStimulusQueue;
applyStimulus(humanStimulusQueue[Hormone::Cortisol], a, b, step, positive);

*/

void hormonalUpdate(HormonalLevels &hormonalLevels, StimulusQueue &stimulusQueue, double step){
    for(int i = 0; i < sizeof(defaultHormonalLevels); i++){
        hormonType stimulus = stimulusQueue[i].front(); // Pick first value
        double newLevel = ((double) hormonalLevels[i] + (double) stimulus + ((double) H0 - (double) hormonalLevels[i]) * step);
        if(newLevel > UINT16_MAX){
            std::cout << "[hormonalUpdate] WARNING: hormonType doesn't support " << newLevel << std::endl;
            newLevel = UINT16_MAX;
        } else if(newLevel < 0){
            std::cout << "[hormonalUpdate] WARNING: hormonType doesn't support " << newLevel << std::endl;
            newLevel = 0;
        }
        hormonalLevels[i] = (hormonType) newLevel; // double to uint16_t: truncates (3.99 -> 3)
        stimulusQueue[i].erase(stimulusQueue[i].begin()); // Pop first value
    }
}