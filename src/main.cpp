#include <array>
#include <iostream>

#include "Human.h"

int main() {
    Human human;
    constexpr std::array<const char*, Hormone::Count> hormoneNames = {
        "cortisol", "melatonin", "adenosine", "ghrelin", "glucose", "insulin",
        "leptin", "vasopressin", "adrenaline", "noradrenaline", "dopamine",
        "testosterone", "estradiol", "progesterone", "oxytocin", "prolactin",
        "serotonin", "endorphin"
    };

    const auto printHormones = [&] {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            std::cout << "  " << hormoneNames[hormone] << ": "
                      << human.getHormonalLevels().at(hormone) << '\n';
        }
    };

    std::cout << "Initial hormonal state:\n";
    printHormones();

    human.applyStimulus(Hormone::Cortisol, 1.0, 1.0, 0.5, true);
    human.applyStimulus(Hormone::Dopamine, 0.5, 1.0, 0.5, false);
    for (int update = 1; update <= 3; ++update) {
        human.updateHormones(0.5);
        std::cout << "\nAfter hormonal update " << update << ":\n";
        printHormones();
    }

    std::cout << "\nUtility AI result:\n";
    human.takeAction();
    return 0;
}
