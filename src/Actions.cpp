#include "Actions.h"
#include "Human.h"

// Strength (0.0 to 1.0) = measured change / full scale of the hormone (FS), both from
// specs/stimulus-parameters.md (sections 5 and 2). Ex: insulin +300% / 400% = 0.75.
//
// setActionDuration() holds the individual busy for that many SECONDS, and no other
// action can be taken until it ends. The step only decides how often that time is
// counted down, so an act shorter than one step still ends in the first one.
// The hormones outlast the action: eating takes 20 min, but its insulin curve
// runs for 90.
// TODO: the durations are estimates. The spec measures hormones, not how long
// each act takes.
void activeActionStimulus(Human &human, int action){
    if(action < 0 || action >= ActiveAction::Count) return;

    switch(action){
        // Emitted once when falling asleep. The curves below are those of an 8 h night.
        // TODO: waking up early should cancel the pending stimuli.
        case ActiveAction::Sleep:
            human.setActivity(Activity::Rest);
            // Sleep ends when the sleepiness falls to 0 (updateBody); this is only the
            // safety limit.
            human.setActionDuration(static_cast<int>(BodyActivity::maxSleepHours * 3600));
            {
                // Asleep until then: adenosine falls along Process S (applySleepEffect),
                // and updateBody() wakes the individual up.
                BodyVars body = human.getBody();
                body.sleep = true;
                human.setBody(body);
            }
            // Rises from 15.3 to 25.3 nmol/L during sleep (+65% / 100%).  M/D
            human.applyStimulus(Hormone::Testosterone, 0.65, true, 480.0);
            // Cortisol release is inhibited in the first 4 h of sleep (-30% / 400%).  A/M
            human.applyStimulus(Hormone::Cortisol, 0.075, false, 120.0);
            // Higher during sleep (+100% / 400%).  A/M
            human.applyStimulus(Hormone::Prolactin, 0.25, true, 180.0);
            break;
        case ActiveAction::Rest:
            human.setActivity(Activity::Rest);
            // Short, because it is the null action: the individual has to be free to
            // react soon to hunger, thirst or a threat.
            human.setActionDuration(5 * 60);
            // No stimulus: hormones return to baseline on their own.
            // Gives the Utility AI an option that costs no energy.
            break;
        // One mixed meal.
        case ActiveAction::Eat: {
            human.setActivity(Activity::Normal);
            human.setActionDuration(20 * 60); // One mixed meal, at the table.
            // One fixed meal of mealKcal, a third of the standard day. Its carbohydrate
            // refills the glycogen, and the rest goes to the fat. Carbohydrate that
            // does not fit in a full glycogen store also becomes fat (Acheson 1988).
            BodyVars body = human.getBody();
            const double carbs = BodyActivity::mealKcal * BodyActivity::carbShare;
            const double stored = std::min(carbs, BodyActivity::glycogenMaxKcal - body.glycogenKcal);
            body.glycogenKcal += stored;
            body.fatKg += (BodyActivity::mealKcal - stored) / BodyActivity::fatKcalPerKg;
            // The meal raises the satiety Q, which lowers the ghrelin baseline and
            // silences hunger (Callahan 2004, see BodyActivity.h). A third of the day
            // gives 39.4: ghrelin at 61% of its measured baseline (-39% / 150%).
            // Below 7.5% of the day, the gain falls in a straight line to 0.  M/D
            // The fall is immediate; the measured trough comes within 1 h.  A
            const double share = BodyActivity::mealKcal / BodyActivity::standardDayKcal;
            double gain = BodyActivity::satietyBase + BodyActivity::satietyPerDay * std::max(share, BodyActivity::smallMealShare);
            if (share < BodyActivity::smallMealShare) gain *= share / BodyActivity::smallMealShare;
            body.satiety = std::min(body.satiety + gain, BodyActivity::satietyMax);
            human.setBody(body);
            // human.applyStimulus to baseline after about 255 min.
            human.applyStimulus(Hormone::Glucose, 0.40, true, 45.0, 10.0);  // +40% / 100%  A/M
            human.applyStimulus(Hormone::Insulin, 0.75, true, 45.0, 10.0);  // +300% / 400%  A
            // Leptin does not respond to meals: it follows body fat.
            break;
        }
        // Drinking lowers vasopressin within minutes, long before blood osmolality
        // changes (30-60 min). Without this reflex the individual would keep drinking
        // after being hydrated (-45% / 600%).
        case ActiveAction::Drink: {
            human.setActivity(Activity::Normal);
            // 200 mL go down in a few seconds, faster than one step. The vasopressin
            // reflex is slower than the act itself: under 3 min (5.4).
            human.setActionDuration(15);
            // The reflex was measured after 24 h without water (5.4), so it scales with
            // the dehydration before the drink: none at the normal water, where thirst starts (thirstThreshold),
            // full where the dehydration response of vasopressin is full (vasopressin
            // threshold minus dehydrationRange). A hydrated individual who drinks does not
            // push vasopressin below its baseline.  M (full) / A (scaling)
            const double dehydration = std::clamp(
                (BodyActivity::thirstThreshold - human.getWaterPerKg()) /
                (BodyActivity::thirstThreshold - (BodyActivity::vasopressinThreshold - BodyActivity::dehydrationRange)),
                0.0, 1.0);
            // One fixed drink of 200 mL (drinkLitres). Water weighs 1 kg per litre,
            // so the body mass follows it. Repeat the action to drink more.
            BodyVars body = human.getBody();
            body.bodyWaterL += BodyActivity::drinkLitres;
            body.bodyKg += BodyActivity::drinkLitres;
            human.setBody(body);
            if (dehydration > 0.0) {
                human.applyStimulus(Hormone::Vasopressin, 0.075 * dehydration, false, 9.0, 3.0);
            }
            break;
        }
        // No hormonal effect of its own: it protects from cold, heat and light.
        case ActiveAction::Shelter:
            human.setActivity(Activity::Normal);
            human.setActionDuration(20 * 60); // Building the shelter or going into it.
            break;
        // ---- Disabled for now: only Sleep, Rest, Eat, Drink and Shelter are being tested. ----
//         // Moderate effort (40-60% of VO2max), shared by foraging, fetching water
//         // and travelling. They should differ in duration, which is not modelled yet.
//         case ActiveAction::ForageFood:
//         case ActiveAction::FetchWater:
//         case ActiveAction::Travel:
//             human.setActivity(Activity::Exercise);
//             // The stimulus block is the same for the three; only the time differs (5.5).
//             human.setActionDuration(action == ActiveAction::FetchWater ? 25 * 60 :
//                                     action == ActiveAction::Travel ? 90 * 60 : 2 * 3600);
//             // Increases with intensity.
//             human.applyStimulus(Hormone::Noradrenaline, 0.25, true, 30.0, 2.0);  // +150% / 600%  D
//             human.applyStimulus(Hormone::Adrenaline, 0.05, true, 30.0, 2.0);     // +100% / 2000%  D
//             // Light effort barely raises cortisol (+20% / 400%).  M/D
//             human.applyStimulus(Hormone::Cortisol, 0.05, true, 35.0, 10.0);
//             human.applyStimulus(Hormone::Glucose, 0.10, false, 40.0, 15.0);      // -10% / 100%  A
//             // Caused by water loss through sweat.
//             human.applyStimulus(Hormone::Vasopressin, 0.05, true, 40.0, 20.0);   // +30% / 600%  D
//             // No endorphin: it needs 15+ min above 70% of VO2max.
//             break;
//         // Acute threat plus near-maximal effort. Meant to be used together with
//         // the environment's threat factor. 
//         case ActiveAction::Fight:
//         case ActiveAction::Flee:
//             human.setActivity(Activity::HighExercise);
//             // Near-maximal effort cannot be held: both are over in seconds, long
//             // before adrenaline peaks at 5 min (5.6). Fleeing is the shorter sprint.
//             human.setActionDuration(action == ActiveAction::Flee ? 60 : 120);
//             human.applyStimulus(Hormone::Adrenaline, 0.25, true, 5.0);      // +500% / 2000%  D
//             human.applyStimulus(Hormone::Noradrenaline, 0.76, true, 5.0);   // +455% / 600%  M/D
//             // Social stress tests show a 2-4x rise; +150% is mid-range.
//             human.applyStimulus(Hormone::Cortisol, 0.375, true, 20.0);      // +150% / 400%  M
//             // Rises from 4.34 to 21.91 pmol/L at 80% of VO2max.
//             human.applyStimulus(Hormone::Endorphin, 0.81, true, 10.0);      // +405% / 500%  M
//             // Rose after each match in a simulated wrestling tournament.
//             human.applyStimulus(Hormone::Testosterone, 0.15, true, 15.0);   // +15% / 100%  M (weak evidence)
//             break;
//         // Talking, touching, laughing and sharing.
//         case ActiveAction::Affiliate:
//             human.setActivity(Activity::Normal);
//             human.setActionDuration(20 * 60); // Talking and sharing, around the endorphin peak (5.7).
//             // The size of this effect is assumed: the reference study is only
//             // correlational, and blood oxytocin tests are unreliable (+50% / 800%).  A
//             human.applyStimulus(Hormone::Oxytocin, 0.0625, true, 5.0);
//             // Social laughter releases opioids in the brain (PET), not in plasma.
//             human.applyStimulus(Hormone::Endorphin, 0.20, true, 15.0);  // +100% / 500%  M, P
//             // Social support reduces the cortisol stress response.
//             // TODO: the spec prefers multiplying cortisol by ~0.6 when a companion is near.
//             human.applyStimulus(Hormone::Cortisol, 0.05, false, 20.0);   // -20% / 400%  M (direction)
//             break;
//         // No known hormonal curve for the caregiver. Tend should improve the
//         // health and survival of the person being cared for.
//         case ActiveAction::Tend:
//             human.setActivity(Activity::Normal);
//             human.setActionDuration(15 * 60); // Caring for someone who is hurt or ill.
//             break;
    }
}

