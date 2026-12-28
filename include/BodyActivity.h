#ifndef EA_HUMAN_SOCIETY_BODY_ACTIVITY_H
#define EA_HUMAN_SOCIETY_BODY_ACTIVITY_H

// Constants that Human uses to turn its environment into hormonal changes:
// time of day, light, temperature, dehydration, energy, threat and illness.
// Based on specs/stimulus-parameters.md.
//
// Two mechanisms:
//   - 24 h rhythms move the baseline H0(t) that each hormone returns to.
//   - Lasting factors (cold, dehydration, threat, illness) hold a plateau
//     for one step, applied again every step while the factor lasts.
// Waking up is the exception: it uses a single stimulus.
//
// Evidence tags: M = measured in humans, D = derived from human data,
// A = model assumption, P = proxy (not a plasma measurement).
//
// Every percentage below is a % of H0: 100 takes the level from H0 to the maximum.
// The change measured in humans, when known, is in the comments.

// Physical activity. Each action sets one, and it lasts until the next action.
namespace Activity {
    enum : int {
        Rest         = 0, // Sleeping or resting
        Normal       = 1, // Walking, daily tasks
        Exercise     = 2, // Moderate effort
        HighExercise = 3, // Near-maximal effort

        Count        = 4
    };
}

namespace BodyActivity {
    inline constexpr double secondsPerDay = 24 * 3600.0;

    // ---- Circadian baselines ------------------------------------------------

    // Acrophase = hour of the peak. Amplitude = % of H0.

    // Peaks at 08:32, +-77% around the daily mean.  M
    // Simplification: a cosine puts the minimum at 20:32; the measured one is 00:18.
    inline constexpr double cortisolAcrophase = 8.53;
    inline constexpr double cortisolAmplitude = 19.0;

    // Peak time is assumed. Light suppresses it.  A
    inline constexpr double melatoninAcrophase = 3.0;
    // Below 100, leaving headroom for other stimuli.  A
    inline constexpr double melatoninAmplitude = 90.0;

    // 20-25% lower at 16:00 than at 08:00 in men aged 30-40.  M
    inline constexpr double testosteroneAcrophase = 8.0;
    inline constexpr double testosteroneAmplitude = 11.0;

    // Peaks at 01:00.  M (time) / A (amplitude)
    // Simplification: a cosine puts the minimum at 13:00; the measured one is 09:00.
    inline constexpr double ghrelinAcrophase = 1.0;
    inline constexpr double ghrelinAmplitude = 20.0;

    // Higher during sleep.  M (direction) / A
    inline constexpr double prolactinAcrophase = 3.0;
    inline constexpr double prolactinAmplitude = 25.0;

    // ---- Light --------------------------------------------------------------

    // Light level (lux) that halves melatonin. Studies disagree (24.6 vs ~100 lux);
    // the spec recommends 50 as a middle ground.  A
    inline constexpr double suppressionED50 = 50.0;
    inline constexpr double suppressionExponent = 1.5;

    // ---- Temperature --------------------------------------------------------

