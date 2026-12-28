#include "TestSupport.h"
#include <cmath>
#include <limits>

#include "Human.h"
#include <utility>

// Confere as seções 6 e 7 de specs/stimulus-parameters.md.

namespace {
constexpr double hour = 3600.0;
constexpr double step = 60.0; // tick calibrado da spec: 1 minuto

struct Condition {
    double timeOfDay = 12 * hour;
    double lux = 400.0;
    double temperature = 22.0;
    bool threat = false;
    double illness = 0.0;
};

// Bebe, como faz ActiveAction::Drink: a água e o peso sobem juntos.
void drink(Human& human, double litres) {
    BodyVars body = human.getBody();
    body.bodyWaterL += litres;
    body.bodyKg += litres;
    human.setBody(body);
}

// Mantém as duas reservas de energia cheias: um indivíduo sempre alimentado.
void feed(Human& human) {
    BodyVars body = human.getBody();
    body.glycogenKcal = BodyActivity::glycogenMaxKcal;
    body.fatKg = BodyActivity::normalFatKg;
    human.setBody(body);
}

// Devolve a água ao normal, como quem bebe à vontade. Sem isso o peso cairia, e
// o gasto de energia (MET x peso) cairia junto.
void hydrate(Human& human) {
    BodyVars body = human.getBody();
    body.bodyKg += 42.0 - body.bodyWaterL;
    body.bodyWaterL = 42.0;
    human.setBody(body);
}

// Energia guardada nas duas reservas, em kcal.
double storedKcal(const Human& human) {
    return human.getBody().glycogenKcal + human.getBody().fatKg * BodyActivity::fatKcalPerKg;
}

double deviation(const Human& human, int hormone) {
    return static_cast<double>(human.getHormonalLevels().at(hormone)) - H0;
}

void prepare(Human& human, const Condition& condition) {
    human.setTimeOfDay(condition.timeOfDay);
    human.setLight(condition.lux);
    human.setTemperature(condition.temperature);
    human.setThreat(condition.threat);
    human.setIllness(condition.illness);
}

// Maior efeito do fator, medido contra um controle sob o mesmo relógio: assim o
// ritmo de 24 h, que atua nos dois, não entra na conta.
double isolate(const Condition& condition, double hours, int hormone,
               bool wakes = false) {
    Human exposed;
    Human control;
    prepare(exposed, condition);
    prepare(control, Condition{condition.timeOfDay});
    if (wakes) passiveActionStimulus(exposed, PassiveAction::WakeUp);

    double largest = 0.0;
    const long steps = std::lround(hours * 60.0);
    for (long i = 0; i < steps; ++i) {
        exposed.updateEnviron();
        exposed.updateHormones(step);
        control.updateEnviron();
        control.updateHormones(step);
        const double difference = deviation(exposed, hormone) - deviation(control, hormone);
        if (std::abs(difference) > std::abs(largest)) largest = difference;
    }
    return largest;
}

// Nível do hormônio em uma hora do dia, depois de dois dias de simulação. O
// indivíduo fica alimentado: sem comer, o jejum somaria cortisol ao ritmo.
double atHour(double targetHour, double lux, int hormone) {
    Human human;
    human.setTimeOfDay(0.0);
    human.setTemperature(22.0);
    human.setLight(lux);
    double level = 0.0;
    for (long minute = 0; minute < 2 * 1440; ++minute) {
        feed(human);
        human.updateEnviron();
        human.updateHormones(step);
        if (std::abs(human.getEnvironment().timeOfDay - targetHour * hour) < step / 2.0) {
            level = deviation(human, hormone);
        }
    }
    return level;
}

// Converte uma porcentagem de H0 em unidades de nível.
double percentOfH0(double percent) { return percent / 100.0 * H0; }

// A força de um estímulo único é aproximada: o pico pode passar do alvo em ~20%.
bool reaches(double peak, double fraction) {
    const double ratio = peak / (fraction * H0);
    return ratio > 0.95 && ratio < 1.25;
}

bool near(double value, double expected, double tolerance) {
    return std::abs(value - expected) <= std::abs(expected) * tolerance;
}
}

