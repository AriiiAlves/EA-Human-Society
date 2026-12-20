#include <cassert>

#include "Human.h"

int main() {
    Human human;
    assert(human.getHormonalLevels().size() == Hormone::Count);
    assert(human.cromossomial.size() == Action::Count);
    for (const auto& weights : human.cromossomial) {
        assert(weights.size() == Hormone::Count);
    }

    for (int action = 0; action < Action::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[action][hormone] = -1;
        }
    }
    human.cromossomial[0][Hormone::Cortisol] = 1;
    assert(human.selectAction() == 0);

    for (int action = 0; action < Action::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[action][hormone] = -1;
        }
    }
    assert(human.selectAction() == 0);
    return 0;
}