// Consequences the individual does not decide: the body reacts on its own.
void passiveActionStimulus(Human &human, int action){
    if(action < 0 || action >= PassiveAction::Count) return;

    switch(action){
        // Cortisol awakening response: it peaks about 38 min after waking up.
        case PassiveAction::WakeUp:
            human.applyStimulus(Hormone::Cortisol, 0.10, true, BodyActivity::wakePeak);
            break;
    }
}

// Light walking: one step (calibratedStepSeconds) in one direction. It does not
// hold the individual busy (no setActionDuration): the action that guides the walk
// will do that.
void moveStimulus(Human &human, int direction){
    if(direction < 0 || direction >= Direction::Count) return;

    switch(direction){
        // TODO: move the individual one cell on the map, when there is one (P-40).
        case Direction::Left:   // x - 1
            break;
        case Direction::Right:  // x + 1
            break;
        case Direction::Top:    // y - 1
            break;
        case Direction::Down:   // y + 1
            break;
    }

    // Walking at an easy pace: the energy of Activity::Normal (1.5 MET), so it does
    // not tire. TODO: real walking is 2.5-5 MET (Compendium); an activity level
    // between Normal and Exercise would fit it better.  A
    human.setActivity(Activity::Normal);

    // Spec 5.5 measures 40-60% of VO2max. Easy walking is below that, so the block
    // is reduced (an assumption):
    // - noradrenaline and adrenaline at half of 5.5, because both grow with intensity;
    // - no cortisol: low-intensity work gives no cortisol response (5.5, +5.7 +- 11%
    //   at 40% of VO2max);
    // - no glucose: its fall was measured after prolonged work at moderate load;
    // - no vasopressin: in 5.5 it follows the sweat, and applyHydrationEffect() already
    //   answers the water lost.
    // Catecholamines rise and fall within minutes of the effort, so they are held as a
    // plateau for one step (as in applyThreatEffect) instead of a half-sine: walking
    // N steps holds them N steps, and they fall back when the calls stop.
    // Level units = strength x 100, as in the threat constants of BodyActivity.h.
    const double minutes = calibratedStepSeconds / secondsPerMinute;
    human.applyPersistentStimulus(Hormone::Noradrenaline, 12.5, minutes, calibratedStepSeconds); // +75% / 600%   D/A
    human.applyPersistentStimulus(Hormone::Adrenaline,    2.5,  minutes, calibratedStepSeconds); // +50% / 2000%  D/A
}

void resolveFight(Human &human, bool won) {
    // Winning raises it, losing lowers it (+-5% / 100%).
    human.applyStimulus(Hormone::Testosterone, 0.05, won, 15.0);
}