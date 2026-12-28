#include "Human.h"
#include <iostream>
#include <iterator>
#include <limits>

// ----------------------- INIT -----------------------

Human::Human() {
	// Random initial genes: the instinct gains first (row instinctRow), in their own
	// range, then the action weights of the Utility AI.
	if(this->cromossomial.size() != 0) this->cromossomial.clear();
	std::uniform_real_distribution<double> gain(instinctGainMin, instinctGainMax);
	std::vector<double> instinctWeights;
	for(int i = 0; i < PrimitiveAction::Count; i++){
		instinctWeights.push_back(gain(rng));
	}
	this->cromossomial.push_back(instinctWeights);
	std::vector<double> actionWeights;
	for(int i = 0; i < ActiveAction::Count; i++){
		for(int j = 0; j < Hormone::Count; j++) {
			actionWeights.push_back(static_cast<double>(randomWeight()) / 10.0);
		}
		this->cromossomial.push_back(actionWeights);
		actionWeights.clear();
	}
}

Human::Human(const Chromosome& chromosome) : cromossomial(chromosome) {
	validateChromosome(cromossomial);
}

// ----------------------- STIMULUS AND HORMONES -----------------------

// Apply Stimulus to the Stimulus Queue
void Human::applyStimulus(int hormone, double strength, bool positive, double peakMinutes, double latency) {
	::applyStimulus(this->stimulusQueue, hormone, strength, positive, peakMinutes, this->step, latency);
	// :: means -> "Search in global scope"
}

// Hold a hormone level (plateau)
void Human::applyPersistentStimulus(int hormone, double shift, double minutes, double step) {
	::applyPersistentStimulus(stimulusQueue, hormone, shift, minutes, step);
}

void Human::updateBody(){
    updateEnviron();
    updateHormones(this->step);
    healthMonitor();
    if(this->actionRemainingSeconds > 0){
        if(this->step > this->actionRemainingSeconds)  this->actionRemainingSeconds = 0;
        else this->actionRemainingSeconds -= this->step;
    }

    // Sleep ends when the sleepiness falls to 0 (S at the lower threshold), or at
    // the safety limit of the action. The individual wakes up, and the cortisol
    // awakening response follows on its own (spec 7.1).
    if(this->bodyVars.sleep && (this->actionRemainingSeconds == 0 || getSleepy() <= 0.0)){
        this->actionRemainingSeconds = 0;
        this->bodyVars.sleep = false;
        passiveActionStimulus(*this, PassiveAction::WakeUp);
    }
}

void Human::updateHormones(double step) {
	hormonalUpdate(hormonalLevels, stimulusQueue, step, hormonalBaseline);
}

// ----------------------- ACTIONS -----------------------

