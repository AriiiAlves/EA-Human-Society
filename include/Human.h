#ifndef EA_HUMAN_SOCIETY_HUMAN_H
#define EA_HUMAN_SOCIETY_HUMAN_H

#include <cstdint>

#include "Actions.h"
#include "Utils.h"
#include "Probs.h"
#include "Hormones.h"
#include "Chromosome.h"
#include "BodyActivity.h"

// int16_t  -> -32768 to 32767, represents -327.68 to 327.67
// uint8_t  -> 0 to 255
// int8_t   -> -128 to 127

typedef struct placeRecognition{
    uint8_t x;
    uint8_t y;
    uint8_t placeLabel;
} PlaceRecognition;

// The world around one individual. Each Human has its own, set from outside.
typedef struct environVars {
	double timeOfDay;    // seconds since midnight, in [0, 86400)
	double lightLux;     // lux: moonlight ~0.1, indoors 10-2000, sunlight ~9000+
	double temperature;  // air temperature, in Celsius
} EnvironVars;

// Noon, lit and comfortable.
inline constexpr EnvironVars defaultEnvironVars = {
	12 * 3600.0, 400.0, 22.0
};

// The individual's own body: what it carries from one step to the next.
typedef struct bodyVars {
	double bodyWaterL;   // body water, in litres
	double bodyKg;       // body mass, in kg, water included
	double glycogenKcal; // fast energy reserve, in kcal: lasts about a day
	// Slow energy reserve, in kg: lasts weeks.
	// TODO: fat is not in bodyKg yet, so losing it does not change the weight.
	// When it is, the normal water must stop counting fat: today it is computed
	// from the mass that is not water, and 1 kg less fat would mean 1.5 L less.
	double fatKg;
	int    activity;     // Activity::Rest, Normal, Exercise or HighExercise
	bool   threat;       // a threat is present (predator, danger)
	double illness;      // severity, 0 to 100

	double stepWaterLoss = 0.0; // litres lost in the last step, set by applyHydrationEffect()
	double stepEnergyKcal = 0.0; // kcal spent in the last step, set by applyHungryEffect()
	bool   ill = false;  // true while illness > 0, set by setIllness()
	// true while the Sleep action lasts. Set by activeActionStimulus(); updateBody()
	// clears it when the sleepiness falls to 0. applySleepEffect() reads it.
	bool   sleep = false;
	// General satiety Q, in % of the ghrelin baseline. Eat raises it and
	// applyHungryEffect() lets it fade. Ghrelin and getHungry() read it.
	double satiety = 0.0;
	// 100 (healthy) to 0 (dead). healthMonitor() takes it away every step.
	// TODO: nothing happens at 0 yet, and nothing gives health back.
	double health = BodyActivity::maxHealth;
	// Physical fatigue of effort, 0 (rested) to 1. Set by applyHungryEffect(),
	// which also spends the energy of the effort. instinctBehavior() reads it.
	double tiredness = 0.0;
} BodyVars;

// Hydrated (42 L in 70 kg = 0.6 L/kg), fed (full glycogen, 13.5% fat), walking,
// safe and healthy.
inline constexpr BodyVars defaultBodyVars = {
	42.0, 70.0, BodyActivity::glycogenMaxKcal, BodyActivity::normalFatKg,
	Activity::Normal, false, 0.0
};

// typedef struct item {
// 	uint8_t itemID;
// 	int value1;
// 	int value2;
// 	int value3;
// } Item;

