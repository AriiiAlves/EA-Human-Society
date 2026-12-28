#include "TestSupport.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "Human.h"

namespace {
// Executa a decisão e devolve o nome da ação que takeAction() imprimiu.
// Quem já está numa ação não decide de novo, então cada chamada aqui recebe um
// indivíduo livre.
std::string decide(Human& human) {
    std::ostringstream output;
    auto* const original = std::cout.rdbuf(output.rdbuf());
    try {
        human.takeAction();
    } catch (...) {
        std::cout.rdbuf(original);
        throw;
    }
    std::cout.rdbuf(original);
    const std::string prefix = "Action taken: ";
    const std::string text = output.str();
    check(text.rfind(prefix, 0) == 0, "takeAction informa a acao");
    return text.substr(prefix.size(), text.find('\n') - prefix.size());
}

// Runs instinctBehavior() and returns the name of the action it took, or "" if none.
std::string instinct(Human& human) {
    std::ostringstream output;
    auto* const original = std::cout.rdbuf(output.rdbuf());
    try {
        human.instinctBehavior();
    } catch (...) {
        std::cout.rdbuf(original);
        throw;
    }
    std::cout.rdbuf(original);
    const std::string prefix = "Action taken: ";
    const std::string text = output.str();
    if (text.empty()) return "";
    return text.substr(prefix.size(), text.find('\n') - prefix.size());
}

// Genes for the instinct tests: every gain 1, every action weight 0 except
// Rest, the ordinary activity here, which scores `ordinary` at rest (all levels at
// H0 = 100, so each level counts 0.5). Tiredness is 0, so nothing presses Rest.
// The individual is fed (Q = 40), so hunger is almost 0.
Human pressed(double ordinary, int action = ActiveAction::Rest) {
    Chromosome genes(chromosomeRows, std::vector<double>(Hormone::Count, 0.0));
    genes[instinctRow].assign(PrimitiveAction::Count, 1.0);
    genes[firstActionRow + action].assign(Hormone::Count, ordinary / (0.5 * Hormone::Count));
    Human human(genes);
    BodyVars body = human.getBody();
    body.satiety = 40.0;
    human.setBody(body);
    return human;
}
}

