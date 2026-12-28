#include <array>
#include <iostream>

#include "Human.h"

// Demonstração curta: um dia simulado com o tick de 1 minuto da spec.
int main() {
    constexpr std::array<const char*, Hormone::Count> hormoneNames = {
        "cortisol", "melatonin", "adenosine", "ghrelin", "glucose", "insulin",
        "leptin", "vasopressin", "adrenaline", "noradrenaline", "dopamine",
        "testosterone", "estradiol", "progesterone", "oxytocin", "prolactin",
        "serotonin", "endorphin"
    };

    Human human;
    human.setTimeOfDay(6 * 3600.0);
    human.setLight(0.1);
    human.setTemperature(18.0);

    const auto printHormones = [&](const char* title) {
        std::cout << title << " (" << human.getEnvironment().timeOfDay / 3600.0 << " h):\n";
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            std::cout << "  " << hormoneNames[hormone] << ": "
                      << human.getHormonalLevels().at(hormone) / H0 * 100.0 << "% de H0\n";
        }
    };

    // Um passo e um minuto: updateBody avanca o ambiente, os hormonios e desconta
    // esse tempo da acao em curso.
    const auto advance = [&](int minutes) {
        for (int minute = 0; minute < minutes; ++minute) human.updateBody();
    };

    printHormones("Estado inicial, antes de acordar");

    passiveActionStimulus(human, PassiveAction::WakeUp); // resposta do cortisol ao despertar (secao 7.1)
    human.setLight(400.0); // o dia comeca
    advance(60);
    printHormones("Uma hora depois de acordar");

    human.takeCustomAction(ActiveAction::Eat);
    advance(60);
    printHormones("Uma hora depois de comer");

    human.setThreat(true);
    // human.takeCustomAction(ActiveAction::Flee); // Flee is disabled for now (Actions.h)
    advance(10);
    human.setThreat(false);
    printHormones("Dez minutos depois de fugir de uma ameaca");

    // Cada acao ocupa o individuo por um tempo fixo, em segundos. Enquanto ela
    // dura, takeAction() nao decide nada: a pessoa ja esta fazendo outra coisa.
    std::cout << "\nDuracao das acoes:\n";
    human.takeCustomAction(ActiveAction::Eat); // 1200 s comendo, ou 20 passos
    std::cout << "  comendo, acao ativa: " << std::boolalpha << human.isActionActive() << "\n";
    human.takeAction(); // ignorado: a refeicao ainda nao acabou
    advance(19);
    std::cout << "  19 min depois, acao ativa: " << human.isActionActive() << "\n";
    advance(1);
    std::cout << "  20 min depois, acao ativa: " << human.isActionActive() << "\n";

    // Adenosine follows Process S: it rises awake and falls asleep. Sleep ends when
    // the sleepiness falls to 0, with the cortisol awakening response.
    const auto adenosine = [&] { return human.getHormonalLevels().at(Hormone::Adenosine) / H0 * 100.0; };
    const auto clock = [&] { return human.getEnvironment().timeOfDay / 3600.0; };
    std::cout << "\nSleep pressure (adenosine, % of H0):\n";
    std::cout << "  now: " << adenosine() << ", sleepiness " << human.getSleepy() << "\n";
    advance(14 * 60);
    std::cout << "  14 h more awake: " << adenosine() << ", sleepiness " << human.getSleepy()
              << ", at " << clock() << " h\n";
    human.takeCustomAction(ActiveAction::Sleep);
    int slept = 0;
    while (human.getBody().sleep) { advance(1); ++slept; }
    std::cout << "  woke up after " << slept / 60.0 << " h of sleep, at " << clock() << " h: "
              << adenosine() << ", sleepiness " << human.getSleepy() << "\n";

    // Instinct: the Utility AI score of each action plus the pressure of the drives,
    // 25 x gain x drive^2 (gains: row 0 of the chromosome).
    std::cout << "\nInstinct (gains " ;
    for (double weight : human.cromossomial[instinctRow]) std::cout << weight << " ";
    std::cout << "):\n";
    std::cout << "  hunger " << human.getHungry() << ", thirst " << human.getThirsty() / 10.0
              << ", tiredness " << human.getBody().tiredness << ", sleepiness " << human.getSleepy() << "\n";
    human.instinctBehavior(); // the individual is free to decide now
    return 0;
}
