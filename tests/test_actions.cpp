#include "TestSupport.h"
#include <cmath>
#include <initializer_list>

#include "Actions.h"
#include "Human.h"

// Confere a seção 5 de specs/stimulus-parameters.md: quais hormônios cada ação
// mexe, em que direção e com que intensidade (de 0.0 a 1.0).

namespace {
// Pico de desvio em unidades de nível, por hormônio.
struct Peaks {
    double value[Hormone::Count] = {};
    double operator[](int hormone) const { return value[hormone]; }
};

double deviation(const Human& human, int hormone) {
    return static_cast<double>(human.getHormonalLevels().at(hormone)) - H0;
}

// Põe a água do corpo em `waterPerKg` L/kg, mantendo os 28 kg que não são água.
void setWater(Human& human, double waterPerKg) {
    BodyVars body = human.getBody();
    const double rest = body.bodyKg - body.bodyWaterL;
    body.bodyWaterL = rest * waterPerKg / (1.0 - waterPerKg);
    body.bodyKg = rest + body.bodyWaterL;
    human.setBody(body);
}

// Executa a ação e acompanha o indivíduo por `minutes`, sem novas ações e sem
// ambiente: a linha de base fica em H0, então o desvio é só o da ação.
// `waterPerKg` > 0 muda a hidratação antes da ação.
Peaks run(int action, double minutes, double waterPerKg = 0.0) {
    Human human;
    if (waterPerKg > 0.0) setWater(human, waterPerKg);
    activeActionStimulus(human, action);

    Peaks peaks;
    const long steps = std::lround(minutes * 60.0 / calibratedStepSeconds);
    for (long i = 0; i < steps; ++i) {
        human.updateHormones();
        for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
            const double current = deviation(human, hormone);
            if (std::abs(current) > std::abs(peaks.value[hormone])) {
                peaks.value[hormone] = current;
            }
        }
    }
    return peaks;
}

bool near(double value, double expected, double tolerance = 0.01) {
    return std::abs(value - expected) <= std::abs(expected) * tolerance;
}

// Confere direção e intensidade do pico. A força é aproximada e pode passar do
// alvo em até ~20%, por isso a faixa não é simétrica.
bool reaches(double peak, double strength, bool positive) {
    const double ratio = (positive ? peak : -peak) / (strength * H0);
    return ratio > 0.95 && ratio < 1.25;
}

void onlyTouches(const Peaks& peaks, std::initializer_list<int> expected) {
    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
        bool listed = false;
        for (int candidate : expected) listed = listed || candidate == hormone;
        if (!listed) check(peaks[hormone] == 0.0, "Hormonio inesperado foi estimulado");
    }
}
}