void Human::instinctBehavior() {
    // Don't do anything if there is some active action. Sleep is an action, so it
    // blocks everything until it ends.
    if(this->actionRemainingSeconds != 0) return;

	validateChromosome(cromossomial);
	const std::vector<double>& gains = cromossomial[instinctRow];

	// Each drive is 0 with no need, 1 where putting it off starts to cost, and more
	// when late: the same urgency for all (see BodyActivity.h, Instinct drives).
	const double celsius = this->environVars.temperature;
	double drives[PrimitiveAction::Count];
	drives[PrimitiveAction::Sleep]       = getSleepy();
	drives[PrimitiveAction::Eat]         = getHungry();
	drives[PrimitiveAction::Drink]       = getThirsty() / BodyActivity::thirstScaleCm;
	drives[PrimitiveAction::Rest]        = this->bodyVars.tiredness;
	drives[PrimitiveAction::ShelterCold] = std::clamp(
		(BodyActivity::coldOnset - celsius) / (BodyActivity::coldOnset - BodyActivity::coldFull), 0.0, 1.0);
	drives[PrimitiveAction::ShelterHeat] = std::clamp(
		(celsius - BodyActivity::sweatOnset) / (BodyActivity::sweatFull - BodyActivity::sweatOnset), 0.0, 1.0);

	// Pressure = scale x gain x drive^2: almost nothing early in the day, a lot
	// when the need is late. The gain is clamped, so it cannot switch a drive off.
	double pressure[ActiveAction::Count] = {};
	const int pressed[PrimitiveAction::Count] = {
		ActiveAction::Sleep, ActiveAction::Eat, ActiveAction::Drink,
		ActiveAction::Rest, ActiveAction::Shelter, ActiveAction::Shelter,
	};
	for(int i = 0; i < PrimitiveAction::Count; i++){
		const double drive = std::max(drives[i], 0.0);
		const double gain = std::clamp(gains[i], instinctGainMin, instinctGainMax);
		pressure[pressed[i]] += instinctPressureScale * gain * drive * drive;
	}

	// Utility AI score (as in takeAction()) plus the pressure. The individual stays
	// free: an action that is worth enough still wins over a need.
	int best = 0;
	double bestScore = -std::numeric_limits<double>::infinity();
	for(int i = 0; i < ActiveAction::Count; i++){
		double score = pressure[i];
		for(int j = 0; j < Hormone::Count; j++){
			score += cromossomial[firstActionRow + i][j] * (hormonalLevels.at(j) / hormonTypeMax);
		}
		if(score > bestScore){ // a tie goes to the lower id
			bestScore = score;
			best = i;
		}
	}
	takeCustomAction(best);
}

void Human::takeAction() {
    // Don't do anything if there is some active action.
    if(this->actionRemainingSeconds != 0) return;

	validateChromosome(cromossomial);
	uint8_t bestActionId = 0;
	double bestActionScore = -std::numeric_limits<double>::infinity();

	for(int i = 0; i < ActiveAction::Count; i++){
		double actionScore = 0;
		for(int j = 0; j < Hormone::Count; j++) {
			// Level as a fraction of the maximum: 0 to 1.
			actionScore += cromossomial[firstActionRow + i][j] *
			               (hormonalLevels.at(j) / hormonTypeMax);
		}
		if(actionScore > bestActionScore){
			bestActionScore = actionScore;
			bestActionId = (uint8_t)(i);
		}
	}

	std::cout << "Action taken: " << activeActionMap.byId(bestActionId) << std::endl;
	activeActionStimulus(*this, bestActionId);
}

void Human::takeCustomAction(int actionId){
    // Don't do anything if there is some active action.
    if(this->actionRemainingSeconds != 0) return;

	if (actionId >= 0 && actionId < ActiveAction::Count) {
		std::cout << "Action taken: " << activeActionMap.byId(actionId) << std::endl;
		activeActionStimulus(*this, actionId);
	}
}

// ----------------------- POSITION -----------------------

void Human::setPosition(int x, int y){
	// There is no map yet, so this does nothing.
	(void) x;
	(void) y;
}

// ----------------------- ENVIRONMENT (FUNCTIONS) -----------------------

// Holds the plateau of BodyActivity::temperatureEffects at the current temperature,
// interpolated between the two closest rows.
// TODO: habituation. The cold response should weaken after about 5 days;
// without it, individuals in cold biomes stay permanently stressed.
void Human::applyTemperatureEffect() {
    const auto& table = BodyActivity::temperatureEffects;
    const std::size_t last = std::size(table) - 1;
    const double celsius = std::clamp(this->environVars.temperature, table[0].celsius, table[last].celsius);

    // Finds the two rows around the temperature.
    std::size_t row = 0;
    while (row + 1 < last && celsius > table[row + 1].celsius) ++row;
    const auto& low = table[row];
    const auto& high = table[row + 1];
    const double fraction = (celsius - low.celsius) / (high.celsius - low.celsius);

    const auto hold = [&](int hormone, double lowPercent, double highPercent) {
        const double percent = lowPercent + (highPercent - lowPercent) * fraction;
        if (percent == 0.0) return;
        this->applyPersistentStimulus(hormone, levelUnits(percent, H0), this->step / secondsPerMinute, this->step);
    };
    hold(Hormone::Noradrenaline, low.noradrenaline, high.noradrenaline);
    hold(Hormone::Dopamine, low.dopamine, high.dopamine); // P
    hold(Hormone::Adrenaline, low.adrenaline, high.adrenaline);
    hold(Hormone::Cortisol, low.cortisol, high.cortisol);
    hold(Hormone::Prolactin, low.prolactin, high.prolactin);
}

