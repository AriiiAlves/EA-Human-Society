#include "Human.h"

#include <iostream>
#include <limits>

Human::Human(int) : hormonalLevels(defaultHormonalLevels), stimulusQueue(defaultStimulusQueue) {
	initHuman();
}

Human::Human(const Chromosome& chromosome) : cromossomial(chromosome) {
	validateChromosome(cromossomial);
}

void Human::initHuman(){
	// Preserva a inicializacao legada, convertendo para pesos efetivos reais.
	if(this->cromossomial.size() != 0) this->cromossomial.clear();
	std::vector<double> actionWeights;
	for(int i = 0; i < Action::Count; i++){
		for(int j = 0; j < Hormone::Count; j++) {
			actionWeights.push_back(static_cast<double>(randomWeight()) / 10.0);
		}
		this->cromossomial.push_back(actionWeights);
		actionWeights.clear();
	}
}

void Human::applyStimulus(int hormone, double a, double b, double step, bool positive) {
	if (hormone < 0 || hormone >= Hormone::Count) return;
	::applyStimulus(stimulusQueue[hormone], a, b, step, positive);
}

void Human::bodyUpdate(){
	double step = 1.0;
	hormonalUpdate(hormonalLevels, stimulusQueue, step);
}

void Human::updateHormones(double step) {
	hormonalUpdate(hormonalLevels, stimulusQueue, step);
}

int Human::selectAction() const {
	validateChromosome(cromossomial);
	uint8_t bestActionId = 0;
	double bestActionScore = -std::numeric_limits<double>::infinity();

	for(int i = 0; i < Action::Count; i++){
		double actionScore = 0;
		for(int j = 0; j < Hormone::Count; j++) {
			// Weight: peso real, sem divisao adicional por 10.
			// Hormone: (uint16_t / 100) -> 0 to 655.35
			actionScore += cromossomial[i][j] *
			               (((double) hormonalLevels.at(j)) / 100.0);
		}
		if(actionScore > bestActionScore){
			bestActionScore = actionScore;
			bestActionId = static_cast<uint8_t>(i);
		}
	}

	return bestActionId;
}

void Human::takeAction(){
	const int bestActionId = selectAction();
	std::cout << "Action taken: " << actionMap.byLeft(bestActionId) << std::endl;

	switch (bestActionId) {
		case Action::WakeUp:
		case Action::Sleep:
		case Action::StayAwake:
		case Action::Eat:
		case Action::EatTasty:
		case Action::Drink:
		case Action::Exercise:
		case Action::FollowRoutine:
		case Action::Breastfeed:
		case Action::Touch:
		case Action::Talk:
		case Action::Laugh:
		case Action::Mate:
		case Action::Confront:
		case Action::Rest:
		case Action::Court:
		case Action::Flee:
		case Action::Praise:
		case Action::Reject:
		case Action::Isolate:
		case Action::Attack:
		case Action::Compete:
			// Action effects are outside the scope of this core simulation.
			break;
	}
}

void Human::takeAction(int id){
	if (id >= 0 && id < Action::Count) {
		std::cout << "Action taken: " << actionMap.byLeft(id) << std::endl;
	}
}

void Human::setPosition(int x, int y){
	// The map/environment is not implemented yet; retain the API without inventing behavior.
	(void) x;
	(void) y;
}
