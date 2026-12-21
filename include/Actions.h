#ifndef EA_HUMAN_SOCIETY_ACTIONS_H
#define EA_HUMAN_SOCIETY_ACTIONS_H

#include <string>

#include "Utils.h"

namespace Action {
    enum : int {
        //                     Grupos (tabela de estímulos)
        WakeUp        = 0,  // Hipotálamo
        Sleep         = 1,  // Hipotálamo, Tronco encefálico
        StayAwake     = 2,  // Hipotálamo                      (Ficar sem dormir)
        Eat           = 3,  // Hipotálamo, Tronco encefálico
        EatTasty      = 4,  // Sistema de recompensa           (Comer algo muito saboroso)
        Drink         = 5,  // Hipotálamo
        Exercise      = 6,  // Córtex, Hipotálamo
        FollowRoutine = 7,  // Hipotálamo, Córtex, Tronco encefálico
        Breastfeed    = 8,  // Hipotálamo
        Touch         = 9,  // Sistema límbico, Hipotálamo
        Talk          = 10, // Córtex, Hipotálamo, Sistema de recompensa
        Laugh         = 11, // Córtex, Sistema límbico
        Mate          = 12, // Hipotálamo, Sistema de recompensa
        Confront      = 13, // Sistema límbico, Hipotálamo     (Discussão / conflito)
        // Da lista antiga, sem linha na tabela de estímulos
        Rest          = 14,
        Court         = 15,
        Flee          = 16,
        // Lado ativo de linhas passivas da tabela (ainda sem linha própria)
        Praise        = 17, // elogiar            <- Ganhar status / ser elogiado
        Reject        = 18, // rejeitar/humilhar  <- Rejeição / humilhação
        Isolate       = 19, // isolar-se          <- Isolamento social
        Attack        = 20, // atacar             <- Ser atacado
        Compete       = 21, // competir           -> Vencer / Perder competição

        Count         = 22
    };
}

inline const Bimap<int, std::string> actionMap = {
    {Action::WakeUp,        "wake_up"},
    {Action::Sleep,         "sleep"},
    {Action::StayAwake,     "stay_awake"},
    {Action::Eat,           "eat"},
    {Action::EatTasty,      "eat_tasty"},
    {Action::Drink,         "drink"},
    {Action::Exercise,      "exercise"},
    {Action::FollowRoutine, "follow_routine"},
    {Action::Breastfeed,    "breastfeed"},
    {Action::Touch,         "touch"},
    {Action::Talk,          "talk"},
    {Action::Laugh,         "laugh"},
    {Action::Mate,          "mate"},
    {Action::Confront,      "confront"},
    {Action::Rest,          "rest"},
    {Action::Court,         "court"},
    {Action::Flee,          "flee"},
    {Action::Praise,        "praise"},
    {Action::Reject,        "reject"},
    {Action::Isolate,       "isolate"},
    {Action::Attack,        "attack"},
    {Action::Compete,       "compete"},
};

// Itens (substitui idToItem / itemToId)
inline const Bimap<int, std::string> itemMap = {
    {0, "empty"},
    {1, "food"},
    {2, "water"},
};

// Usage:
//   actionMap.byLeft(1)                      -> "sleep"
//   actionMap.byRight("flee")                -> 16
//   actionMap.byLeft(static_cast<int>(Action::Talk)) -> "talk"

#endif