// Loses water by activity and heat, lets the kidneys remove what is above normal,
// and then holds the vasopressin that the remaining water calls for.
void Human::applyHydrationEffect() {
    const double minutes = this->step / secondsPerMinute;

    // Water out: the activity, plus the sweat of the heat.
    const double heat = std::clamp(
        (this->environVars.temperature - BodyActivity::sweatOnset) / (BodyActivity::sweatFull - BodyActivity::sweatOnset), 0.0, 1.0);
    const double perHour = BodyActivity::waterLossPerHour[this->bodyVars.activity] + heat * BodyActivity::maxSweatPerHour;
    double loss = perHour * minutes / 60.0;

    // The kidneys remove what is above normal. Water changes the body mass by the same
    // amount, so the rest of the body is constant: the normal water is what gives
    // normalWaterPerKg with that rest.
    const double rest = this->bodyVars.bodyKg - this->bodyVars.bodyWaterL;
    const double normalWater = BodyActivity::normalWaterPerKg * rest / (1.0 - BodyActivity::normalWaterPerKg);
    const double excess = this->bodyVars.bodyWaterL - loss - normalWater;
    if (excess > 0.0) loss += std::min(excess, BodyActivity::maxUrinePerHour * minutes / 60.0);

    loss = std::min(loss, this->bodyVars.bodyWaterL); // Cannot lose more water than there is
    this->bodyVars.stepWaterLoss = loss;
    this->bodyVars.bodyWaterL -= loss;
    this->bodyVars.bodyKg -= loss; // 1 L of water weighs 1 kg

    // Below the threshold the blood is concentrated enough to call for vasopressin.
    const double missing = BodyActivity::vasopressinThreshold - getWaterPerKg();
    if (missing <= 0.0) return;
    const double fraction = std::min(1.0, missing / BodyActivity::dehydrationRange);
    this->applyPersistentStimulus(Hormone::Vasopressin, levelUnits(fraction * BodyActivity::dehydrationPercent, H0), minutes, this->step);
}

// Spends the energy of the step from the two reserves, and then holds the fasting
// response that the glycogen left calls for.
void Human::applyHungryEffect() {
    const double minutes = this->step / secondsPerMinute;

    // Energy out: MET x body mass, per hour.
    const double kcal = BodyActivity::metByActivity[this->bodyVars.activity] * this->bodyVars.bodyKg * minutes / 60.0;

    // Glycogen pays the diet's carbohydrate share while it is full, and less as it
    // empties. Fat pays the rest, and lasts weeks.
    const double glycogenFraction = this->bodyVars.glycogenKcal / BodyActivity::glycogenMaxKcal;
    const double fromGlycogen = std::min(kcal * BodyActivity::carbShare * glycogenFraction, this->bodyVars.glycogenKcal);
    const double fromFat = std::min(kcal - fromGlycogen, this->bodyVars.fatKg * BodyActivity::fatKcalPerKg);
    this->bodyVars.glycogenKcal -= fromGlycogen;
    this->bodyVars.fatKg -= fromFat / BodyActivity::fatKcalPerKg;
    // TODO: when fat runs out, the rest is not paid. Starvation belongs to the death model.
    this->bodyVars.stepEnergyKcal = fromGlycogen + fromFat;

    // Tiredness moves towards the share of effort of the activity (see BodyActivity.h).
    const double* met = BodyActivity::metByActivity;
    const double effort = std::clamp((met[this->bodyVars.activity] - met[Activity::Normal]) /
                                     (met[Activity::HighExercise] - met[Activity::Normal]), 0.0, 1.0);
    const double tau = effort > this->bodyVars.tiredness
        ? BodyActivity::tirednessRiseMinutes : BodyActivity::tirednessRecoveryMinutes;
    this->bodyVars.tiredness = effort + (this->bodyVars.tiredness - effort) * std::exp(-minutes / tau);

    // The satiety of the last meals fades (Callahan 2004, see BodyActivity.h).
    this->bodyVars.satiety *= std::exp(-minutes / BodyActivity::satietyFadeMinutes);

    // The less glycogen is left, the longer the fast: leptin falls and cortisol rises.
    const double left = this->bodyVars.glycogenKcal / BodyActivity::glycogenMaxKcal;
    if (left >= BodyActivity::fastingOnset) return;
    const auto progress = [left](double full) {
        return std::clamp((BodyActivity::fastingOnset - left) / (BodyActivity::fastingOnset - full), 0.0, 1.0);
    };
    this->applyPersistentStimulus(Hormone::Leptin,
        levelUnits(progress(BodyActivity::leptinFastingFull) * BodyActivity::leptinFastingPercent, H0), minutes, this->step);
    this->applyPersistentStimulus(Hormone::Cortisol,
        levelUnits(progress(BodyActivity::cortisolFastingFull) * BodyActivity::cortisolFastingPercent, H0), minutes, this->step);
    // TODO: fasting also delays the cortisol peak by about 2 h (spec 6.6).
}