int main() {
    Human human;
    check(human.getHormonalLevels().size() == Hormone::Count, "Hormonios");
    check(human.cromossomial.size() == chromosomeRows, "Acoes");
    check(human.cromossomial[instinctRow].size() == PrimitiveAction::Count, "One instinct weight per drive");
    for (int action = 0; action < ActiveAction::Count; ++action) {
        check(human.cromossomial[firstActionRow + action].size() == Hormone::Count, "Genes por acao");
    }
    check(geneCount == 6 + 5 * 18, "96 genes (5 actions for now)");
    bool drawn = false;
    for (double gain : human.cromossomial[instinctRow]) {
        check(gain >= instinctGainMin && gain <= instinctGainMax, "Instinct gains drawn in 0.5-1.5");
        drawn = drawn || gain != human.cromossomial[instinctRow][0];
    }
    check(drawn, "Instinct gains are drawn at random");

    for (int action = 0; action < ActiveAction::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[firstActionRow + action][hormone] = -1;
        }
    }
    human.cromossomial[firstActionRow + ActiveAction::Sleep][Hormone::Cortisol] = 1;
    {
        Human probe(human.cromossomial);
        check(decide(probe) == "sleep", "Pontuacoes independentes");
    }

    for (int action = 0; action < ActiveAction::Count; ++action) {
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            human.cromossomial[firstActionRow + action][hormone] = -1;
        }
    }
    {
        Human probe(human.cromossomial);
        check(decide(probe) == "sleep", "Empate negativo");
    }
    human.cromossomial[firstActionRow + ActiveAction::Eat][0] = -0.95;
    {
        Human probe(human.cromossomial);
        check(decide(probe) == "eat", "Preserva pesos fracionarios");
    }

    // A ação escolhida é executada: comer precisa elevar a insulina.
    {
        Human hungry(human.cromossomial);
        check(decide(hungry) == "eat", "Escolhe comer");
        for (int minute = 0; minute < 30; ++minute) hungry.updateHormones();
        check(hungry.getHormonalLevels().at(Hormone::Insulin) > H0, "Acao executada");
    }

    // A ação escolhida ocupa o indivíduo pelo seu tempo fixo. Até acabar, nem
    // takeAction nem takeCustomAction tomam outra.
    {
        Human busy(human.cromossomial);
        check(decide(busy) == "eat", "Decide quando esta livre");
        check(busy.isActionActive(), "A acao escolhida ocupa o individuo");

        std::ostringstream silent;
        auto* const original = std::cout.rdbuf(silent.rdbuf());
        busy.takeAction();
        busy.takeCustomAction(ActiveAction::Sleep);
        std::cout.rdbuf(original);
        check(silent.str().empty(), "Ocupado nao toma outra acao");

        // Comer dura 1200 s, ou seja, 20 passos de 60 s.
        for (int minute = 0; minute < 20; ++minute) busy.updateBody();
        check(!busy.isActionActive(), "A acao acaba no prazo");
        check(decide(busy) == "eat", "Livre de novo, decide de novo");
    }

    // Instinct (instinctBehavior): Utility AI score + 25 x gain x drive^2.
    {
        // No need: the Utility AI alone chooses.
        Human calm = pressed(9.0);
        check(instinct(calm) == "rest", "No need: the Utility AI chooses");
        check(instinct(calm).empty(), "Busy: no decision");

        // Scale: an empty stomach with half of the glycogen (where starvation starts
        // to cost) is hunger 1, pressure 25 x 1 x 1. It beats an action worth 24.9
        // and loses to one worth 25.1.
        Human weaker = pressed(24.9);
        BodyVars empty = weaker.getBody();
        empty.satiety = 0.0;
        empty.glycogenKcal = BodyActivity::fastingOnset * BodyActivity::glycogenMaxKcal;
        weaker.setBody(empty);
        check(weaker.getHungry() == 1.0, "Hunger 1");
        check(instinct(weaker) == "eat", "Pressure 25 beats 24.9");
        Human stronger = pressed(25.1);
        stronger.setBody(empty);
        check(instinct(stronger) == "rest", "Free: 25.1 beats the pressure");
        // The pressure grows with the square of the need: with the glycogen empty,
        // hunger 1.5 gives 25 x 2.25 = 56.25, and the same action loses.
        BodyVars starving = empty;
        starving.glycogenKcal = 0.0;
        Human late = pressed(25.1);
        late.setBody(starving);
        check(late.getHungry() == 1.5, "Hunger 1.5");
        check(instinct(late) == "eat", "Pressure grows with the need");

        // The gain multiplies the pressure and is clamped to 0.5-1.5.
        Chromosome genes = pressed(20.0).cromossomial;
        genes[instinctRow][PrimitiveAction::Eat] = 0.75; // 18.75 < 20
        Human picky(genes);
        picky.setBody(empty);
        check(instinct(picky) == "rest", "Gain 0.75: pressure 18.75");
        Chromosome lowGenes = pressed(10.0).cromossomial;
        lowGenes[instinctRow][PrimitiveAction::Eat] = -10.0; // clamped to 0.5: 12.5 > 10
        Human clamped(lowGenes);
        clamped.setBody(empty);
        check(instinct(clamped) == "eat", "Gain clamped below: cannot switch hunger off");
        genes = pressed(30.0).cromossomial;
        genes[instinctRow][PrimitiveAction::Eat] = 1.4; // 35 > 30
        Human greedy(genes);
        greedy.setBody(empty);
        check(instinct(greedy) == "eat", "Gain 1.4: pressure 35");
        genes[instinctRow][PrimitiveAction::Eat] = 100.0; // clamped to 1.5: 37.5
        Human capped(genes);
        capped.setBody(empty);
        check(instinct(capped) == "eat", "Gain clamped above (still eats)");
        Human cappedLow = pressed(40.0);
        Chromosome capGenes = cappedLow.cromossomial;
        capGenes[instinctRow][PrimitiveAction::Eat] = 100.0;
        Human cappedHigh(capGenes);
        cappedHigh.setBody(empty);
        check(instinct(cappedHigh) == "rest", "Gain clamped above: 37.5 < 40");

        // Thirst -> Drink: 0.042 L/kg below the thirst threshold is 14.9 cm,
        // drive 5.3 (scale 2.83 cm), pressure 690 > 9.
        Human thirsty = pressed(9.0);
        BodyVars dry = thirsty.getBody();
        const double rest = dry.bodyKg - dry.bodyWaterL;
        const double perKg = BodyActivity::thirstThreshold - 0.042;
        dry.bodyWaterL = rest * perKg / (1.0 - perKg);
        dry.bodyKg = rest + dry.bodyWaterL;
        thirsty.setBody(dry);
        check(instinct(thirsty) == "drink", "Thirst presses Drink");

        // Tiredness 0.8 -> 16 > 9. Here the ordinary activity is Eat (fed, so hunger
        // is almost 0), because Rest is the action under test.
        Human tired = pressed(9.0, ActiveAction::Eat);
        BodyVars worn = tired.getBody();
        worn.tiredness = 0.8;
        tired.setBody(worn);
        check(instinct(tired) == "rest", "Tiredness presses Rest");

        // Cold and heat -> Shelter. 5 C: (17 / 22)^2 x 25 = 15. 38 C: (10 / 12)^2 x 25 = 17.
        Human cold = pressed(9.0);
        cold.setTemperature(5.0);
        check(instinct(cold) == "shelter", "Cold presses Shelter");
        Human mild = pressed(9.0);
        mild.setTemperature(22.0);
        check(instinct(mild) == "rest", "22 C: no cold");
        Human hot = pressed(9.0);
        hot.setTemperature(38.0);
        check(instinct(hot) == "shelter", "Heat presses Shelter");
        Human warm = pressed(9.0);
        warm.setTemperature(28.0);
        check(instinct(warm) == "rest", "28 C: no heat");
        // Cold and heat add up on the same action: 15 alone loses to 16.
        Human coldOnly = pressed(16.0);
        coldOnly.setTemperature(5.0);
        check(instinct(coldOnly) == "rest", "Cold alone: 15 < 16");

        // Sleepiness -> Sleep after 18 h awake from noon. Sleep blocks everything.
        Human sleepy = pressed(9.0);
        for (int minute = 0; minute < 18 * 60; ++minute) sleepy.updateBody();
        BodyVars rested = sleepy.getBody();
        rested.satiety = 40.0;
        rested.bodyWaterL = 42.0;
        rested.bodyKg = 70.0;
        sleepy.setBody(rested);
        check(sleepy.getSleepy() > 0.8, "Sleepy after 18 h awake");
        check(instinct(sleepy) == "sleep" && sleepy.getBody().sleep, "Sleepiness presses Sleep");
        sleepy.updateBody();
        check(instinct(sleepy).empty(), "Asleep: no decision");
        // A negative sleepiness adds nothing.
        Human fresh = pressed(0.1);
        check(fresh.getSleepy() < 0.0 && instinct(fresh) == "rest", "Negative drive: no pressure");
    }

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
