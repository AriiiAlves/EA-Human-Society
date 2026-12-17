#include "Human.h"

void Man::initHuman(){
    MLP net(2, 4, 1);   // 2 inputs, 4 hidden, 1 output
    std::cout << "Genes: " << net.num_weights() << "\n";  // 2*4+4 + 4*1+1 = 17
    std::vector<float> w = net.get_weights();

    for (auto& g : w) g += 0.1f;
    net.set_weights(w);
}