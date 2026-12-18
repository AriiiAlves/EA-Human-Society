#include "Human.h"

void Human::initHuman(){
    // Init action weights (-128 to 127 -> -12,8 to 12,7)
    if(this->cromossomial.size() != 0) this->cromossomial.clear();
    std::vector<weightType> actionWeights;
    for(int i = 0; i < actionMap.size(); i++){
        for(int j = 0; j < sizeof(hormonalLevels); j++) {
            actionWeights.push_back(randomWeight());
        }
        this->cromossomial.push_back(actionWeights);
        actionWeights.clear();
    }
}

void Human::bodyUpdate(){
    double step = 1.0;
    hormonalUpdate(hormonalLevels, stimulusQueue, step);
}

void Human::takeAction(){
    uint8_t bestActionId = 0;
    double bestActionScore = 0;
    double actionScore = 0;

    for(int i = 0; i < actionMap.size(); i++){
        for(int j = 0; j < sizeof(this->hormonalLevels); j++) {
            // Weight: (uint8_t / 10) -> 0 to 25.5
            // Hormone: (uint16_t / 100) -> 0 to 655.35
            actionScore += (((double) cromossomial[i][j]) / 10.0) * (((double) hormonalLevels[j]) / 100.0) ;
        }
        if(actionScore > bestActionScore){
            bestActionScore = actionScore;
            bestActionId = i;
        }
    }

    std::cout << "Action taken: " << actionMap.byLeft(bestActionId) << std::endl;
    
    switch (bestActionId) {
        case Action::WakeUp:
            break;
        case Action::Sleep:
            break;
        case Action::StayAwake:
            break;
        case Action::Eat:
            break;
        case Action::EatTasty:
            break;
        case Action::Drink:
            break;
        case Action::Exercise:
            break;
        case Action::FollowRoutine:
            break;
        case Action::Breastfeed:
            break;
        case Action::Touch:
            break;
        case Action::Talk:
            break;
        case Action::Laugh:
            break;
        case Action::Mate:
            break;
        case Action::Confront:
            break;
        case Action::Rest:
            break;
        case Action::Court:
            break;
        case Action::Flee:
            break;
        case Action::Praise:
            break;
        case Action::Reject:
            break;
        case Action::Isolate:
            break;
        case Action::Attack:
            break;
        case Action::Compete:
            break;
    }
}