    // Plateau held at each air temperature, by a lightly clothed person at rest.
    // Between two rows the values are interpolated; outside the table, the
    // closest row is used. Studies in air, not water: 14 C water (+530%
    // noradrenaline) cools much faster than 14 C air.
    // Model % = measured change / FS (spec section 2): noradrenaline 600,
    // dopamine 300, adrenaline 2000, cortisol and prolactin 400.
    // Dopamine is measured only in cold water, where it rose 250/530 as much as
    // noradrenaline; that ratio is kept at every temperature.  M, P
    // Adrenaline does not change in the cold in most studies (Sramek 2000,
    // Leppaluoto 1988, Korhonen 2001).  M
    struct TemperatureEffect {
        double celsius;
        double noradrenaline;
        double dopamine;
        double adrenaline;
        double cortisol;
        double prolactin;
    };
    inline constexpr TemperatureEffect temperatureEffects[] = {
        // Noradrenaline +700% when the core cools by 1.3 C (spec [34]), clipped
        // at 100. Cortisol and prolactin held at the next row.  A
        {-20.0, 100.0, 100.0, 0.0, 7.75, -12.0},
        // 0 C until the core reaches 35.9 C: noradrenaline +346%, cortisol +31%.  M (Costa 2010)
        {  0.0,  57.7,  54.4, 0.0, 7.75, -12.0},
        // 5 C, 30 min: noradrenaline +256%. Cortisol between its neighbours.  M (Reed 1989)
        {  5.0,  42.7,  40.3, 0.0, 1.375, -12.0},
        // 10 C, 1-2 h: noradrenaline +40% to +150% (+100% used), cortisol -20%,
        // prolactin -48%.  M (Leppaluoto 1988, Korhonen 2001)
        { 10.0,  16.7,  15.7, 0.0, -5.0, -12.0},
        // Lower critical temperature, about 22-23 C: below it the body makes heat.  M (Brychta 2024)
        { 22.0,   0.0,   0.0, 0.0,  0.0,   0.0},
        // Thermoneutral. Above it the body sheds heat by sweating (applyHydrationEffect),
        // so the core barely warms and the response stays small.  A
        { 28.0,   0.0,   0.0, 0.0,  0.0,   0.0},
        // Still compensated: a small share of the 40 C row.  A
        { 35.0,   0.0,   0.0, 1.0, -2.0,   4.0},
        // Mild hyperthermia. Prolactin is the heat hormone: +82% after 20 min of heat
        // that raised the core 0.3-0.4 C, +100% in a sauna; +50% assumed at 40 C air.
        // Cortisol falls with moderate heat, as it does with moderate cold, and only
        // rises when the core climbs 1-3 C. Adrenaline +116% at 48 C, interpolated.
        // Noradrenaline: studies disagree (+24% in 30 min, -30% in 3 h), so 0.
        // M (direction) / D, A (magnitude)  (Vaha-Eskeli 1991, Kukkonen-Harjula 1989,
        // Matsumoto 2001, Reed 1989, McKenna 2024)
        { 40.0,   0.0,   0.0, 3.5, -5.0,  12.5},
    };

    // ---- Water --------------------------------------------------------------

    // Body water per kg of body mass, water included. Fixed while there are no
    // sexes: it is about 0.6 in men and 0.5 in women.  M
    inline constexpr double normalWaterPerKg = 0.6;
    // Water lost per hour at each activity: breath, skin, urine and sweat.  A
    // Rest and Normal give about 1.2 and 2.9 L per day.
    inline constexpr double waterLossPerHour[Activity::Count] = {
        0.05, // Rest
        0.12, // Normal
        0.6,  // Exercise
        1.2,  // HighExercise
    };
    // Heat adds sweat on top of the activity.
    // Assumption: sweating starts at 28 C and reaches 1.5 L/h at 40 C.
    inline constexpr double sweatOnset = 28.0;
    inline constexpr double sweatFull = 40.0;
    inline constexpr double maxSweatPerHour = 1.5;
    // The kidneys remove the water above normal, up to about 1 L/h. Drinking
    // faster than that overhydrates.  A
    inline constexpr double maxUrinePerHour = 1.0;
    // One drink (ActiveAction::Drink). The individual can repeat the action.  A
    inline constexpr double drinkLitres = 0.2;

    // Thirst and vasopressin were measured against blood osmolality, in 10 volunteers:  M
    //   vasopressin (pmol/L) = 0.4 * (osmolality - 285)
    //   thirst (cm)          = 0.3 * (osmolality - 281)
    // The solutes do not change, so osmolality only follows the water:
    // osmolality = 283 * normal water / current water, which is 283 at 0.6 L/kg.
    // The values below are those two laws solved for L/kg, so osmolality is not
    // needed anywhere. They are a straight line around 0.6 L/kg; the real curve
    // bends, so deep dehydration reads up to ~7% low.  D
    inline constexpr double vasopressinThreshold = 0.5983; // 285 mOsm/kg
    // Thirst starts at the normal water (283 mOsm/kg), not at the measured 281: with
    // 281, the normal individual already felt 0.6 cm of thirst, and the kidneys, which
    // bring the water back to normal, kept it there. Someone who drinks while thirsty
    // never stopped. Fixed here, so thirst is 0 when hydrated.  M (slope) / A (threshold)
    inline constexpr double thirstThreshold = normalWaterPerKg; // 283 mOsm/kg
    inline constexpr double thirstSlope = 353.75;          // cm per L/kg (0.3 per mOsm/kg)
    // Dehydration raises vasopressin by up to +120% (measured).
    // Assumption: the full response is 0.005 L/kg below the threshold (6 mOsm/kg).
    inline constexpr double dehydrationPercent = 20.0;
    inline constexpr double dehydrationRange = 0.005;

