#include <cassert>

#include "Hormones.h"

int main() {
    auto levels = defaultHormonalLevels;
    auto queues = defaultStimulusQueue;
    assert(levels.size() == Hormone::Count);

    queues[Hormone::Cortisol].push_back(100);
    const auto initial = levels.at(Hormone::Cortisol);
    hormonalUpdate(levels, queues, 0.0);
    assert(levels.at(Hormone::Cortisol) > initial);

    queues[Hormone::Cortisol].push_back(-100);
    const auto afterPositive = levels.at(Hormone::Cortisol);
    hormonalUpdate(levels, queues, 0.0);
    assert(levels.at(Hormone::Cortisol) < afterPositive);

    hormonalUpdate(levels, queues, 0.0);
    assert(queues[Hormone::Cortisol].empty());

    levels[Hormone::Cortisol] = hormonTypeMax;
    queues[Hormone::Cortisol].push_back(1000000);
    hormonalUpdate(levels, queues, 0.0);
    assert(levels.at(Hormone::Cortisol) == hormonTypeMax);

    levels[Hormone::Cortisol] = 0;
    queues[Hormone::Cortisol].push_back(-1000000);
    hormonalUpdate(levels, queues, 0.0);
    assert(levels.at(Hormone::Cortisol) == 0);

    std::vector<stimulusType> stimulus;
    applyStimulus(stimulus, 1.0, 1.0, 0.5, true);
    assert(stimulus.size() > 1 && stimulus[1] > 0);
    applyStimulus(stimulus, 1.0, 1.0, 0.5, false);
    assert(stimulus[1] == 0);
    applyStimulus(stimulus, 1.0, 1.0, 0.0, true);
    return 0;
}