// Moves adenosine one step along Process S: it rises towards 1 while awake and falls
// towards 0 while asleep. The level itself carries S, so nothing else is stored, and
// anything else that raises adenosine also adds to the sleep pressure.
void Human::applySleepEffect() {
    const double minutes = this->step / secondsPerMinute;
    const double stepHours = this->step / 3600.0;
    const int adenosine = Hormone::Adenosine;

    // Level units of S = 1: from H0 to the maximum.
    const double unit = H0 * BodyActivity::adenosineFullScale / 100.0;
    const double level = this->hormonalLevels[adenosine];
    const double pressure = std::clamp((level - H0) / unit, 0.0, 1.0);
    const double next = this->bodyVars.sleep
        ? pressure * std::exp(-stepHours / BodyActivity::sleepPressureFallHours)
        : 1.0 - (1.0 - pressure) * std::exp(-stepHours / BodyActivity::sleepPressureRiseHours);

    // updateHormones() pulls the level back to its baseline at kDecay. This step's
    // stimulus pays that pull and adds the move of S, so the level lands exactly on
    // Process S. A plateau of `shift` adds shift x k x h in the step.
    const double kh = kDecay[adenosine] * minutes;
    const double pull = (this->hormonalBaseline[adenosine] - level) * std::min(1.0, kh);
    const double move = (H0 + next * unit) - level - pull;
    this->applyPersistentStimulus(adenosine, move / kh, minutes, this->step);
}

// Takes the health of one step from each cause that can kill. Each costs a small
// amount per second, in proportion to its strength (see BodyActivity.h, Health).
void Human::healthMonitor() {
    // Dehydration: L/kg below the loss of 2% of body mass.
    const double dehydration = std::max(0.0, BodyActivity::dehydrationHealthOnset - getWaterPerKg());
    // Starvation: the glycogen missing below half, from 0 to 1 (as in getHungry()).
    const double glycogen = this->bodyVars.glycogenKcal / BodyActivity::glycogenMaxKcal;
    const double starvation = std::clamp(
        (BodyActivity::fastingOnset - glycogen) / BodyActivity::fastingOnset, 0.0, 1.0);

    const double loss = (BodyActivity::dehydrationHealthPerSecond * dehydration +
                         BodyActivity::starvationHealthPerSecond * starvation) * this->step;
    this->bodyVars.health = std::max(0.0, this->bodyVars.health - loss);
}

