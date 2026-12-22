#ifndef EA_HUMAN_SOCIETY_HUMAN_H
#define EA_HUMAN_SOCIETY_HUMAN_H

#include <cstdint>
#include <vector>

#include "Utils.h"
#include "Actions.h"
#include "Probs.h"
#include "Hormones.h"
#include "Chromosome.h"

// int16_t -> −32768 to 32767 -> It represents: −327,68 to 327,67
// uint16_t -> 0 to 65535 -> It represents: 0 to 655,35
// uint8_t -> 0 to 255
// int8_t -> -128 to 127

typedef struct placeRecognition{
    uint8_t x;
    uint8_t y;
    uint8_t placeLabel;
} PlaceRecognition;

typedef struct item {
	uint8_t itemID;
	int value1;
	int value2;
	int value3;
} Item;

class Human{
public:
	void takeAction(int id);
	void takeAction();
	Chromosome cromossomial; // vector[action_id][hormonal_id], pesos reais efetivos

private:
	HormonalLevels hormonalLevels = defaultHormonalLevels;
	StimulusQueue stimulusQueue = defaultStimulusQueue;
	Item PickedItem{};
	// Internal Functions
	void initHuman();
	// Human Body Working
	void bodyUpdate();
	// Actions

public:
	// Constructor
	Human(int wMap = 0);
	// Recebe genes do AG sem consumir o gerador aleatorio da simulacao.
	explicit Human(const Chromosome& chromosome);
	// Destructor
	~Human() = default;
	// Member Functions
	void setPosition(int x, int y);

	// Minimal public operations used by the terminal demonstration and tests.
	void applyStimulus(int hormone, double a, double b, double step, bool positive);
	void updateHormones(double step = 1.0);
	int selectAction() const;
	const HormonalLevels& getHormonalLevels() const { return hormonalLevels; }
};

#endif