    // ---- Energy -------------------------------------------------------------

    // Two reserves, as in the two-compartment model of Flatt (1987): glycogen,
    // small and fast, and fat, large and slow. Every individual is the same
    // standard adult (70 kg), so these values are fixed.

    // Energy spent per hour = MET x body mass, since 1 MET is about 1 kcal/kg/h.
    // Typical values of the Compendium of Physical Activities (2011, 2024): sleeping
    // 0.95, sitting quietly 1.3, walking at 6.4 km/h 5.0, running at 9.7 km/h 9.8.  M
    // Which activity stands for each level is an assumption.  A
    // The standard day (8 h Rest, 14 h Normal, 2 h Exercise) spends 39 MET-h,
    // or about 2730 kcal at 70 kg.
    inline constexpr double metByActivity[Activity::Count] = {
        1.0,  // Rest: sleeping or lying down
        1.5,  // Normal: sitting, standing and light tasks
        5.0,  // Exercise: brisk walking with effort (40-60% of VO2max, spec 5.5)
        10.0, // HighExercise: running, near-maximal effort (spec 5.6)
    };
    // Glycogen takes about 500 g before extra carbohydrate turns into fat
    // (Acheson 1988). At 4 kcal/g, that is the reserve.  M
    inline constexpr double glycogenMaxKcal = 2000.0;
    // Men foragers have 9-18% body fat (Pontzer 2018): 13.5% of 70 kg.  M
    inline constexpr double normalFatKg = 9.45;
    // Energy of each kg of body weight lost: the rule of 3500 kcal per pound.
    // It overestimates for lean people (Hall 2008).  M (rule of thumb)
    inline constexpr double fatKcalPerKg = 7700.0;
    // Share of carbohydrate in the diet. The body burns, on average, the same mix
    // that it eats (Flatt 1995), so this share also splits the expenditure.
    // Half is an assumption for a mixed diet.  A
    inline constexpr double carbShare = 0.5;
    // One meal (ActiveAction::Eat): a third of the standard day, which is the
    // largest preload of Callahan 2004 (ghrelin -39%, see Satiety). Three meals
    // pay for the standard day.  M/D
    inline constexpr double mealKcal = 900.0;

    // Fasting. As glycogen runs out, it pays a smaller share and fat pays the
    // rest: in a 68 h fast, glycogen gave 36%, then 18%, then 4% of the glucose
    // (Rothman 1991). The glycogen left therefore tells how long the individual
    // has gone without food: for the standard individual at Normal, it is about
    // exp(-t / 38 h). That clock times the measured responses (spec 6.6):
    //   leptin   -70% in 72 h  (-70 / 300 = -23.3% of H0)   M (direction) / A (magnitude)
    //   cortisol +80% in 5 days (+80 / 400 = +20% of H0)    M
    // The -70% of leptin is the total. By 72 h the individual has lost 0.76 kg of
    // fat (8%), which already lowers the leptin baseline by 2.7% of H0, so the
    // fasting plateau is the remaining -20.6%.
    // Ghrelin does NOT rise with fasting: in 2 to 4 days it stays the same or
    // falls (Chan 2004, Avram 2005, Koutkia 2005). Its rise before meals follows
    // the habitual meal time, not the empty stomach.
    inline constexpr double fastingOnset = 0.5;           // glycogen fraction: ~26 h without food
    inline constexpr double leptinFastingFull = 0.151;    // exp(-72 / 38.1): 72 h
    inline constexpr double cortisolFastingFull = 0.043;  // exp(-120 / 38.1): 5 days
    inline constexpr double leptinFastingPercent = -20.6;
    inline constexpr double cortisolFastingPercent = 20.0;
    // Leptin follows body fat (r = 0.85 with % body fat, spec 6.6). Proportional
    // here, converted with the leptin full scale like every other change.  M/A
    inline constexpr double leptinFullScale = 300.0;

    // ---- Sleep pressure (Process S) -----------------------------------------