int main() {
    Human human;
    const double infinity = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();

    // updateEnviron usa o passo do proprio individuo, que ninguem pode mudar.
    // Ele precisa ser estavel: acima de ~173 s o Euler explode.
    check(isStableStep(calibratedStepSeconds), "O passo fixo e estavel");
    check(step == calibratedStepSeconds, "O teste usa o mesmo passo do Human");

    // As leituras do ambiente ficam no EnvironVars e no BodyVars do individuo.
    human.setLight(1234.0);
    human.setTemperature(-5.0);
    human.setThreat(true);
    human.setIllness(42.0);
    check(human.getEnvironment().lightLux == 1234.0, "Luz gravada no Human");
    check(human.getEnvironment().temperature == -5.0, "Temperatura gravada no Human");
    check(human.getBody().threat, "Ameaca gravada no Human");
    check(human.getBody().illness == 42.0, "Doenca gravada no Human");
    expectError([&] { human.setLight(-1.0); });
    expectError([&] { human.setLight(nan); });
    expectError([&] { human.setTemperature(infinity); });
    expectError([&] { human.setTimeOfDay(nan); });
    expectError([&] { human.setIllness(-1.0); });
    expectError([&] { human.setIllness(101.0); });

    // A hora sempre fica em [0, 24 h).
    human.setTimeOfDay(-1 * hour);
    check(std::abs(human.getEnvironment().timeOfDay - 23 * hour) < 1e-6, "Hora negativa");
    human.setTimeOfDay(25 * hour);
    check(std::abs(human.getEnvironment().timeOfDay - 1 * hour) < 1e-6, "Hora acima de 24 h");

    // Dois indivíduos podem estar sob ambientes diferentes ao mesmo tempo.
    Human other;
    other.setLight(0.0);
    check(human.getEnvironment().lightLux == 1234.0, "Ambiente e por individuo");

    // (7) Os ritmos de 24 h são linha de base, não estímulo enfileirado.
    check(human.getBaseline()[Hormone::Adrenaline] == H0, "Sem ritmo, base em H0");
    human.setTimeOfDay(3 * hour);
    human.setLight(0.0);
    human.updateEnviron(); // a base só muda aqui, não nos setters
    check(human.getBaseline()[Hormone::Melatonin] > H0, "Base da melatonina sobe a noite");
    human.setLight(10000.0);
    human.updateEnviron();
    check(human.getBaseline()[Hormone::Melatonin] < H0 * 1.1, "Luz derruba a base");

    // updateEnviron() avança o relógio no tamanho do passo.
    Human clock;
    clock.setTimeOfDay(0.0);
    clock.updateEnviron();
    check(std::abs(clock.getEnvironment().timeOfDay - step) < 1e-6, "Relogio avanca um passo");

    // (7.1) Cortisol: pico às 08:32 e vale às 20:32. O nível acompanha a
    // base sem atraso, apesar da meia-vida de 108 min.
    const double cortisolMorning = atHour(8.5, 400.0, Hormone::Cortisol);
    const double cortisolEvening = atHour(20.5, 400.0, Hormone::Cortisol);
    const double cortisolTarget = percentOfH0(19.0);
    check(near(cortisolMorning, cortisolTarget, 0.01), "Pico do cortisol as 8:32");
    check(near(cortisolEvening, -cortisolTarget, 0.01), "Vale do cortisol a noite");
    check(cortisolMorning > atHour(13.0, 400.0, Hormone::Cortisol),
          "Cortisol cai depois do pico");

    // A base é o referencial: quem está 20% acima dela continua 20% acima quando
    // ela muda, e quem está em repouso continua em repouso.
    {
        Human relative;
        HormonalLevels levels = relative.getHormonalLevels();
        levels[Hormone::Cortisol] = relative.getBaseline()[Hormone::Cortisol] * 1.2;
        relative.setHormonalLevels(levels);
        for (double newHour : {8.5, 20.5, 3.0}) {
            relative.setTimeOfDay(newHour * hour);
            relative.updateEnviron();
            const auto ratio = [&relative](int hormone) {
                return relative.getHormonalLevels().at(hormone) / relative.getBaseline()[hormone];
            };
            check(near(ratio(Hormone::Cortisol), 1.2, 1e-9), "Distancia relativa mantida");
            check(near(ratio(Hormone::Ghrelin), 1.0, 1e-9), "Repouso acompanha a base");
        }

        // Mover a base não tira o nível da escala.
        levels[Hormone::Cortisol] = hormonTypeMax;
        relative.setHormonalLevels(levels);
        relative.setTimeOfDay(8.5 * hour);
        relative.updateEnviron();
        check(relative.getHormonalLevels().at(Hormone::Cortisol) == hormonTypeMax, "Nivel no maximo");
    }

    // (7.3) Testosterona: pico pela manhã, 20-25% abaixo às 16:00.
    check(atHour(8.0, 400.0, Hormone::Testosterone) >
          atHour(16.0, 400.0, Hormone::Testosterone), "Testosterona cai durante o dia");
    // (7.4) Grelina: zênite à 01:00.
    check(atHour(1.0, 400.0, Hormone::Ghrelin) > atHour(13.0, 400.0, Hormone::Ghrelin),
          "Zenite da grelina a 1 h");
    // (7.4) Prolactina: mais alta durante o sono.
    check(atHour(3.0, 0.0, Hormone::Prolactin) > 0.0, "Prolactina alta de madrugada");
    check(atHour(13.0, 400.0, Hormone::Prolactin) < percentOfH0(0.3), "Prolactina baixa de dia");

    // (6.3) Melatonina: alta no escuro, suprimida pela luz. A resposta é
    // logística no log da iluminância, com ED50 de 50 lux (meio-termo entre os
    // 24.6 lux de Phillips e os ~100 de Zeitzer, que discordam por um fator de 4).
    const double darkNight = atHour(3.0, 0.0, Hormone::Melatonin);
    const double dimNight = atHour(3.0, 50.0, Hormone::Melatonin);
    const double litNight = atHour(3.0, 300.0, Hormone::Melatonin);
    check(darkNight > percentOfH0(78.0), "Melatonina no escuro");
    check(near(dimNight / darkNight, 0.5, 0.1), "ED50 de 50 lux");
    check(litNight < darkNight * 0.1, "300 lux suprimem quase tudo");
    // A luz de uma fogueira fica muito abaixo do ED50: não suprime melatonina.
    check(atHour(3.0, 5.0, Hormone::Melatonin) > darkNight * 0.9, "Fogueira nao suprime");
    // De dia não há melatonina para a luz suprimir.
    check(atHour(13.0, 400.0, Hormone::Melatonin) < percentOfH0(0.3), "Sem melatonina de dia");

    // (6.4) Temperatura, de -20 °C a 40 °C. Frio: noradrenalina e dopamina
    // sobem; a ADRENALINA NÃO MUDA, ao contrário do que diz a tabela do README.
    const Condition cold{12 * hour, 400.0, 0.0};
    const double coldNoradrenaline = isolate(cold, 4, Hormone::Noradrenaline);
    check(near(coldNoradrenaline, percentOfH0(57.7), 0.05), "Noradrenalina a 0 C");
    check(isolate(cold, 4, Hormone::Adrenaline) == 0.0, "Frio nao mexe na adrenalina");
    check(isolate(cold, 4, Hormone::Dopamine) > 0.0, "Dopamina no frio");
    check(isolate(cold, 12, Hormone::Cortisol) > 0.0, "Cortisol sobe quando o corpo esfria");
    const Condition mildCold{12 * hour, 400.0, 10.0};
    check(isolate(mildCold, 4, Hormone::Noradrenaline) < coldNoradrenaline * 0.75,
          "Frio brando responde menos");
    check(isolate(mildCold, 12, Hormone::Cortisol) < 0.0, "Frio brando baixa o cortisol");
    check(isolate(mildCold, 4, Hormone::Prolactin) < 0.0, "Frio baixa a prolactina");
    // Entre dois pontos da tabela, o efeito é interpolado.
    check(near(isolate(Condition{12 * hour, 400.0, 7.5}, 4, Hormone::Noradrenaline),
               percentOfH0((42.7 + 16.7) / 2.0), 0.05), "Interpolacao entre 5 e 10 C");
    // Fora da tabela, vale o ponto mais próximo.
    check(isolate(Condition{12 * hour, 400.0, -30.0}, 4, Hormone::Noradrenaline) ==
          isolate(Condition{12 * hour, 400.0, -20.0}, 4, Hormone::Noradrenaline),
          "Abaixo de -20 C, igual a -20 C");
    // Zona de conforto: nada muda.
    for (double comfort : {22.0, 25.0, 28.0}) {
        const Condition neutral{12 * hour, 400.0, comfort};
        check(isolate(neutral, 4, Hormone::Noradrenaline) == 0.0, "Conforto sem noradrenalina");
        check(isolate(neutral, 4, Hormone::Adrenaline) == 0.0, "Conforto sem adrenalina");
    }
    // Calor: a prolactina sobe, o cortisol desce e a adrenalina sobe um pouco.
    // A noradrenalina não muda, porque os estudos discordam.
    const Condition hot{12 * hour, 400.0, 40.0};
    check(near(isolate(hot, 2, Hormone::Adrenaline), percentOfH0(3.5), 0.05), "Adrenalina no calor");
    check(near(isolate(hot, 4, Hormone::Prolactin), percentOfH0(12.5), 0.05), "Prolactina no calor");
    check(isolate(hot, 12, Hormone::Cortisol) < 0.0, "Calor baixa o cortisol");
    check(isolate(hot, 4, Hormone::Noradrenaline) == 0.0, "Calor sem noradrenalina");
    // O calor responde cada vez mais forte, e não em linha reta a partir do conforto.
    const double warm = isolate(Condition{12 * hour, 400.0, 35.0}, 4, Hormone::Prolactin);
    check(warm > 0.0 && warm < isolate(hot, 4, Hormone::Prolactin) * 0.4, "Calor cresce mais depois de 35 C");
    // O maior efeito do calor é indireto: suor, menos água e vasopressina.
    check(isolate(hot, 8, Hormone::Vasopressin) > isolate(hot, 8, Hormone::Prolactin),
          "Vasopressina domina a resposta ao calor");

    // O platô não pode cair ao basal entre os passos: cada passo
    // precisa continuar de onde o anterior parou.
    {
        Human chilled;
        prepare(chilled, cold);
        double floor = hormonTypeMax;
        double ceiling = 0.0;
        for (long minute = 0; minute < 240; ++minute) {
            chilled.updateEnviron();
            chilled.updateHormones(step);
            if (minute < 120) continue; // Descarta a subida até o platô.
            floor = std::min(floor, deviation(chilled, Hormone::Noradrenaline));
            ceiling = std::max(ceiling, deviation(chilled, Hormone::Noradrenaline));
        }
        check(floor > 0.85 * ceiling, "Plato do frio sem pulsar");
        check(ceiling < hormonTypeMax - H0, "Plato do frio sem saturar");
    }

    // (6.5) Calor: o suor desidrata, o L/kg cai e puxa a vasopressina.
    // A sede é uma pulsão contínua a partir do normal (0,6 L/kg), não um gatilho.
    const Condition heat{12 * hour, 400.0, 40.0};
    check(near(isolate(heat, 8, Hormone::Vasopressin),
               percentOfH0(20.0), 0.1), "Vasopressina no calor");
    {
        Human dry;
        prepare(dry, heat);
        check(dry.getThirsty() == 0.0, "No thirst at the normal water");
        for (long minute = 0; minute < 240; ++minute) {
            dry.updateEnviron();
            dry.updateHormones(step);
        }
        check(dry.getWaterPerKg() < 0.57, "Calor desidrata");
        check(dry.getThirsty() > 2.0, "Sede sobe com a desidratacao");
    }
    check(isolate(Condition{}, 4, Hormone::Vasopressin) == 0.0, "Sem sede, sem AVP");

    // Água do corpo: começa em 0,6 L/kg, o normal.
    {
        Human body;
        check(std::abs(body.getWaterPerKg() - 0.6) < 1e-12, "Comeca em 0,6 L/kg");
        check(body.getThirsty() == 0.0, "Hydrated: thirst 0");
        check(body.getBody().activity == Activity::Normal, "Comeca em atividade normal");
    }
    // A sede comeca no normal (fixada ali, para que hidratado seja sede 0) e a
    // vasopressina, logo abaixo (285 mOsm/kg). As duas respostas sao continuas.
    {
        Human body;
        check(BodyActivity::thirstThreshold == BodyActivity::normalWaterPerKg,
              "Thirst starts at the normal water");
        // Drive 1 of thirst at the loss of 2% of body mass, where health starts to fall.
        BodyVars two = body.getBody();
        two.bodyWaterL = BodyActivity::dehydrationHealthOnset;
        two.bodyKg = 1.0;
        Human lost(body);
        lost.setBody(two);
        check(near(lost.getThirsty() / BodyActivity::thirstScaleCm, 1.0, 1e-12), "Thirst drive 1 at 2% lost");
        check(near(BodyActivity::thirstScaleCm, 2.83, 1e-3), "Thirst scale 2.83 cm");
        check(BodyActivity::vasopressinThreshold < BodyActivity::normalWaterPerKg,
              "Vasopressina comeca abaixo do normal");
        BodyVars low = body.getBody();
        // 0,5933 L/kg: o antigo limite de 291 mOsm/kg, onde a resposta e total.
        low.bodyWaterL = BodyActivity::vasopressinThreshold - BodyActivity::dehydrationRange;
        low.bodyKg = 1.0;
        body.setBody(low);
        check(std::abs(body.getWaterPerKg() - 0.5933) < 1e-4, "Limiar cheio em 0,5933 L/kg");
    }

    // Cada atividade perde a sua quantidade por passo, sem calor.
    for (int activity = 0; activity < Activity::Count; ++activity) {
        Human body;
        prepare(body, Condition{});
        body.setActivity(activity);
        body.updateEnviron();
        check(std::abs(body.getBody().stepWaterLoss -
                       BodyActivity::waterLossPerHour[activity] * step / hour) < 1e-12,
              "Perda de agua por atividade");
    }
    // O calor soma o suor à atividade: metade do máximo a 34 °C, tudo a 40 °C.
    for (double celsius : {34.0, 40.0}) {
        Human body;
        prepare(body, Condition{12 * hour, 400.0, celsius});
        body.updateEnviron();
        const double sweat = (celsius - 28.0) / 12.0 * BodyActivity::maxSweatPerHour;
        check(std::abs(body.getBody().stepWaterLoss -
                       (BodyActivity::waterLossPerHour[Activity::Normal] + sweat) * step / hour) < 1e-12,
              "Calor soma suor");
    }
    // Sem beber, a água e o peso caem juntos, e ninguém se recupera sozinho.
    {
        Human body;
        prepare(body, Condition{});
        for (long minute = 0; minute < 600; ++minute) body.updateEnviron();
        const double lost = 10 * BodyActivity::waterLossPerHour[Activity::Normal];
        check(std::abs(body.getBody().bodyWaterL - (42.0 - lost)) < 1e-9, "Agua cai");
        check(std::abs(body.getBody().bodyKg - (70.0 - lost)) < 1e-9, "Peso cai junto");
        check(body.getWaterPerKg() < 0.6 && body.getThirsty() > 0.6, "Sem beber, sede sobe");
    }
    // Beber soma água e peso; com água a mais, sem sede e sem vasopressina.
    {
        Human body;
        drink(body, 0.5);
        check(body.getBody().bodyWaterL == 42.5 && body.getBody().bodyKg == 70.5,
              "Beber soma agua e peso");
        check(body.getWaterPerKg() > 0.6 && body.getThirsty() == 0.0, "Agua a mais, sem sede");
        expectError([&] { body.setActivity(-1); });
        expectError([&] { body.setActivity(Activity::Count); });
    }
    // Os rins tiram o excesso, até 1 L/h, e não agem quando falta água.
    {
        Human body;
        prepare(body, Condition{});
        body.setActivity(Activity::Rest);
        drink(body, 1.0);
        body.updateEnviron();
        check(std::abs(body.getBody().stepWaterLoss -
                       (BodyActivity::waterLossPerHour[Activity::Rest] + BodyActivity::maxUrinePerHour) * step / hour) < 1e-12,
              "Rins tiram o excesso");
        for (long minute = 1; minute < 60; ++minute) body.updateEnviron();
        check(std::abs(body.getWaterPerKg() - 0.6) < 1e-3, "Rins voltam ao normal");
        body.updateEnviron();
        check(std::abs(body.getBody().stepWaterLoss -
                       BodyActivity::waterLossPerHour[Activity::Rest] * step / hour) < 1e-12,
              "Sem excesso, rins param");
    }
    // Beber mais rápido que os rins leva à hiper-hidratação.
    {
        Human body;
        prepare(body, Condition{});
        for (long minute = 0; minute < 120; ++minute) {
            if (minute % 10 == 0) drink(body, 0.5); // 3 L/h
            body.updateEnviron();
        }
        check(body.getWaterPerKg() > 0.61, "Beber demais dilui o sangue");
    }
    // A água não fica negativa.
    {
        Human body;
        body.setTemperature(40.0);
        BodyVars almostDry = body.getBody();
        almostDry.bodyWaterL = 0.01;
        almostDry.activity = Activity::HighExercise;
        body.setBody(almostDry);
        for (long minute = 0; minute < 10; ++minute) body.updateEnviron();
        check(body.getBody().bodyWaterL == 0.0, "Agua nao fica negativa");
    }

    // (6.6) Energia: duas reservas, glicogênio (rápida) e gordura (lenta).
    {
        Human body;
        check(body.getBody().glycogenKcal == BodyActivity::glycogenMaxKcal, "Comeca com glicogenio cheio");
        check(body.getBody().fatKg == BodyActivity::normalFatKg, "Comeca com a gordura normal");
        // Empty stomach (Q = 0) and full glycogen: the stomach part alone, 0.5.
        check(body.getHungry() == 0.5, "Empty stomach, full glycogen: hunger 0.5");
        // Hunger 1 with half of the glycogen, where starvation starts to take health.
        Human halfway;
        BodyVars half = halfway.getBody();
        half.glycogenKcal = BodyActivity::fastingOnset * BodyActivity::glycogenMaxKcal;
        halfway.setBody(half);
        check(halfway.getHungry() == 1.0, "Hunger drive 1 where starvation starts");
        check(body.getBaseline()[Hormone::Leptin] == H0, "Leptina basal com gordura normal");
    }
    // Cada atividade gasta MET x peso por hora. Com o glicogênio cheio, ele paga
    // a parte dos carboidratos da dieta, e a gordura paga o resto.
    for (int activity = 0; activity < Activity::Count; ++activity) {
        Human body;
        body.setActivity(activity);
        body.updateEnviron();
        const double kcal = BodyActivity::metByActivity[activity] * body.getBody().bodyKg * step / hour;
        check(std::abs(body.getBody().stepEnergyKcal - kcal) < 1e-9, "Gasto por atividade");
        check(std::abs(BodyActivity::glycogenMaxKcal - body.getBody().glycogenKcal -
                       kcal * BodyActivity::carbShare) < 1e-9, "Glicogenio paga a parte dos carboidratos");
    }
    // O dia padrão (8 h Rest, 14 h Normal, 2 h Exercise) gasta cerca de 2730 kcal,
    // e três refeições pagam por ele.
    check(std::abs((8 * BodyActivity::metByActivity[Activity::Rest] +
                    14 * BodyActivity::metByActivity[Activity::Normal] +
                    2 * BodyActivity::metByActivity[Activity::Exercise]) * 70.0 - 2730.0) < 1e-9,
          "Dia padrao de 2730 kcal");
    check(std::abs(3 * BodyActivity::mealKcal - 2730.0) < 0.02 * 2730.0, "Tres refeicoes pagam o dia");
    // A energia se conserva: o que sai das reservas é o que foi gasto.
    {
        Human body;
        const double before = storedKcal(body);
        double spent = 0.0;
        for (long minute = 0; minute < 600; ++minute) {
            body.setActivity(minute < 300 ? Activity::Exercise : Activity::Rest);
            body.updateEnviron();
            spent += body.getBody().stepEnergyKcal;
        }
        check(std::abs(before - storedKcal(body) - spent) < 1e-6, "Energia se conserva");
    }
    // Jejum em atividade normal, bebendo à vontade, contra um controle alimentado
    // sob o mesmo relógio. Leptina -70% em 72 h e cortisol +80% em 5 dias, em %
    // de H0. A grelina não sobe: a subida antes das refeições é antecipatória.
    {
        Human fasting;
        Human fed;
        double ghrelinChange = 0.0;
        double leptinAt24 = 0.0, leptinAt72 = 0.0, cortisolAt120 = 0.0, hungerAt24 = 0.0;
        for (long minute = 1; minute <= 120 * 60; ++minute) {
            hydrate(fasting);
            fasting.updateBody();
            feed(fed);
            hydrate(fed);
            fed.updateBody();
            const auto change = [&](int hormone) {
                return fasting.getHormonalLevels().at(hormone) - fed.getHormonalLevels().at(hormone);
            };
            ghrelinChange = std::max(ghrelinChange, std::abs(change(Hormone::Ghrelin)));
            if (minute == 24 * 60) { leptinAt24 = change(Hormone::Leptin); hungerAt24 = fasting.getHungry(); }
            if (minute == 72 * 60) leptinAt72 = change(Hormone::Leptin);
            if (minute == 120 * 60) cortisolAt120 = change(Hormone::Cortisol);
        }
        check(std::abs(leptinAt24) < percentOfH0(1.0), "Um dia sem comer ainda nao e jejum");
        // After a day, a little more than half of the glycogen is left: just below 1.
        check(hungerAt24 > 0.9 && hungerAt24 < 1.0, "Hunger after one day without food");
        check(near(leptinAt72, percentOfH0(-70.0 / 3.0), 0.05), "Leptina -70% em 72 h");
        check(near(cortisolAt120, percentOfH0(80.0 / 4.0), 0.1), "Cortisol +80% em 5 dias");
        check(ghrelinChange == 0.0, "Jejum nao sobe a grelina");
        check(fasting.getHungry() > 1.4, "High hunger after 5 days");
    }
    // A leptina acompanha a gordura: 10% menos gordura é 10% menos leptina,
    // ou 3,3% de H0.
    {
        Human lean;
        BodyVars body = lean.getBody();
        body.fatKg = 0.9 * BodyActivity::normalFatKg;
        lean.setBody(body);
        lean.updateEnviron();
        check(near(lean.getBaseline()[Hormone::Leptin], H0 - percentOfH0(10.0 / 3.0), 1e-3),
              "Leptina acompanha a gordura");
    }
    // Comer enche o glicogênio e a gordura; com o glicogênio cheio, tudo vira gordura.
    {
        Human hungry;
        BodyVars body = hungry.getBody();
        body.glycogenKcal = 0.0;
        hungry.setBody(body);
        const double before = storedKcal(hungry);
        activeActionStimulus(hungry, ActiveAction::Eat);
        check(hungry.getBody().glycogenKcal == BodyActivity::mealKcal * BodyActivity::carbShare,
              "Carboidratos vao para o glicogenio");
        check(std::abs(storedKcal(hungry) - before - BodyActivity::mealKcal) < 1e-6, "A refeicao inteira e guardada");
        // The stomach part goes to almost 0; the missing glycogen stays (0.775).
        const double stillMissing = 1.0 - hungry.getBody().glycogenKcal / BodyActivity::glycogenMaxKcal;
        check(hungry.getHungry() - stillMissing < 0.01, "Eating silences hunger");

        Human full;
        activeActionStimulus(full, ActiveAction::Eat);
        check(full.getBody().glycogenKcal == BodyActivity::glycogenMaxKcal, "Glicogenio nao passa do maximo");
        check(std::abs(full.getBody().fatKg - BodyActivity::normalFatKg -
                       BodyActivity::mealKcal / BodyActivity::fatKcalPerKg) < 1e-12,
              "Glicogenio cheio: o resto vira gordura");
    }
    // Satiety (Callahan 2004): a meal lowers the ghrelin baseline by Q x 100 / FS,
    // Q fades with 108 min, and hunger comes back when Q falls below about 2.
    {
        Human eater;
        Human control;
        eater.setTimeOfDay(8 * hour);
        control.setTimeOfDay(8 * hour);
        activeActionStimulus(eater, ActiveAction::Eat);
        const double q = eater.getBody().satiety;
        eater.updateEnviron();
        control.updateEnviron();
        const double fade = std::exp(-step / hour * 60.0 / 108.0);
        check(near(eater.getBody().satiety, q * fade, 1e-9), "Satiety fades with 108 min");
        // 39.4% of the measured baseline is 26.3% of H0 (FS 150): ghrelin at 61%.
        check(near(control.getBaseline()[Hormone::Ghrelin] - eater.getBaseline()[Hormone::Ghrelin],
                   eater.getBody().satiety * 100.0 / 150.0, 1e-9), "Ghrelin baseline follows satiety");
        check(near(q * 100.0 / 150.0, percentOfH0(39.4 / 1.5), 0.01), "Ghrelin -39% after a third of the day");
        // The level follows its baseline at once (baseline rescale).
        check(eater.getHormonalLevels().at(Hormone::Ghrelin) < control.getHormonalLevels().at(Hormone::Ghrelin),
              "Ghrelin level falls with the meal");

        // The next meal comes when Q falls below 2: 108 x ln(39.4 / 2) = 322 min,
        // the 321 min of Callahan for this meal size.
        long minutes = 1;
        while (eater.getBody().satiety >= 2.0 && minutes < 1000) {
            eater.updateEnviron();
            ++minutes;
        }
        check(std::abs(minutes - 108.0 * std::log(q / 2.0)) <= 1.0, "Next meal after about 322 min");
        check(minutes > 300 && minutes < 340, "Callahan: 321 min for a third of the day");
        // The stomach part falls with the square of Q: at Q = 4 it is 0.5 / (1 + 4).
        Human q4;
        BodyVars body = q4.getBody();
        body.satiety = 4.0;
        q4.setBody(body);
        check(near(q4.getHungry(), 0.1, 1e-12), "Hunger 0.5 / (1 + (Q / 2)^2)");
        // At Q = 2 the stomach part of hunger is 0.5 / (1 + 1) = 0.25, plus the
        // glycogen spent since the meal.
        const double spent = 1.0 - eater.getBody().glycogenKcal / BodyActivity::glycogenMaxKcal;
        check(near(eater.getHungry() - spent, 0.25, 0.01), "Stomach part half back at Q = 2");
    }
    // Tiredness: it rises during effort and recovers after it.
    {
        Human runner;
        runner.setActivity(Activity::Exercise);
        for (int minute = 0; minute < 30; ++minute) runner.updateEnviron();
        const double effort = (5.0 - 1.5) / (10.0 - 1.5);
        check(near(runner.getBody().tiredness, effort * (1.0 - std::exp(-1.0)), 1e-9), "Tiredness rises with 30 min");
        runner.setActivity(Activity::HighExercise);
        for (int minute = 0; minute < 600; ++minute) runner.updateEnviron();
        check(runner.getBody().tiredness > 0.99 && runner.getBody().tiredness <= 1.0, "Tiredness at most 1");
        const double tired = runner.getBody().tiredness;
        runner.setActivity(Activity::Rest);
        for (int minute = 0; minute < 20; ++minute) runner.updateEnviron();
        check(near(runner.getBody().tiredness, tired * std::exp(-1.0), 1e-9), "Tiredness recovers with 20 min");
        Human walker;
        for (int minute = 0; minute < 600; ++minute) walker.updateEnviron();
        check(walker.getBody().tiredness == 0.0, "Walking does not tire");
    }

    // Três refeições por dia mantêm o indivíduo alimentado: o jejum nunca começa.
    {
        Human routine;
        routine.setTimeOfDay(0.0);
        double lowest = BodyActivity::glycogenMaxKcal;
        for (long minute = 0; minute < 7 * 1440; ++minute) {
            const long clock = minute % 1440;
            if (clock == 7 * 60 || clock == 12 * 60 || clock == 19 * 60) {
                activeActionStimulus(routine, ActiveAction::Eat);
            }
            routine.setActivity(clock < 7 * 60 || clock >= 23 * 60 ? Activity::Rest :
                                clock >= 15 * 60 && clock < 17 * 60 ? Activity::Exercise : Activity::Normal);
            hydrate(routine);
            routine.updateBody();
            lowest = std::min(lowest, routine.getBody().glycogenKcal);
        }
        check(lowest > BodyActivity::fastingOnset * BodyActivity::glycogenMaxKcal, "Tres refeicoes evitam o jejum");
        check(std::abs(routine.getBody().fatKg - BodyActivity::normalFatKg) < 0.1, "Gordura estavel em uma semana");
    }
    // As reservas não ficam negativas.
    {
        Human starving;
        BodyVars body = starving.getBody();
        body.glycogenKcal = 1.0;
        body.fatKg = 0.01;
        body.activity = Activity::HighExercise;
        starving.setBody(body);
        for (long minute = 0; minute < 60; ++minute) starving.updateEnviron();
        check(starving.getBody().glycogenKcal >= 0.0, "Glicogenio nao fica negativo");
        check(starving.getBody().fatKg == 0.0, "Gordura nao fica negativa");
        check(starving.getHungry() <= 1.5, "Hunger at most 1.5");
    }

    // Health (healthMonitor): dehydration and starvation take a little every second,
    // in proportion to how strong they are.
    {
        Human healthy;
        check(healthy.getBody().health == BodyActivity::maxHealth, "Starts healthy");
        // Hydrated and fed: nothing is lost.
        for (long minute = 0; minute < 24 * 60; ++minute) {
            hydrate(healthy);
            feed(healthy);
            healthy.updateBody();
        }
        check(healthy.getBody().health == BodyActivity::maxHealth, "Hydrated and fed: no loss");

        // One step at a known dehydration: 0.0098 x L/kg below 0.592 x 60 s.
        const auto oneStep = [](double waterPerKg, double glycogenKcal) {
            Human h;
            BodyVars body = h.getBody();
            const double rest = body.bodyKg - body.bodyWaterL;
            body.bodyWaterL = rest * waterPerKg / (1.0 - waterPerKg);
            body.bodyKg = rest + body.bodyWaterL;
            body.glycogenKcal = glycogenKcal;
            body.activity = Activity::Rest;
            h.setBody(body);
            h.updateBody();
            // The loss is read on the water after the step, as healthMonitor() does.
            return std::pair<double, double>{BodyActivity::maxHealth - h.getBody().health, h.getWaterPerKg()};
        };
        const auto [dryLoss, dryWater] = oneStep(0.58, BodyActivity::glycogenMaxKcal);
        check(near(dryLoss, 0.0098 * (0.592 - dryWater) * step, 1e-9),
              "Dehydration: 0.0098 per s per L/kg below 0.592");
        const auto [drierLoss, drierWater] = oneStep(0.56, BodyActivity::glycogenMaxKcal);
        check(near(drierLoss / dryLoss, (0.592 - drierWater) / (0.592 - dryWater), 1e-9),
              "Loss proportional to dehydration");
        // Thirsty but above 2% of body mass lost: no loss.
        const auto [wetLoss, wetWater] = oneStep(0.5925, BodyActivity::glycogenMaxKcal);
        check(wetLoss == 0.0 && wetWater < BodyActivity::thirstThreshold, "Thirsty, under 2% lost: no loss");

        // Starvation: empty glycogen costs 4.3e-5 per s; half of it, nothing.
        Human starving;
        BodyVars empty = starving.getBody();
        empty.glycogenKcal = 0.0;
        starving.setBody(empty);
        starving.updateBody();
        const double g = starving.getBody().glycogenKcal / BodyActivity::glycogenMaxKcal;
        check(near(BodyActivity::maxHealth - starving.getBody().health, 4.3e-5 * (0.5 - g) / 0.5 * step, 1e-9),
              "Starvation: 4.3e-5 per s with the glycogen empty");
        Human half;
        BodyVars halfBody = half.getBody();
        halfBody.glycogenKcal = 0.5 * BodyActivity::glycogenMaxKcal + 10.0;
        half.setBody(halfBody);
        half.updateBody();
        check(half.getBody().health == BodyActivity::maxHealth, "Half the glycogen left: no loss");

        // No water at Normal activity: dead in about 4 days.
        Human thirsty;
        long minute = 0;
        while (thirsty.getBody().health > 0.0 && minute < 10 * 1440) {
            feed(thirsty);
            thirsty.setActivity(Activity::Normal);
            thirsty.updateBody();
            ++minute;
        }
        check(minute > 94 * 60 && minute < 98 * 60, "No water: dead in about 96 h");
        thirsty.updateBody();
        check(thirsty.getBody().health == 0.0, "Health does not go below 0");

        // No food at Normal activity, drinking freely: dead in about 30 days, when the
        // fat runs out.
        Human hungry;
        minute = 0;
        double lowest = BodyActivity::maxHealth;
        bool falling = true;
        while (hungry.getBody().health > 0.0 && minute < 40 * 1440) {
            hydrate(hungry);
            hungry.setActivity(Activity::Normal);
            hungry.updateBody();
            falling = falling && hungry.getBody().health <= lowest;
            lowest = hungry.getBody().health;
            ++minute;
        }
        check(falling, "Health never comes back");
        check(minute > 28 * 1440 && minute < 31 * 1440, "No food: dead in about 30 days");
        check(hungry.getBody().fatKg < 0.2, "Dies when the fat is almost gone");
    }

    // (6.4, 5.6) Ameaça: catecolaminas e cortisol enquanto durar.
    const Condition threat{12 * hour, 400.0, 22.0, true};
    check(near(isolate(threat, 2, Hormone::Adrenaline),
               percentOfH0(25.0), 0.1), "Adrenalina na ameaca");
    check(near(isolate(threat, 2, Hormone::Noradrenaline),
               percentOfH0(76.0), 0.1), "Noradrenalina na ameaca");
    check(near(isolate(threat, 12, Hormone::Cortisol),
               percentOfH0(30.0), 0.05), "Cortisol na ameaca");

    // O cortisol sobe durante a ameaça, volta ao normal depois dela e sobe de novo
    // em uma ameaça nova.
    {
        Human exposed;
        prepare(exposed, threat);
        for (int minute = 0; minute < 60; ++minute) {
            exposed.updateEnviron();
            exposed.updateHormones(step);
        }
        const double sustained = deviation(exposed, Hormone::Cortisol);
        exposed.setThreat(false);
        for (int minute = 0; minute < 600; ++minute) {
            exposed.updateEnviron();
            exposed.updateHormones(step);
        }
        const double calm = deviation(exposed, Hormone::Cortisol);
        exposed.setThreat(true);
        double again = calm;
        for (int minute = 0; minute < 60; ++minute) {
            exposed.updateEnviron();
            exposed.updateHormones(step);
            again = std::max(again, deviation(exposed, Hormone::Cortisol));
        }
        check(sustained > calm, "Cortisol cai depois da ameaca");
        check(again > calm, "Nova ameaca dispara de novo");
    }

    // As condições agem já no primeiro passo e somem quando acabam.
    {
        Human brief;
        brief.setThreat(true);
        brief.updateEnviron();
        brief.updateHormones(step);
        const double first = deviation(brief, Hormone::Adrenaline);
        check(first > 0.0, "Ameaca age no primeiro passo");
        brief.setThreat(false);
        brief.updateEnviron();
        brief.updateHormones(step);
        check(deviation(brief, Hormone::Adrenaline) < first, "Ameaca para no passo seguinte");

        brief.setIllness(50.0);
        check(brief.getBody().ill, "Doenca ativa");
        brief.setIllness(0.0);
        check(!brief.getBody().ill, "Doenca curada");
    }

    // (6.7) Doença: cortisol e noradrenalina sobem, proporcionais à gravidade.
    const Condition sick{12 * hour, 400.0, 22.0, false, 100.0};
    const Condition mild{12 * hour, 400.0, 22.0, false, 50.0};
    check(near(isolate(sick, 12, Hormone::Cortisol),
               percentOfH0(20.0), 0.05), "Cortisol na doenca");
    check(near(isolate(sick, 4, Hormone::Noradrenaline),
               percentOfH0(10.0), 0.15), "Noradrenalina na doenca");
    check(near(isolate(mild, 12, Hormone::Cortisol),
               percentOfH0(10.0), 0.05), "Doenca proporcional");
    check(isolate(Condition{}, 4, Hormone::Cortisol) == 0.0, "Sem doenca, sem cortisol");

    // (7.1) Resposta do cortisol ao despertar, sobre a curva circadiana. Não é
    // uma ação: é consequência da transição sono-vigília.
    check(reaches(isolate(Condition{7 * hour}, 4, Hormone::Cortisol, true), 0.10),
          "Cortisol ao acordar");

    // (6.1) Pressão de sono: a adenosina segue o Processo S. S vai de 0 a 1 e
    // aparece como H0 x (1 + S). Acordado, S sobe com 18,2 h; dormindo, cai com 4,2 h.
    {
        const auto pressure = [](const Human& h) { return deviation(h, Hormone::Adenosine) / H0; };
        const auto awake = [](double s, double hours) { return 1.0 - (1.0 - s) * std::exp(-hours / 18.2); };

        // Começa descansado (S = 0) e sobe sozinho enquanto está acordado.
        Human human;
        check(pressure(human) == 0.0, "Comeca descansado");
        double previous = 0.0;
        bool rising = true;
        for (int minute = 0; minute < 16 * 60; ++minute) {
            human.updateBody();
            rising = rising && pressure(human) > previous;
            previous = pressure(human);
        }
        check(rising, "Adenosina sobe acordado");
        check(near(pressure(human), awake(0.0, 16.0), 1e-9), "Processo S acordado (16 h)");
        // Uma constante de tempo acordado: 1 - 1/e, ou 63%.
        check(near(awake(0.0, 18.2), 1.0 - std::exp(-1.0), 1e-12), "Constante de 18,2 h");

        // Sleepiness: (S - lower) / 0.5, with lower = 0.17 + 0.1 cos(2 pi (hour - 16) / 24).
        // After 16 h awake from noon it is 04:00, where lower = 0.07.
        const double clock = std::cos(2.0 * hormonePi * (4.0 - 16.0) / 24.0);
        check(near(human.getSleepy(), (pressure(human) - (0.17 + 0.1 * clock)) / 0.5, 1e-9), "Sleepiness formula");
        check(human.getSleepy() > 1.0, "Sleepy after 16 h awake at 04:00");
        Human rested;
        check(rested.getSleepy() < 0.0, "Rested at noon: not sleepy");

        // Dormir liga o sono e a adenosina cai. Sleep ends when sleepiness reaches 0.
        const double beforeSleep = pressure(human);
        activeActionStimulus(human, ActiveAction::Sleep);
        check(human.getBody().sleep, "Sleep liga o sono");
        long slept = 0;
        double lastSleepy = human.getSleepy();
        bool exact = true;
        while (human.getBody().sleep && slept < 20 * 60) {
            lastSleepy = human.getSleepy();
            human.updateBody();
            ++slept;
            if (human.getBody().sleep) {
                exact = exact && near(pressure(human), beforeSleep * std::exp(-slept / 60.0 / 4.2), 1e-9);
            }
        }
        check(exact, "Processo S dormindo");
        check(!human.getBody().sleep && !human.isActionActive(), "Wakes up by itself");
        check(lastSleepy > 0.0 && human.getSleepy() <= 0.0, "Wakes up when sleepiness reaches 0");
        check(slept < BodyActivity::maxSleepHours * 60, "Wakes before the safety limit");
        // Lying down at 04:00 with S = 0.585: S falls as 0.585 exp(-t / 4.2 h) and
        // meets the lower threshold, which rises in the morning, after 5.5 h (09:31).
        long expectedSleep = 0;
        for (double s = beforeSleep, lower = -1.0; s > lower; ++expectedSleep) {
            s *= std::exp(-1.0 / 60.0 / 4.2);
            lower = 0.17 + 0.1 * std::cos(2.0 * hormonePi * (4.0 + (expectedSleep + 1) / 60.0 - 16.0) / 24.0);
        }
        check(std::abs(slept - expectedSleep) <= 1, "Wakes where S meets the lower threshold");
        check(slept > 5 * 60 && slept < 6 * 60, "Lying down at 04:00: wakes after 5.5 h");
        check(pressure(human) < 0.25, "Acorda quase descansado");

        // A rested individual who lies down wakes up in the first step.
        Human early;
        activeActionStimulus(early, ActiveAction::Sleep);
        early.updateBody();
        check(!early.getBody().sleep && !early.isActionActive(), "Rested: wakes at once");

        // Sem dormir, S tende a 1 e nunca passa do máximo.
        Human tired;
        for (int minute = 0; minute < 5 * 24 * 60; ++minute) tired.updateBody();
        check(pressure(tired) > 0.99 && pressure(tired) <= 1.0, "Sem dormir, pressao maxima");
        check(tired.getHormonalLevels().at(Hormone::Adenosine) <= hormonTypeMax, "Adenosina no maximo da escala");

        // O despertar da noite soma cortisol, comparado a quem nunca dormiu. Both stay
        // awake 16 h first, so the sleeper has a night to sleep.
        Human sleeper;
        Human awakeOnly;
        for (int minute = 0; minute < 16 * 60; ++minute) {
            sleeper.updateBody();
            awakeOnly.updateBody();
        }
        activeActionStimulus(sleeper, ActiveAction::Sleep);
        double wakeCortisol = 0.0;
        long sinceWake = -1;
        for (int minute = 0; minute < 12 * 60 && sinceWake < 120; ++minute) {
            sleeper.updateBody();
            awakeOnly.updateBody();
            if (sinceWake < 0 && !sleeper.getBody().sleep) sinceWake = 0;
            if (sinceWake >= 0) {
                ++sinceWake;
                wakeCortisol = std::max(wakeCortisol,
                    deviation(sleeper, Hormone::Cortisol) - deviation(awakeOnly, Hormone::Cortisol));
            }
        }
        check(wakeCortisol > percentOfH0(5.0), "Acordar da noite dispara o cortisol");
    }

    return 0;
}