void Human::applyThreatEffect() {
    if (!this->bodyVars.threat) return;
    const double minutes = this->step / secondsPerMinute;
    this->applyPersistentStimulus(Hormone::Adrenaline, levelUnits(BodyActivity::threatAdrenaline, H0), minutes, this->step);
    this->applyPersistentStimulus(Hormone::Noradrenaline, levelUnits(BodyActivity::threatNoradrenaline, H0), minutes, this->step);
    this->applyPersistentStimulus(Hormone::Cortisol, levelUnits(BodyActivity::threatCortisol, H0), minutes, this->step);
}

void Human::applyIllnessEffect() {
    if (!this->bodyVars.ill) return;
    const double minutes = this->step / secondsPerMinute;
    const double severity = this->bodyVars.illness / 100.0;
    this->applyPersistentStimulus(Hormone::Cortisol, levelUnits(severity * BodyActivity::illnessCortisol, H0), minutes, this->step);
    this->applyPersistentStimulus(Hormone::Noradrenaline, levelUnits(severity * BodyActivity::illnessNoradrenaline, H0), minutes, this->step);
    // Adenosine should also rise, but the spec gives no value.
}

// 24 h wave that peaks at acrophase. nightOnly removes its negative half.
double Human::circadian(double amplitude, double acrophase, bool nightOnly) const {
    const double wave = amplitude * std::cos(2.0 * hormonePi * (hours(this->environVars.timeOfDay) - acrophase) / 24.0);
    return nightOnly ? std::max(0.0, wave) : wave;
}

// ----------------------- ENVIRONMENT (SET) -----------------------

void Human::setTimeOfDay(double secondsSinceMidnight){
	if (!std::isfinite(secondsSinceMidnight)) {
        throw std::invalid_argument("Hour must be finite (seconds since mid-night)");
    }
    this->environVars.timeOfDay = std::fmod(secondsSinceMidnight, BodyActivity::secondsPerDay);
    if (this->environVars.timeOfDay < 0.0) this->environVars.timeOfDay += BodyActivity::secondsPerDay;
}

void Human::setLight(double lux) {
    if (!std::isfinite(lux) || lux < 0.0) {
        throw std::invalid_argument("Iluminancia deve ser finita e nao negativa");
    }
    this->environVars.lightLux = lux;
}

void Human::setTemperature(double celsius) {
    if (!std::isfinite(celsius)) throw std::invalid_argument("Temperatura deve ser finita");
    this->environVars.temperature = celsius;
}

void Human::setThreat(bool threat) {
    this->bodyVars.threat = threat;
}

void Human::setIllness(double severity) {
    if (!std::isfinite(severity) || severity < 0.0 || severity > 100.0) {
        throw std::invalid_argument("Gravidade da doenca deve estar entre 0 e 100");
    }
    this->bodyVars.illness = severity;
    this->bodyVars.ill = severity > 0.0;
}

void Human::setActivity(int activity) {
    if (activity < 0 || activity >= Activity::Count) throw std::invalid_argument("Atividade invalida");
    this->bodyVars.activity = activity;
}

void Human::setActionDuration(int t){
    if(t <= 0) throw std::invalid_argument("Invalid action duration");
    this->actionRemainingSeconds = t;
}

// ----------------------- GET (Environment) -----------------------

// From the measured thirst law, converted to L/kg (see BodyActivity.h).
double Human::getThirsty() const {
    return std::max(0.0, BodyActivity::thirstSlope * (BodyActivity::thirstThreshold - getWaterPerKg()));
}

double Human::getHungry() const {
    // Silenced by the satiety of the last meal: 0.5 with an empty stomach.
    const double half = this->bodyVars.satiety / BodyActivity::satietyHungerHalf;
    const double stomach = BodyActivity::stomachHungerShare / (1.0 + half * half);
    // Missing glycogen: 0 when full, 0.5 at half (where starvation starts to cost,
    // so an empty stomach there is hunger 1), 1 when it is empty.
    const double glycogen = this->bodyVars.glycogenKcal / BodyActivity::glycogenMaxKcal;
    const double missing = std::clamp(1.0 - glycogen, 0.0, 1.0);
    return stomach + missing;
}