    // Adenosine follows the Process S of the two-process model (Daan 1984, spec 6.1),
    // not a half-sine. S goes from 0 (rested) to 1 (exhausted) and is read on the
    // adenosine level as H0 x (1 + S x FS / 100):
    //   awake:  S <- 1 - (1 - S) x exp(-h / 18.2 h)
    //   asleep: S <- S x exp(-h / 4.2 h)
    // 18.2 h and 4.2 h are the usual parameters of the model; the spec asks to
    // check them against the paper's own table before calling them measured.  M (model) / A (values)
    inline constexpr double sleepPressureRiseHours = 18.2;
    inline constexpr double sleepPressureFallHours = 4.2;
    // S = 1 takes adenosine from H0 to the maximum (spec section 2).
    inline constexpr double adenosineFullScale = 100.0;

    // Sleepiness (getSleepy). The two thresholds of the model: the individual falls
    // asleep when S reaches the upper one and wakes when S falls to the lower one.
    // Both follow the 24 h clock by the same amount:
    //   lower = 0.17 + 0.10 x cos(2 pi (hour - 16) / 24)
    //   upper = lower + 0.50
    //   sleepiness = (S - lower) / 0.50   (1 = falls asleep, 0 = wakes up)
    // 0.17, 0.67 (= 0.17 + 0.50) and 0.10 are the usual values attributed to
    // Daan 1984; they could not be read in the text of the papers.  A
    // The peak of the thresholds at 16:00 is an assumption.  A
    inline constexpr double sleepLowerThreshold = 0.17;
    inline constexpr double sleepThresholdGap = 0.50;
    inline constexpr double sleepThresholdAmplitude = 0.10;
    inline constexpr double sleepThresholdPeakHour = 16.0;
    // Safety limit of one Sleep action. Sleep normally ends when the sleepiness
    // falls to 0, long before this.  A
    inline constexpr double maxSleepHours = 16.0;

    // ---- Satiety ------------------------------------------------------------

    // Q, the general satiety (stomach, insulin and ghrelin together), in % of the
    // measured ghrelin baseline. A meal raises it and it fades with time. Ghrelin
    // follows it: its baseline falls Q x 100 / FS below the circadian one.
    // Callahan 2004 (n = 10): preloads of 7.5%, 16% and 33% of the daily expenditure
    // took ghrelin to 80.2%, 72.7% and 60.8% of baseline, and the next meal was asked
    // for after 247, 286 and 321 min.  M
    //   gain   = 14.6 + 75.2 x (meal kcal / daily kcal)   least squares on the 3 points  D
    //   below 7.5% of the day the gain falls in a straight line to 0             A
    //   Q fades as exp(-t / 108 min)                                             D
    //   hunger = 0.5 / (1 + (Q / 2)^2) + missing glycogen  (getHungry)            D/A
    // 108 min and Q = 2 fit the 3 intervals: 108 x ln(Q / 2) = 250, 280, 322 min.
    // Callahan found that the recovery of ghrelin did not predict the next meal, so
    // Q stands for satiety in general, not for ghrelin alone.
    inline constexpr double standardDayKcal = 2730.0;     // 39 MET-h x 70 kg (see metByActivity)
    inline constexpr double satietyBase = 14.6;
    inline constexpr double satietyPerDay = 75.2;
    inline constexpr double smallMealShare = 0.075;
    inline constexpr double satietyFadeMinutes = 108.0;
    inline constexpr double satietyHungerHalf = 2.0;
    // Share of hunger that an empty stomach gives on its own (see Instinct drives):
    // an empty stomach is a meal time, not yet a cost.  A
    inline constexpr double stomachHungerShare = 0.5;
    // Meals add up, but Q cannot take away more than all the ghrelin baseline:
    // at 100 the next meal comes 108 x ln(50) = 7 h later.  A
    inline constexpr double satietyMax = 100.0;
    inline constexpr double ghrelinFullScale = 150.0;     // spec section 2

    // ---- Instinct drives (Human::instinctBehavior) ---------------------------

    // Every drive means the same urgency: 0 with no need, and 1 where putting it off
    // starts to cost (the body or the health begins to pay). More than 1 is late.
    //   Sleep   getSleepy() 1 at the upper threshold of Process S, about 16-17 h
    //           awake: after 17-19 h without sleep, performance is as poor as with
    //           0.05% of blood alcohol (Williamson 2000).  M
    //   Hunger  getHungry() 1 with an empty stomach and half of the glycogen left,
    //           where starvation starts to take health (fastingOnset). 0.5 is an
    //           empty stomach with full glycogen (a meal time); 1.5 is no glycogen.
    //   Thirst  getThirsty() / thirstScaleCm: 1 at the loss of 2% of body mass,
    //           where performance falls and dehydration takes health (see Health).
    //   Cold    1 at 0 C, where the core cooled to 35.9 C, near hypothermia (35 C).
    //   Heat    1 at 40 C, mild hyperthermia (see temperatureEffects).
    //   Rest    tiredness 1 at sustained near-maximal effort (an assumption).
    // thirstScaleCm is defined in the Health section, next to the 2% it reads.

