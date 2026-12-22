#include "TestSupport.h"
#include <limits>

#include "Human.h"

int main() {
    Human human;
    check(human.getHormonalLevels().size() == Hormone::Count, "Hormonios");
    check(human.cromossomial.size() == Action::Count, "Acoes");
    for (const auto& weights : human.cromossomial) {
        check(weights.size() == Hormone::Count, "Genes por acao");
    }

    for (int action = 0; action < Action::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[action][hormone] = -1;
        }
    }
    human.cromossomial[0][Hormone::Cortisol] = 1;
    check(human.selectAction() == 0, "Pontuacoes independentes");

    for (int action = 0; action < Action::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[action][hormone] = -1;
        }
    }
    check(human.selectAction() == 0, "Empate negativo");
    human.cromossomial[Action::Eat][0] = -0.95;
    check(human.selectAction() == Action::Eat, "Preserva pesos fracionarios");

    const auto before = rng;
    Human supplied(human.cromossomial);
    check(rng == before, "Construtor com genes nao sorteia");
    check(supplied.cromossomial == human.cromossomial, "Copia exata");
    Chromosome invalid;
    expectError([&] { Human rejected(invalid); });
    invalid = human.cromossomial;
    invalid[0].clear();
    expectError([&] { Human rejected(invalid); });
    invalid = human.cromossomial;
    invalid[0][0] = std::numeric_limits<double>::infinity();
    expectError([&] { Human rejected(invalid); });

    // A inicializacao legada continua na escala efetiva [-12.8, 12.7].
    for (const auto& row : human.cromossomial) {
        for (double weight : row) check(weight >= -12.8 && weight <= 12.7, "Escala");
    }
    return 0;
}