double Human::getSleepy() const {
    // S is read on the adenosine level, as in applySleepEffect().
    const double unit = H0 * BodyActivity::adenosineFullScale / 100.0;
    const double pressure = std::clamp((this->hormonalLevels.at(Hormone::Adenosine) - H0) / unit, 0.0, 1.0);
    // Both thresholds follow the 24 h clock.
    const double clock = std::cos(2.0 * hormonePi *
        (hours(this->environVars.timeOfDay) - BodyActivity::sleepThresholdPeakHour) / 24.0);
    const double lower = BodyActivity::sleepLowerThreshold + BodyActivity::sleepThresholdAmplitude * clock;
    return (pressure - lower) / BodyActivity::sleepThresholdGap;
}

double Human::getWaterPerKg() const {
    return this->bodyVars.bodyWaterL / this->bodyVars.bodyKg;
}

// ----------------------- ENVIRONMENT (UPDATE BASELINE) -----------------------

// The step is the individual's own, fixed at calibratedStepSeconds (60 s), which is
// below the stability limit of about 173 s. Nothing can change it, so it is not checked.
void Human::updateEnviron() {
    this->environVars.timeOfDay = std::fmod(this->environVars.timeOfDay + this->step, BodyActivity::secondsPerDay);

    // Each active factor holds a plateau for one step, with its current value.
    // applyHydrationEffect and applyHungryEffect also update the body water and
    // energy, before reading them.
    applyTemperatureEffect();
    applyHydrationEffect();
    applyHungryEffect();
    applySleepEffect();
    applyThreatEffect();
    applyIllnessEffect();

    // The baseline changes continuously, so it is updated every step.
    HormonalBaseline baseline = defaultHormonalBaseline;
    const auto shift = [&baseline](int hormone, double percent) {
        baseline[hormone] = H0 + levelUnits(percent, H0);
    };

    // Melatonin Suppression calculus (sigmoid)
    const double lux = std::max(this->environVars.lightLux, 0.01);
    double melatoninSuppression = 1.0 / (1.0 + std::pow(BodyActivity::suppressionED50 / lux, BodyActivity::suppressionExponent));

    // Shift applying
    shift(Hormone::Cortisol,
          circadian(BodyActivity::cortisolAmplitude, BodyActivity::cortisolAcrophase));
    // Light cancels the night-time rise.
    shift(Hormone::Melatonin,
          circadian(BodyActivity::melatoninAmplitude, BodyActivity::melatoninAcrophase, true) *
          (1.0 - melatoninSuppression));
    shift(Hormone::Testosterone,
          circadian(BodyActivity::testosteroneAmplitude, BodyActivity::testosteroneAcrophase));
    // Ghrelin falls with the satiety of the last meals: Q % of the measured baseline
    // is Q x 100 / FS % of H0 (Callahan 2004).
    shift(Hormone::Ghrelin, circadian(BodyActivity::ghrelinAmplitude, BodyActivity::ghrelinAcrophase) -
                            this->bodyVars.satiety * 100.0 / BodyActivity::ghrelinFullScale);
    shift(Hormone::Prolactin,
          circadian(BodyActivity::prolactinAmplitude, BodyActivity::prolactinAcrophase, true));
    // Leptin follows body fat: 10% less fat is 10% less leptin, or 3.3% of H0.
    shift(Hormone::Leptin,
          (this->bodyVars.fatKg / BodyActivity::normalFatKg - 1.0) * 100.0 * 100.0 / BodyActivity::leptinFullScale);

    // The baseline is the reference: when it moves, the level moves with it and keeps
    // its relative distance. A hormone 20% above the old baseline stays 20% above the new one.
    for (int i = 0; i < Hormone::Count; ++i) {
        if (hormonalBaseline[i] <= 0.0) continue; // No relative distance from zero
        hormonalLevels[i] = std::clamp(hormonalLevels[i] * (baseline[i] / hormonalBaseline[i]), hormonTypeMin, hormonTypeMax);
    }
    this->setBaseline(baseline);
}