    // Tiredness: the physical fatigue of effort, from 0 (rested) to 1. It moves
    // towards the share of effort of the current activity:
    //   (MET - MET of Normal) / (MET of HighExercise - MET of Normal)
    // which is 0 at Rest and Normal, 0.41 at Exercise and 1 at HighExercise.
    // It rises with 30 min and recovers with 20 min. No measured law was found for
    // this; all of it is an assumption.  A
    inline constexpr double tirednessRiseMinutes = 30.0;
    inline constexpr double tirednessRecoveryMinutes = 20.0;

    // Cold: 0 at the lower critical temperature (22 C, Brychta 2024), where the body
    // starts to make heat, and 1 at 0 C, where the core cooled to 35.9 C (Costa 2010),
    // near hypothermia. Heat: 0 where sweating starts (sweatOnset) and 1 where it is
    // full (sweatFull, 40 C), mild hyperthermia.
    // A straight line between the two ends.  M (ends) / A (line)
    inline constexpr double coldOnset = 22.0;
    inline constexpr double coldFull = 0.0;

    // ---- Health (Human::healthMonitor) ---------------------------------------

    // Health goes from 100 (healthy) to 0 (dead). Each cause takes a small amount
    // every second, in proportion to how strong it is. Calibrated on the model itself.
    inline constexpr double maxHealth = 100.0;
    // Dehydration: health per second for each L/kg below 0.592 L/kg, the loss of 2% of
    // body mass (1.4 L in 70 kg) where performance starts to fall (ACSM 2007, spec
    // [57]). Above it nothing is lost: a night without drinking (~0.4 L) and mild
    // thirst cost no health. (The thirst threshold, 0.6 L/kg, was not used: a regular
    // drinker goes a little below it many times a day, and would lose ~0.8 per day.)
    // With no water at Normal activity and 22 C, health reaches 0 after 96 h (4 days),
    // with 16.5% of body mass lost (0.521 L/kg). Survival without water is usually
    // put at 3 to 5 days; there is no controlled human measure.  M (onset) / A (rate)
    inline constexpr double dehydrationHealthOnset = 0.592;
    // Thirst drive scale: the thirst at that loss, 353.75 x (0.6 - 0.592) = 2.83 cm
    // (was 10 cm, the whole visual scale: 6% of body mass, about 36 h without water,
    // long after health starts to fall at about 11 h).  M
    inline constexpr double thirstScaleCm = thirstSlope * (thirstThreshold - dehydrationHealthOnset);
    inline constexpr double dehydrationHealthPerSecond = 0.0098;
    // Starvation: health per second when the glycogen is empty, in proportion to the
    // glycogen missing below half (the second part of getHungry()). Nothing is lost
    // while half is left (about 26 h of fasting). With no food at Normal activity,
    // health reaches 0 after 29.7 days, when the fat runs out: survival in fasting
    // depends on the fat store (Leiter 1982, spec [64]). 3.7 per day.  D/A
    inline constexpr double starvationHealthPerSecond = 4.3e-5;

    // ---- Illness ------------------------------------------------------------

    // Both rise after endotoxin injection.  M (direction) / A (magnitude)
    inline constexpr double illnessCortisol = 20.0;
    inline constexpr double illnessNoradrenaline = 10.0;

    // ---- Threat -------------------------------------------------------------

    // Measured: adrenaline +500%, noradrenaline +455%, cortisol +150%.
    inline constexpr double threatAdrenaline = 25.0;
    inline constexpr double threatNoradrenaline = 76.0;
    inline constexpr double threatCortisol = 30.0;

    // Cortisol rises in the first 30-45 min after waking.
    // M (direction and timing) / A (magnitude)
    inline constexpr double wakePercent = 10.0;  // Weak
    inline constexpr double wakePeak = 38.0;
}

#endif
