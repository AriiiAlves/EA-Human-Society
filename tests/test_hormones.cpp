#include <cassert>
#include <cmath>

#include "Hormones.h"

// Confere as seções 2, 3 e 4 de specs/stimulus-parameters.md: decaimento por
// sinal, intensidades fraca/média/forte, estímulo invariante ao passo e linha de base.

int main() {
    auto levels = defaultHormonalLevels;
    auto queues = defaultStimulusQueue;
    assert(levels.size() == Hormone::Count);

    // A fila guarda unidades de nível. Os testes usam frações de H0, para valerem
    // com qualquer hormonTypeMax.
    queues[Hormone::Cortisol].push_back(0.01 * H0);
    const auto initial = levels.at(Hormone::Cortisol);
    hormonalUpdate(levels, queues, calibratedStepSeconds);
    assert(levels.at(Hormone::Cortisol) > initial);

    queues[Hormone::Cortisol].push_back(-0.01 * H0);
    const auto afterPositive = levels.at(Hormone::Cortisol);
    hormonalUpdate(levels, queues, calibratedStepSeconds);
    assert(levels.at(Hormone::Cortisol) < afterPositive);

    hormonalUpdate(levels, queues, calibratedStepSeconds);
    assert(queues[Hormone::Cortisol].empty());

    levels[Hormone::Cortisol] = hormonTypeMax;
    queues[Hormone::Cortisol].push_back(stimulusTypeMax);
    hormonalUpdate(levels, queues, calibratedStepSeconds);
    assert(levels.at(Hormone::Cortisol) == hormonTypeMax);

    levels[Hormone::Cortisol] = hormonTypeMin;
    queues[Hormone::Cortisol].push_back(stimulusTypeMin);
    hormonalUpdate(levels, queues, calibratedStepSeconds);
    assert(levels.at(Hormone::Cortisol) == hormonTypeMin);

    // (2) Cada sinal tem seu k: as meias-vidas vão de 2,2 min a ~24 h. Um mesmo
    // desvio some em minutos na adrenalina e dura horas no cortisol.
    assert(kDecay[Hormone::Adrenaline] > kDecay[Hormone::Cortisol] * 40);
    assert(kDecay[Hormone::Serotonin] < kDecay[Hormone::Insulin]);
    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
        assert(kDecay[hormone] > 0.0);
    }
    {
        auto fast = defaultHormonalLevels;
        auto slow = defaultHormonalLevels;
        auto empty = defaultStimulusQueue;
        fast[Hormone::Adrenaline] = H0 * 1.3;
        slow[Hormone::Cortisol] = H0 * 1.3;
        for (int minute = 0; minute < 10; ++minute) {
            hormonalUpdate(fast, empty, calibratedStepSeconds);
            hormonalUpdate(slow, empty, calibratedStepSeconds);
        }
        // t½ 2.2 min: 10 min levam a adrenalina a menos de 5% do desvio.
        assert(fast.at(Hormone::Adrenaline) - H0 < 0.015 * H0);
        // t½ 108 min: o cortisol mal se move em 10 min.
        assert(slow.at(Hormone::Cortisol) - H0 > 0.27 * H0);
    }

    // A mesma porcentagem significa a mesma subida para todos os hormônios,
    // apesar das meias-vidas diferentes. A força é aproximada: o pico pode passar
    // do alvo em até ~20%.
    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
        for (double strength : {0.10, 0.30, 0.75}) {
            for (double peakMinutes : {5.0, 20.0, 120.0}) {
                auto single = defaultHormonalLevels;
                auto queue = defaultStimulusQueue;
                applyStimulus(queue, hormone, strength, true, peakMinutes,
                              calibratedStepSeconds);
                double peak = 0.0;
                while (!queue[hormone].empty()) {
                    hormonalUpdate(single, queue, calibratedStepSeconds);
                    peak = std::max(peak, static_cast<double>(single.at(hormone)) - H0);
                }
                const double target = strength * H0;
                assert(peak > target * 0.95 && peak < target * 1.25);
            }
        }
    }

    // (3) O Euler explícito exige k*h < 1; o limite vem da dopamina.
    assert(isStableStep(calibratedStepSeconds));
    assert(isStableStep(1.0) && isStableStep(170.0));
    assert(!isStableStep(maxStableStepSeconds) && !isStableStep(3600.0));
    assert(!isStableStep(0.0) && !isStableStep(-1.0));
    assert(std::abs(maxStableStepSeconds - 173.1) < 0.2);

    // (4) O estímulo é multiplicado pelo passo, então o mesmo pedido dá o mesmo
    // pico em qualquer passo.
    const auto troughAt = [](double step) {
        auto single = defaultHormonalLevels;
        auto queue = defaultStimulusQueue;
        applyStimulus(queue, Hormone::Vasopressin, 0.10, false, 9.0, step);
        double trough = 0.0;
        for (long i = 0; i < std::lround(120.0 * 60.0 / step); ++i) {
            hormonalUpdate(single, queue, step);
            trough = std::min(trough,
                              static_cast<double>(single.at(Hormone::Vasopressin)) - H0);
        }
        return trough;
    };
    const double reference = troughAt(calibratedStepSeconds);
    assert(reference < 0.0);
    for (double step : {1.0, 15.0, 170.0}) {
        assert(std::abs(troughAt(step) - reference) < std::abs(reference) * 0.03);
    }

    // (3) A latência adia o início do estímulo, sem mudar o pico.
    {
        auto delayed = defaultHormonalLevels;
        auto queue = defaultStimulusQueue;
        applyStimulus(queue, Hormone::Glucose, 0.30, true, 45.0,
                      calibratedStepSeconds, 10.0);
        for (int minute = 0; minute < 9; ++minute) {
            hormonalUpdate(delayed, queue, calibratedStepSeconds);
        }
        assert(delayed.at(Hormone::Glucose) == H0); // ainda nada, na latência
        for (int minute = 0; minute < 60; ++minute) {
            hormonalUpdate(delayed, queue, calibratedStepSeconds);
        }
        assert(delayed.at(Hormone::Glucose) > H0);
    }

    // (7) A linha de base pode variar com a hora: o sinal retorna para ela, e
    // não para H0. É assim que os ritmos circadianos entram, sem encher a fila.
    {
        auto shifted = defaultHormonalLevels;
        auto empty = defaultStimulusQueue;
        HormonalBaseline baseline = defaultHormonalBaseline;
        baseline[Hormone::Melatonin] = H0 * 1.3;
        for (int minute = 0; minute < 600; ++minute) {
            hormonalUpdate(shifted, empty, calibratedStepSeconds, baseline);
        }
        assert(shifted.at(Hormone::Melatonin) > H0 * 1.27);
        assert(shifted.at(Hormone::Cortisol) == H0); // sem ritmo, fica em H0
    }

    // Os níveis têm casas decimais. Um hormônio lento muda muito pouco a cada
    // passo e, mesmo assim, precisa chegar à linha de base.
    for (double step : {1.0, calibratedStepSeconds}) {
        auto slow = defaultHormonalLevels;
        auto empty = defaultStimulusQueue;
        HormonalBaseline baseline = defaultHormonalBaseline;
        baseline[Hormone::Serotonin] = H0 * 1.003;
        hormonalUpdate(slow, empty, step, baseline);
        const double first = slow.at(Hormone::Serotonin) - H0;
        assert(first > 0.0 && first < 0.00001 * H0);
        // t½ de 24 h: 10 dias deixam menos de 0,2% do caminho.
        for (long i = 1; i < std::lround(10 * 86400.0 / step); ++i) {
            hormonalUpdate(slow, empty, step, baseline);
        }
        assert(std::abs(slow.at(Hormone::Serotonin) - H0 * 1.003) < 0.00001 * H0);
    }

    // Parâmetros inválidos não podem iniciar um laço sem fim nem sujar a fila.
    auto queue = defaultStimulusQueue;
    const auto& stimulus = queue[Hormone::Cortisol];
    const auto apply = [&queue](int hormone, double strength, bool positive,
                                double peakMinutes, double step, double latency = 0.0) {
        applyStimulus(queue, hormone, strength, positive, peakMinutes, step, latency);
    };
    apply(Hormone::Cortisol, 0.10, true, 10.0, calibratedStepSeconds);
    assert(stimulus.size() > 1 && stimulus[1] > 0);
    // O oposto cancela o que já estava na fila.
    apply(Hormone::Cortisol, 0.10, false, 10.0, calibratedStepSeconds);
    assert(stimulus[1] == 0);
    const auto untouched = stimulus.size();
    apply(Hormone::Cortisol, 0.10, true, 90.0, 0.0);
    apply(Hormone::Cortisol, 0.10, true, 0.0, calibratedStepSeconds);
    apply(Hormone::Cortisol, 0.10, true, -1.0, calibratedStepSeconds);
    apply(Hormone::Cortisol, 0.10, true, 90.0, calibratedStepSeconds, -1.0);
    apply(Hormone::Cortisol, -0.1, true, 90.0, calibratedStepSeconds);
    apply(Hormone::Cortisol, 1.1, true, 90.0, calibratedStepSeconds);
    assert(stimulus.size() == untouched);
    apply(-1, 0.10, true, 90.0, calibratedStepSeconds);
    apply(Hormone::Count, 0.10, true, 90.0, calibratedStepSeconds);
    assert(queue.size() == Hormone::Count);
    return 0;
}