int main() {
    // Um id fora do enum é ignorado, sem estimular nada.
    onlyTouches(run(-1, 60), {});
    onlyTouches(run(ActiveAction::Count, 60), {});
    check(near(maxStableStepSeconds, 173.1, 0.001), "Limite de estabilidade");
    check(calibratedStepSeconds == 60.0, "Tick calibrado de 1 minuto");

    // (5.1) Sono: testosterona sobe ao longo da noite, cortisol é inibido nas
    // primeiras horas e prolactina sobe.
    const auto sleep = run(ActiveAction::Sleep, 20 * 60);
    check(reaches(sleep[Hormone::Testosterone], 0.65, true),
          "Testosterona no sono");
    check(reaches(sleep[Hormone::Cortisol], 0.075, false),
          "Cortisol no sono");
    check(reaches(sleep[Hormone::Prolactin], 0.25, true),
          "Prolactina no sono");
    // A adenosina é o Processo S, exponencial, e não passa pela meia senoide.
    onlyTouches(sleep, {Hormone::Testosterone, Hormone::Cortisol, Hormone::Prolactin});

    // (5.2, 5.8, 5.9) Ações sem estímulo endócrino próprio.
    // Tend is disabled for now (Actions.h).
    for (int silent : {+ActiveAction::Rest, +ActiveAction::Shelter /*, +ActiveAction::Tend */}) {
        const auto peaks = run(silent, 10 * 60);
        onlyTouches(peaks, {});
    }

    // (5.3) Refeição: glicose e insulina sobem com 10 min de latência. A LEPTINA
    // NÃO PULSA: ela acompanha a massa de gordura. A grelina também não pulsa:
    // ela cai pela linha de base, com a saciedade Q (testada em test_environmental).
    const auto eat = run(ActiveAction::Eat, 8 * 60);
    check(eat[Hormone::Ghrelin] == 0.0, "Meal: no ghrelin half-sine");
    check(reaches(eat[Hormone::Glucose], 0.40, true),
          "Glicose ao comer");
    check(reaches(eat[Hormone::Insulin], 0.75, true),
          "Insulina ao comer");
    check(eat[Hormone::Leptin] == 0.0, "Comer nao pulsa leptina");
    check(eat[Hormone::Serotonin] == 0.0, "Comer nao mexe na serotonina");
    onlyTouches(eat, {Hormone::Glucose, Hormone::Insulin});
    // A meal of a third of the day raises Q by 14.6 + 75.2 x 900 / 2730 = 39.4.
    {
        Human eater;
        activeActionStimulus(eater, ActiveAction::Eat);
        check(near(eater.getBody().satiety, 14.6 + 75.2 * 900.0 / 2730.0, 1e-9), "Meal raises satiety");
        activeActionStimulus(eater, ActiveAction::Eat);
        check(near(eater.getBody().satiety, 2.0 * (14.6 + 75.2 * 900.0 / 2730.0), 1e-9), "Meals add up");
        BodyVars full = eater.getBody();
        full.satiety = 90.0;
        eater.setBody(full);
        activeActionStimulus(eater, ActiveAction::Eat);
        check(eater.getBody().satiety == BodyActivity::satietyMax, "Satiety stops at its maximum");
    }

    // (5.4) Reflexo orofaríngeo: a vasopressina cai antes de qualquer mudança
    // osmótica, com latência menor que 3 min e vale aos 9 min. Foi medido em
    // pessoas desidratadas, então a força segue a desidratação antes do gole:
    // cheia com a resposta de desidratação cheia (0,5933 L/kg), nenhuma onde a
    // sede começa (0,6017 L/kg).
    {
        const double full = BodyActivity::vasopressinThreshold - BodyActivity::dehydrationRange;
        const auto dry = run(ActiveAction::Drink, 2 * 60, full - 0.01);
        check(reaches(dry[Hormone::Vasopressin], 0.075, false),
              "Vasopressina ao beber desidratado");
        onlyTouches(dry, {Hormone::Vasopressin});
        check(reaches(run(ActiveAction::Drink, 2 * 60, full)[Hormone::Vasopressin], 0.075, false),
              "Reflexo cheio no fim da faixa");

        // No meio da faixa, metade do reflexo.
        const double middle = (full + BodyActivity::thirstThreshold) / 2.0;
        check(reaches(run(ActiveAction::Drink, 2 * 60, middle)[Hormone::Vasopressin], 0.0375, false),
              "Meio reflexo no meio da faixa");

        // Hidratado (0,6 L/kg), o reflexo é fraco: cerca de um quinto.
        const auto normal = run(ActiveAction::Drink, 2 * 60);
        const double share = (BodyActivity::thirstThreshold - BodyActivity::normalWaterPerKg) /
                             (BodyActivity::thirstThreshold - full);
        check(share > 0.15 && share < 0.25, "Hidratado esta perto do inicio da sede");
        check(reaches(normal[Hormone::Vasopressin], 0.075 * share, false),
              "Reflexo fraco quando hidratado");
        check(-normal[Hormone::Vasopressin] < -dry[Hormone::Vasopressin] / 3.0,
              "Desidratado tem reflexo mais forte");

        // Sem sede, sem reflexo; a água entra mesmo assim.
        onlyTouches(run(ActiveAction::Drink, 2 * 60, BodyActivity::thirstThreshold), {});
        onlyTouches(run(ActiveAction::Drink, 2 * 60, 0.62), {});
    }

    // Disabled for now: ForageFood, FetchWater, Travel, Fight and Flee (Actions.h).
//    // (5.5) O mesmo bloco de esforço serve às três ações de deslocamento.
//    const auto forage = run(ActiveAction::ForageFood, 4 * 60);
//    check(reaches(forage[Hormone::Noradrenaline], 0.25, true),
//          "Noradrenalina no esforco");
//    check(reaches(forage[Hormone::Adrenaline], 0.05, true),
//          "Adrenalina no esforco");
//    check(reaches(forage[Hormone::Cortisol], 0.05, true),
//          "Cortisol no esforco");
//    check(reaches(forage[Hormone::Glucose], 0.10, false),
//          "Glicose no esforco");
//    check(reaches(forage[Hormone::Vasopressin], 0.05, true),
//          "Vasopressina no esforco");
//    // Beta-endorfina NÃO responde abaixo de 70% do VO2max.
//    check(forage[Hormone::Endorphin] == 0.0, "Esforco moderado nao da endorfina");
//    const auto fetch = run(ActiveAction::FetchWater, 4 * 60);
//    const auto travel = run(ActiveAction::Travel, 4 * 60);
//    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
//        check(fetch[hormone] == forage[hormone] && travel[hormone] == forage[hormone],
//              "Esforco igual nas tres acoes");
//    }

//    // (5.6) Confronto e fuga: catecolaminas, cortisol do TSST e endorfina.
//    const auto fight = run(ActiveAction::Fight, 4 * 60);
//    check(reaches(fight[Hormone::Adrenaline], 0.25, true),
//          "Adrenalina no confronto");
//    check(reaches(fight[Hormone::Noradrenaline], 0.76, true),
//          "Noradrenalina no confronto");
//    check(reaches(fight[Hormone::Cortisol], 0.375, true),
//          "Cortisol no confronto");
//    check(reaches(fight[Hormone::Endorphin], 0.81, true),
//          "Endorfina no confronto");
//    check(reaches(fight[Hormone::Testosterone], 0.15, true),
//          "Testosterona no confronto");
//    const auto flee = run(ActiveAction::Flee, 4 * 60);
//    for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
//        check(flee[hormone] == fight[hormone], "Fugir e lutar compartilham o bloco");
//    }

    // O efeito de vencer na testosterona é pequeno (D = 0.20) e some em
    // laboratório (D = 0.08), então o estímulo é fraco.
    {
        Human winner;
        resolveFight(winner, true);
        double peak = 0.0;
        for (int minute = 0; minute < 120; ++minute) {
            winner.updateHormones(60.0);
            peak = std::max(peak, deviation(winner, Hormone::Testosterone));
        }
        check(reaches(peak, 0.05, true), "Vitoria");

        Human loser;
        resolveFight(loser, false);
        for (int minute = 0; minute < 120; ++minute) loser.updateHormones(60.0);
        check(deviation(loser, Hormone::Testosterone) < 0.0, "Derrota baixa testosterona");
    }

    // Disabled for now: Affiliate (Actions.h).
//    // (5.7) Bloco afiliativo único: conversar, tocar, rir e compartilhar.
//    const auto affiliate = run(ActiveAction::Affiliate, 4 * 60);
//    check(reaches(affiliate[Hormone::Oxytocin], 0.0625, true),
//          "Ocitocina ao conviver");
//    check(reaches(affiliate[Hormone::Endorphin], 0.20, true),
//          "Endorfina ao conviver");
//    check(reaches(affiliate[Hormone::Cortisol], 0.05, false),
//          "Cortisol ao conviver");
//    onlyTouches(affiliate, {Hormone::Oxytocin, Hormone::Endorphin, Hormone::Cortisol});

    // Cada ação define a atividade, que decide quanta água o corpo perde.
    {
        // Sleep, Rest, Eat, Drink, Shelter. With all the actions:
        // Rest, Rest, Normal, Normal, Exercise x 3 (ForageFood, FetchWater, Travel),
        // HighExercise x 2 (Fight, Flee), Normal x 3 (Affiliate, Shelter, Tend).
        const int expected[ActiveAction::Count] = {
            Activity::Rest, Activity::Rest, Activity::Normal, Activity::Normal,
            Activity::Normal,
        };
        for (int action = 0; action < ActiveAction::Count; ++action) {
            Human human;
            human.setActivity(Activity::HighExercise);
            if (expected[action] == Activity::HighExercise) human.setActivity(Activity::Rest);
            activeActionStimulus(human, action);
            check(human.getBody().activity == expected[action], "Atividade da acao");
        }
        // Beber soma água ao corpo; as outras ações não.
        Human drinker;
        activeActionStimulus(drinker, ActiveAction::Drink);
        check(drinker.getBody().bodyWaterL == 42.0 + BodyActivity::drinkLitres &&
              drinker.getBody().bodyKg == 70.0 + BodyActivity::drinkLitres,
              "Beber soma agua e peso");
        check(BodyActivity::drinkLitres == 0.2, "Um gole fixo de 200 mL");
        Human eater;
        activeActionStimulus(eater, ActiveAction::Eat);
        check(eater.getBody().bodyWaterL == 42.0, "Comer nao soma agua");
        // Uma refeição fixa, um terço do dia padrão. Com o glicogênio cheio, ela
        // inteira vai para a gordura; beber não soma energia.
        check(BodyActivity::mealKcal == 900.0, "Refeicao fixa de 900 kcal");
        check(eater.getBody().fatKg > BodyActivity::normalFatKg, "Comer soma energia");
        check(drinker.getBody().fatKg == BodyActivity::normalFatKg &&
              drinker.getBody().glycogenKcal == BodyActivity::glycogenMaxKcal,
              "Beber nao soma energia");
    }

    // Cada ação ocupa o indivíduo por um tempo fixo, em SEGUNDOS. Durante esse
    // tempo ele não pode tomar outra. O passo só decide de quanto em quanto o
    // tempo é descontado, então a duração não depende dele.
    {
        // Sleep ends by sleepiness, not by a fixed time: a rested individual
        // (S = 0) wakes up in the first step. Tested in test_environmental.
        // Sleep, Rest, Eat, Drink, Shelter. The disabled ones were: ForageFood 2 h,
        // FetchWater 25 min, Travel 90 min, Fight 120 s, Flee 60 s, Affiliate 20 min,
        // Tend 15 min.
        const double expected[ActiveAction::Count] = {
            calibratedStepSeconds, 5 * 60.0, 20 * 60.0, 15.0, 20 * 60.0,
        };
        for (int action = 0; action < ActiveAction::Count; ++action) {
            Human human;
            activeActionStimulus(human, action);
            check(human.isActionActive(), "A acao ocupa o individuo");
            long steps = 0;
            while (human.isActionActive() && steps <= 1000) {
                human.updateBody();
                ++steps;
            }
            // O desconto é por passo inteiro: a ação acaba no primeiro passo que
            // alcança a duração.
            const long wanted = std::lround(std::ceil(expected[action] / calibratedStepSeconds));
            check(steps == wanted, "Duracao da acao");
        }
        // Uma ação mais curta que o passo acaba nele mesmo, sem ocupar um minuto
        // inteiro de decisão. Beber 200 mL leva 15 s.
        check(expected[ActiveAction::Drink] < calibratedStepSeconds, "Beber e mais rapido que o passo");
        // Disabled for now (Actions.h):
        // // As três ações de esforço dividem o bloco de estímulo, mas não o tempo,
        // // e fugir é uma corrida mais curta que lutar.
        // check(expected[ActiveAction::FetchWater] != expected[ActiveAction::Travel] &&
        //       expected[ActiveAction::Travel] != expected[ActiveAction::ForageFood],
        //       "Esforco igual, tempos diferentes");
        // check(expected[ActiveAction::Flee] < expected[ActiveAction::Fight], "Fugir dura menos que lutar");
        // Um id fora do enum não ocupa ninguém, e acordar não é uma ação.
        Human idle;
        activeActionStimulus(idle, ActiveAction::Count);
        check(!idle.isActionActive(), "Id invalido nao ocupa");
        passiveActionStimulus(idle, PassiveAction::WakeUp);
        check(!idle.isActionActive(), "Acordar nao ocupa");
        // Uma duração nula ou negativa não faz sentido.
        expectError([&] { idle.setActionDuration(0); });
        expectError([&] { idle.setActionDuration(-60); });
    }

    // takeCustomAction agenda os mesmos estímulos que activeActionStimulus.
    {
        Human direct;
        Human custom;
        activeActionStimulus(direct, ActiveAction::Eat);
        custom.takeCustomAction(ActiveAction::Eat);
        for (int minute = 0; minute < 60; ++minute) {
            direct.updateHormones();
            custom.updateHormones();
        }
        check(direct.getHormonalLevels() == custom.getHormonalLevels(),
              "takeCustomAction executa a acao");
        check(deviation(custom, Hormone::Insulin) > 0.0, "Comer via takeCustomAction");
    }

    // Andar (moveStimulus): não é uma ação da Utility AI. Cada chamada é um passo de
    // caminhada leve; noradrenalina e adrenalina ficam num platô enquanto ele anda.
    {
        // Anda `steps` passos para `direction` e depois fica parado `after` passos.
        // Devolve o pico do desvio e o desvio final de cada hormônio.
        auto walk = [](int direction, long steps, long after, Peaks& last) {
            Human human;
            human.setActivity(Activity::Rest);
            Peaks peaks;
            for (long i = 0; i < steps + after; ++i) {
                if (i < steps) moveStimulus(human, direction);
                human.updateHormones();
                for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
                    const double current = deviation(human, hormone);
                    last.value[hormone] = current;
                    if (std::abs(current) > std::abs(peaks.value[hormone])) peaks.value[hormone] = current;
                }
            }
            return std::make_pair(peaks, human.getBody().activity);
        };

        Peaks last;
        // Uma direção fora do enum é ignorada: nada muda, nem a atividade.
        for (int invalid : {-1, +Direction::Count}) {
            const auto [peaks, activity] = walk(invalid, 30, 0, last);
            onlyTouches(peaks, {});
            check(activity == Activity::Rest, "Direcao invalida nao anda");
        }
        // As quatro direções têm o mesmo efeito no corpo (o mapa ainda não existe).
        const auto [left, activityLeft] = walk(Direction::Left, 30, 0, last);
        for (int direction = 0; direction < Direction::Count; ++direction) {
            const auto [peaks, activity] = walk(direction, 30, 0, last);
            onlyTouches(peaks, {Hormone::Noradrenaline, Hormone::Adrenaline});
            check(activity == Activity::Normal, "Andar e atividade Normal");
            for (int hormone = 0; hormone < Hormone::Count; ++hormone) {
                check(peaks[hormone] == left[hormone], "Toda direcao tem o mesmo efeito");
            }
        }
        // 30 min andando: platô de metade do bloco 5.5 (+75% / 600%, +50% / 2000%).
        check(near(left[Hormone::Noradrenaline], 12.5, 0.02), "Noradrenalina em plato ao andar");
        check(near(left[Hormone::Adrenaline], 2.5, 0.02), "Adrenalina em plato ao andar");
        check(left[Hormone::Cortisol] == 0.0, "Caminhada leve nao mexe no cortisol");
        // Andar o dobro do tempo não empilha: o platô fica onde estava.
        const auto [longer, activityLonger] = walk(Direction::Down, 60, 0, last);
        check(near(longer[Hormone::Noradrenaline], left[Hormone::Noradrenaline], 0.001),
              "Andar mais tempo nao empilha");
        // Parado de novo, as catecolaminas voltam à linha de base em minutos.
        walk(Direction::Top, 30, 15, last);
        check(std::abs(last[Hormone::Noradrenaline]) < 0.5 && std::abs(last[Hormone::Adrenaline]) < 0.5,
              "Ao parar, volta a linha de base");
        // Andar não ocupa o indivíduo: a ação que guia a caminhada é que vai ocupar.
        Human walker;
        moveStimulus(walker, Direction::Right);
        check(!walker.isActionActive(), "Andar nao ocupa o individuo");
    }

    return 0;
}
