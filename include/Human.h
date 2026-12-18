#pragma once
#include <vector>
#include <iostream>
#include "Utils.h"
#include "Actions.h"
#include "Probs.h"
#include "Hormones.h"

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
	std::vector<std::vector <int8_t>> cromossomial; // vector[action_id][hormonal_id]
private:
	HormonalLevels hormonalLevels = defaultHormonalLevels;
	StimulusQueue stimulusQueue = defaultStimulusQueue;
	Item PickedItem;
	// Internal Functions	
	void initHuman();
	// Human Body Working
	void bodyUpdate();
	// Actions
	void takeAction();
public:
	// Constructor
	Human(int wMap);
	// Destructor
	~Human();
	// Member Functions
	void setPosition(int x, int y);
};