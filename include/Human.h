#pragma once
#include <torch/torch.h>
#include <iostream>

typedef struct placeRecognition{
    int x;
    int y;
    int placeLabel;
} PlaceRecognition;

typedef struct hormonalSet{
	// Essential for survival behavior
	int cortisol;
	int melatonin;
	int adenosine;
	int ghrelin;
	int glucose;
	int leptin;
	int vasopressin;
	int adrenaline;
	int dopamine;
	// Social and reproductive structure
	int testosterone;
	int estradiol_progesterone;
	int oxytocin;
	int prolactin;
	int serotonin; // Neuromodulator
	int endorphin;
} HormonalSet;

typedef struct generalSpecs{
	int age;
	int sex;
    int strength;
    int hungry;
    int thirsty;
    int fatigue;
    int health;
    int sleepy;
    int libido;
    int reward;
    int fear;
    int anger;
    int happiness;
    int sadness;
    int disgust;
    PlaceRecognition place;
} GeneralSpecs;

typedef struct manSpecs{
	int testosterone;
} ManSpecs;

typedef struct womanSpecs{
	int menstrualPhase;
	int menstrualInit;
	bool pregnant;
	int pregnantInit;
} WomanSpecs;

typedef struct interactionMemory{
	int humanId;
	GeneralSpecs generalSpecsDiff;
	manSpecs manSpecsDiff;
	womanSpecs womanSpecsDiff;
} InteractionMemory;

typedef struct learningMemory {
	int subjectId;
	int level;
} LearningMemory;

typedef struct item {
	int itemID;
	int value1;
	int value2;
	int value3;
} Item;

class Man{
public:
	void takeAction(int id);
private:
	HormonalSet hormonalSet;
	GeneralSpecs specs;
	ManSpecs manSpecs;
	InteractionMemory* interactionTable;
	LearningMemory* LearningTable;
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

struct MLP:torch:nn::Module {
	torch::nn::Linear hidden{nullptr}, output{nullptr};

	MLP(int n_in, int n_hidden, int n_out){
		hidden = register_module("hidden", torch::nn::Linear(n_in, n_hidden));
		output = register_module("output", torch::nn::Linear(n_hidden, n_out));
		for (auto& p : parameters()) p.set_requires_grad(false);
	}

	torch::Tensor forward(torch::Tensor x){
		x = torch::relu(hidden->forward(x));
		return torch::relu(output->forward(x));
	}

	int num_weights(){
		int n = 0;
		for (auto& p : parameters()) n += p.numel();
		return n;
	}

	std::vector<float> get_weights() {
		std::vector<float> w;
		w.reserve(num_weights());

		for (auto& p : parameters()) {
			auto t = p.contiguous().view(-1);
			float* d = t.data_ptr<float>();
			w.insert(w.end(), d, d + t.numel());
		}

		return w;
	}

	void set_weights(const std::vector<float>& w) {
        TORCH_CHECK((int64_t)w.size() == num_weights(), "tamanho do vetor errado");
        torch::NoGradGuard no_grad;
        size_t off = 0;
        for (auto& p : parameters()) {
            int64_t n = p.numel();
            auto src = torch::from_blob(const_cast<float*>(w.data() + off),
                                        {n}, torch::kFloat32);
            p.copy_(src.view(p.sizes()));
            off += n;
        }
    }
}

std::unordered_map<int, std::string> idToAction = {
    {0, "eat"},
    {1, "drink"},
    {2, "talk"},
	{3, "sleep"},
	{4, "rest"},
	{5, "touch"},
	{6, "flee"},
	{7, "confront"},
	{8, "court"},
	{9, "court"},
};

std::unordered_map<int, std::string> itemToId = {
    {"empty", 0},
    {"food", 1},
	{"water", 2},
};

std::unordered_map<int, std::string> idToItem = {
    {0, "empty"},
    {1, "food"},
    {2, "water"},
};