class Human{
public:
	// Decision of the individual: the Utility AI score of each action (as in
	// takeAction()) plus the pressure of the drives (the hypothalamus) on it:
	//   pressure = 25 x gain x drive^2   (gain: row instinctRow, clamped to 0.5-1.5)
	//   Sleep   <- getSleepy()            Eat     <- getHungry()
	//   Drink   <- getThirsty() / 2.83 cm Rest    <- tiredness
	//   Shelter <- cold + heat
	// A drive is 1 where putting the need off starts to cost: the same urgency for all. The highest score wins; a tie goes to
	// the lower id. The drives never choose alone: an action worth enough still wins.
	// Does nothing while an action lasts, so sleep blocks everything until it ends.
	void instinctBehavior();
	void takeAction();
	void takeCustomAction(int actionId);
	// Row instinctRow: gains [PrimitiveAction]. Rows firstActionRow + action:
	// weights [hormone_id] of each ActiveAction (see Chromosome.h).
	Chromosome cromossomial;

private:
	HormonalLevels hormonalLevels = defaultHormonalLevels;
	StimulusQueue stimulusQueue = defaultStimulusQueue;
	// Changes with the time of day; set by updateEnviron().
	HormonalBaseline hormonalBaseline = defaultHormonalBaseline;
	EnvironVars environVars = defaultEnvironVars;
	BodyVars bodyVars = defaultBodyVars;
	// Simulation Step
	double step = calibratedStepSeconds; // step in seconds (default: 60).
	// Action Steps Controller
	int actionRemainingSeconds = 0;
	// Internal functions (environment), called by updateEnviron(). All use this->step.
	void applyTemperatureEffect(); // from -20 C to 40 C
	void applyHydrationEffect();   // loses water, then answers with vasopressin
	void applyHungryEffect();      // spends energy, tires, fades the satiety, then answers with leptin and cortisol
	void applySleepEffect();       // moves adenosine along Process S: up awake, down asleep
	void applyThreatEffect();
	void applyIllnessEffect();
	// Called by updateBody() every step, after the body is updated: watches everything
	// that can kill the individual and takes the health it costs. Today: dehydration
	// (below 2% of body mass) and starvation (glycogen below half), each in
	// proportion to how strong it is.
	void healthMonitor();
	double circadian(double amplitude, double acrophase, bool nightOnly = false) const; // 24 h cycle, in % of H0, that peaks at acrophase (in hours). nightOnly: keeps only the rise, for hormones that stay at H0 during the day.

public: // Public for testing purpose
	// Internal functions (hormones)
	void updateHormones(double step = calibratedStepSeconds);
	// Advances the clock one step, then applies the active factors and updates
	// the baseline. Follow each call with updateHormones(): the factors last one step.
	// Uses the individual's own step, fixed at calibratedStepSeconds.
	void updateEnviron();

public:
	// Constructor
	Human();
	// Uses genes from the genetic algorithm, without consuming random numbers.
	explicit Human(const Chromosome& chromosome);
	// Destructor
	~Human() = default;
	// Member functions
	// strength: 0.0 to 1.0 (0.30 = about 30% of H0). peakMinutes and latency in minutes, step in seconds.
	void applyStimulus(int hormone, double strength, bool positive, double peakMinutes, double latency=0.0);
	// Holds the hormone at `shift` level units from its baseline (negative lowers
	// it) for `minutes`. Call it again when the time is over to keep the plateau.
	void applyPersistentStimulus(int hormone, double shift, double minutes, double step);

	// GENERAL UPDATE (calls updateEnviron() and updateHormones()).
	// Advances body changes in 1 step.
	void updateBody();

	// SET
	void setPosition(int x, int y);
	void setBaseline(const HormonalBaseline& baseline) { hormonalBaseline = baseline; }
	void setHormonalLevels(const HormonalLevels& levels) { hormonalLevels = levels; }
	void setEnvironment(const EnvironVars& environment) { environVars = environment; }
	void setBody(const BodyVars& body) { bodyVars = body; }
	void setActionDuration(int t);

	// SET (Environment) - Each value holds until it is changed. Invalid values throw.
    void setTimeOfDay(double secondsSinceMidnight);
    void setLight(double lux);
    void setTemperature(double celsius);
    void setThreat(bool threat);
    void setIllness(double severity); // 0 to 100
    void setActivity(int activity);   // Activity::Rest to HighExercise. Each action sets it.

	// GET
	const HormonalBaseline& getBaseline() const { return hormonalBaseline; }
	const HormonalLevels& getHormonalLevels() const { return hormonalLevels; }
	const EnvironVars& getEnvironment() const { return environVars; }
	const BodyVars& getBody() const { return bodyVars; }
	const bool isActionActive() const { return this->actionRemainingSeconds > 0; }

	// GET (Environment)
	// Thirst in cm on a visual analogue scale. 0 at the normal 0.6 L/kg, then grows
	// continuously as the water falls (0.3 cm per mOsm/kg).
	double getThirsty() const;
	// Body water per kg of body mass. Normal: 0.6. Thirst and vasopressin read it.
	double getWaterPerKg() const;
	// Hunger, from 0 to 1.5. Two parts:
	//   0.5 / (1 + (Q / 2)^2): silenced by a meal, back near 0.5 a few hours later
	//   missing glycogen:      1 - glycogen fraction (0 full, 0.5 at half, 1 empty)
	// 1 is an empty stomach with half of the glycogen left, where starvation starts
	// to cost (see BodyActivity.h, Instinct drives). The first part fits the meal
	// intervals of Callahan 2004. The second follows Flatt (1987): food intake tracks
	// glycogen rather than the overall energy balance.
	double getHungry() const;
	// Sleepiness, from Process S and the 24 h clock: 1 when S reaches the upper
	// threshold (falls asleep), 0 when it falls to the lower one (wakes up). It goes
	// below 0 and above 1. See BodyActivity.h, Sleepiness.
	double getSleepy() const;
};

#endif
