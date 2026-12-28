#ifndef EA_HUMAN_SOCIETY_ACTIONS_H
#define EA_HUMAN_SOCIETY_ACTIONS_H

#include <string>
#include "Utils.h"
#include "Hormones.h"

class Human;   // "existe uma classe Human, os detalhes vêm depois"

// Internal actions: what the individual can decide to do.
// Based on specs/stimulus-parameters.md.
namespace ActiveAction {
    enum : int {
        //                 Brain regions involved
        Sleep      = 0,  // Hypothalamus, brainstem
        Rest       = 1,  // No stimulus
        Eat        = 2,  // Hypothalamus, brainstem
        Drink      = 3,  // Hypothalamus
        Shelter    = 4,  // Affects the environment, not hormones (was 10)
        // Disabled for now: only the five actions above are being tested.
        // ForageFood = 4,  // Cortex, hypothalamus
        // FetchWater = 5,  // Cortex, hypothalamus
        // Travel     = 6,  // Cortex, hypothalamus
        // Fight      = 7,  // Limbic system, hypothalamus
        // Flee       = 8,  // Limbic system, brainstem
        // Affiliate  = 9,  // Cortex, limbic system, reward system
        // Tend       = 11, // Affects health, not hormones (caring for someone)

        Count      = 5      // was 12 with all the actions
    };
}

inline const Bimap<int, std::string> activeActionMap = {
    {ActiveAction::Sleep,      "sleep"},
    {ActiveAction::Rest,       "rest"},
    {ActiveAction::Eat,        "eat"},
    {ActiveAction::Drink,      "drink"},
    {ActiveAction::Shelter,    "shelter"},
    // {ActiveAction::ForageFood, "forage_food"},
    // {ActiveAction::FetchWater, "fetch_water"},
    // {ActiveAction::Travel,     "travel"},
    // {ActiveAction::Fight,      "fight"},
    // {ActiveAction::Flee,       "flee"},
    // {ActiveAction::Affiliate,  "affiliate"},
    // {ActiveAction::Tend,       "tend"},
};

// Internal actions that the individual can't decide to do.
namespace PassiveAction {
    enum : int {
        //                 Brain regions involved
        WakeUp     = 0,  // Hypothalamus, brainstem

        Count      = 1
    };
}

inline const Bimap<int, std::string> passiveActionMap = {
    {PassiveAction::WakeUp,      "wakeup"},
};

// The drives of Human::instinctBehavior(), one gain (gene) each. A drive does not
// choose for the individual: it adds a pressure to the Utility AI score of its
// action, which grows as the need grows. Cold and heat both press Shelter.
// Here, and not in Human.h, because Chromosome.h needs Count and cannot include Human.h.
namespace PrimitiveAction {
    enum : int {
        //                  Drive        -> action it presses
        Sleep       = 0,  // sleepiness  -> ActiveAction::Sleep
        Eat         = 1,  // hunger      -> ActiveAction::Eat
        Drink       = 2,  // thirst      -> ActiveAction::Drink
        Rest        = 3,  // tiredness   -> ActiveAction::Rest
        ShelterCold = 4,  // cold        -> ActiveAction::Shelter
        ShelterHeat = 5,  // heat        -> ActiveAction::Shelter

        Count       = 6
    };
}

inline const Bimap<int, std::string> primitiveActionMap = {
    {PrimitiveAction::Sleep,       "sleep"},
    {PrimitiveAction::Eat,         "eat"},
    {PrimitiveAction::Drink,       "drink"},
    {PrimitiveAction::Rest,        "rest"},
    {PrimitiveAction::ShelterCold, "shelter_cold"},
    {PrimitiveAction::ShelterHeat, "shelter_heat"},
};

// Where the individual walks to, one map cell per call of moveStimulus().
// Top and Down follow the screen: y grows downwards.
namespace Direction {
    enum : int {
        Left   = 0,  // x - 1
        Right  = 1,  // x + 1
        Top    = 2,  // y - 1
        Down   = 3,  // y + 1

        Count  = 4
    };
}

inline const Bimap<int, std::string> directionMap = {
    {Direction::Left,  "left"},
    {Direction::Right, "right"},
    {Direction::Top,   "top"},
    {Direction::Down,  "down"},
};

void activeActionStimulus(Human &human, int action);
void passiveActionStimulus(Human &human, int action);
// Walking, one step (calibratedStepSeconds) in `direction` (Direction::Left to Down).
// Not an ActiveAction: the Utility AI does not choose it. Later, the chosen action
// will guide the walk (Drink -> walk to the water). Call it once per step while the
// individual walks; the hormones hold a plateau while the calls go on.
void moveStimulus(Human &human, int direction);
void resolveFight(Human &human, bool won);

// Items (replaces idToItem / itemToId)
inline const Bimap<int, std::string> itemMap = {
    {0, "empty"},
    {1, "food"},
    {2, "water"},
};

// Usage:
//   activeActionMap.byId(1)                 -> "rest"
//   activeActionMap.byLabel("flee")         -> 8
//   activeActionMap.byId(ActiveAction::Eat) -> "eat"

#endif
