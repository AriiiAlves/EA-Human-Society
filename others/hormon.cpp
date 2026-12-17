#include <vector>
#include <math.h>
#include <cstdio>
#include <iostream>

void stimulus(std::vector<double> &E, double a, double b, double step, bool positive){
    double x;
    double t = 0;
    // a = Força
    // b = Amortecimento
    // h = Passo (de h=1 -> 1 em 1 s)
    // positive = positivo (true) / negativo (false)

    while((x = a * sin((t * step) / b)) >= 0){
        if(!positive) x = 0.0 - x;
        if(t < E.size()) E[t] += x; // Incrementa no respectivo lugar da fila temporal
        else E.push_back(x);
        t++;
    }
}

int main(){
    double H_0 = 1; // H_0
    double H = H_0;
    double d = 10.0;
    double step = M_PI / d; // Passos em segundos
    std::vector <double> E;
    std::vector <double> E_f;
    std::vector <double> f;
    std::vector <double> t;
    double sum_E;

    for(int i = 1; i <= 50; i++){
        // Aplica estímulo positivo
        if(i == 5){
            stimulus(E, 1.0, 1.0, step, true);
        }
        // Aplica estímulo positivo
        if(i == (int) 5 + d){
            stimulus(E, 1.0, 1.0, step, true);
        }
        // Aplica estímulo negativo
        if(i == (int) d * 3){
            stimulus(E, 1.0, 1.0, step, false);
        }

        if(E.size() == 0) sum_E = 0;
        else {
            sum_E = E.front();   // Pega primeiro valor
            E.erase(E.begin());  // Apaga valor já utilizado da série temporal
        }

        E_f.push_back(sum_E);
        f.push_back(H); // Guarda série temporal
        t.push_back(step * i);
        H = H + sum_E + (H_0 - H) * step;
    }

    FILE* gp = popen("gnuplot -persist", "w");   // no Windows: _popen
    if (!gp) return 1;

    fprintf(gp, "set grid\n");
    fprintf(gp, "set xlabel 't'\n");
    fprintf(gp, "plot '-' with linespoints title 'f(t)', "
                "'-' with linespoints title 'E_f(t)'\n");

    // 1o bloco: f
    for (std::size_t i = 0; i < f.size(); ++i) {
        fprintf(gp, "%f %f\n", t[i], f[i]);
    }
    fprintf(gp, "e\n");

    // 2o bloco: E_f
    for (std::size_t i = 0; i < E_f.size(); ++i) {
        fprintf(gp, "%f %f\n", t[i], E_f[i]);
    }
    fprintf(gp, "e\n");

    pclose(gp);   // no Windows: _pclose
}