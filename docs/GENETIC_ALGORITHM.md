# Algoritmo genético

O módulo `GeneticAlgorithm` ([GeneticAlgorithm.h](../include/GeneticAlgorithm.h),
[GeneticAlgorithm.cpp](../src/GeneticAlgorithm.cpp)) evolui os genes que decidem o
comportamento de cada `Human`: os **ganhos do instinto** e os **pesos da Utility AI**.
Ele não simula o corpo, não aplica estímulos e não calcula vida. Quem faz isso é a
simulação, através de um **avaliador** (`Evaluator`), que ainda não existe (P-37 em
[ARCH_DECISIONS.md](ARCH_DECISIONS.md)).

Este documento explica o que cada gene faz dentro do `Human`, como uma geração vira
a próxima e como ligar o AG à simulação. As decisões e os porquês ficam em
[ARCH_DECISIONS.md](ARCH_DECISIONS.md), seção 12.

## Estado atual

| Parte | Situação |
|---|---|
| Ciclo de gerações (seleção, cruzamento, mutação, elitismo) | Implementado e testado |
| Cromossomo com instinto + Utility AI | Implementado e testado |
| Avaliador real (simular o episódio e devolver a vida) | **Falta** (P-37) |
| Escolha de `sigma` | Arbitrário: 0,5 (P-38) |
| Análise dos genes aprendidos | Falta (P-39) |
| Ações ativas | **5 por enquanto** (Sleep, Rest, Eat, Drink, Shelter; D-10.2a) |

A demonstração `genetic_demo` roda o ciclo com uma pontuação artificial (favorece
pesos perto de zero). Ela prova que o ciclo funciona, **não** que os indivíduos
sobrevivem melhor.

## 1. O cromossomo

`Chromosome` é uma matriz `vector<vector<double>>`. Cada gene já é o valor usado,
sem escala escondida.

| Linha | Genes | Quem lê | Faixa inicial |
|---|---|---|---|
| 0 (`instinctRow`) | um ganho por `PrimitiveAction` (6) | `Human::instinctBehavior()` | 0,5 a 1,5 |
| 1 a 5 (`firstActionRow + ação`) | um peso por hormônio (18) | `instinctBehavior()` e `takeAction()` | −12,8 a 12,7 |

```
linha 0  [ sleep  eat  drink  rest  shelter_cold  shelter_heat ]   ganhos
linha 1  [ w(Sleep,   hormônio 0) ... w(Sleep,   hormônio 17) ]    pesos
linha 2  [ w(Rest,    0)          ... w(Rest,    17) ]
linha 3  [ w(Eat,     0)          ... w(Eat,     17) ]
linha 4  [ w(Drink,   0)          ... w(Drink,   17) ]
linha 5  [ w(Shelter, 0)          ... w(Shelter, 17) ]
```

As dimensões vêm dos enums, então mudam sozinhas quando uma ação volta:

```cpp
geneCount = PrimitiveAction::Count + ActiveAction::Count * Hormone::Count
          = 6 + 5 * 18 = 96       // com as 12 ações seriam 6 + 12 * 18 = 222
```

`validateChromosome()` (em [Chromosome.h](../include/Chromosome.h)) rejeita um
cromossomo com linhas a mais ou a menos, com uma linha do tamanho errado ou com um
gene não finito. O formato antigo (só pesos, sem a linha do instinto) é rejeitado.

Andar (`moveStimulus`) **não** tem genes: não é uma ação escolhida, e sim o meio de
chegar onde a ação escolhida acontece (P-50).

## 2. O que os genes fazem dentro do `Human`

### Pesos da Utility AI

A pontuação de cada ação é uma soma ponderada dos 18 hormônios, cada um como fração
do máximo (0 a 1):

```
score(ação) = Σ_hormônio  w[firstActionRow + ação][hormônio] × nível / 200
```

Em repouso, todos os níveis ficam perto de 100 (0,5). Então o peso decide o quanto
uma ação "agrada" em geral, e a variação dos hormônios em torno de 100 muda a ordem
entre as ações. Exemplo: um peso positivo no cortisol da linha de Sleep faz o
indivíduo preferir dormir quando o cortisol sobe.

### Ganhos do instinto

`instinctBehavior()` soma à pontuação uma **pressão** de cada necessidade:

```
pressão = 25 × clamp(ganho, 0,5, 1,5) × max(drive, 0)²
```

| Ganho (linha 0) | Drive | Pressiona |
|---|---|---|
| `Sleep` | `getSleepy()` | Sleep |
| `Eat` | `getHungry()` (0 a 2) | Eat |
| `Drink` | `getThirsty()` / 10 cm | Drink |
| `Rest` | cansaço (0 a 1) | Rest |
| `ShelterCold` | frio: (22 − T) / 22 | Shelter |
| `ShelterHeat` | calor: (T − 28) / 12 | Shelter |

A maior pontuação vence; um empate fica com o menor id. O ganho é lido já limitado à
faixa 0,5 a 1,5. Assim a evolução consegue deixar um indivíduo mais ou menos sensível
a uma necessidade, mas **não consegue desligá-la**. A mutação pode levar o gene para
fora da faixa, e isso não tem efeito além do limite.

**Escala K = 25.** Foi calibrada por Monte Carlo com 12 ações: com pesos sorteados na
faixa inicial, a melhor ação fica, na mediana, 25 pontos à frente de uma ação
qualquer. Com as 5 ações de agora, essa distância é menor:

| Ações | P50 | P75 | P90 | P99 | A ação dada já é a melhor |
|---|---|---|---|---|---|
| 12 | 24,6 | 36,8 | 47,8 | 66,9 | 8% |
| 5 | 15,9 | 28,8 | 40,5 | 60,6 | 20% |

Com 5 ações, uma necessidade normal (drive 1, pressão 25) ganha da preferência
hormonal em cerca de 2/3 dos indivíduos, contra metade com 12. K não foi mudado.

### Construtores

| Construtor | Genes |
|---|---|
| `Human()` | Sorteados com o `rng` global de [Probs.h](../include/Probs.h): ganhos em 0,5 a 1,5, pesos inteiros de −128 a 127 divididos por 10 |
| `Human(chromosome)` | Copiados do cromossomo, validados, **sem** consumir sorteios do `rng` |

O AG usa só o seu próprio `mt19937`, então ele não muda os sorteios da simulação, e
a simulação não muda os sorteios dele.

## 3. Uma geração

```
população (100) ──avaliar──► fitness (100 vidas)
     │
     ├─ 2 elites (as 2 maiores vidas) ───────────────────────────┐
     │                                                           ▼
     └─ 49 pares por torneio de 3 ─► média dos pais ─► mutação ─► 98 filhos
                                                                 │
                                         nova população (100) ◄──┘
```

1. `initializePopulation()`: 100 cromossomos, ganhos em 0,5 a 1,5 e pesos em
   [`initialMinimum`, `initialMaximum`).
2. `evaluatePopulation()`: o avaliador recebe a população e a duração de 300 s
   simulados, e devolve 100 vidas finitas e não negativas, na mesma ordem.
3. `selectElites()`: os dois maiores fitness passam intactos.
4. `selectParent()`, 98 vezes: sorteia 3 índices distintos da população inteira
   (elites incluídos) e fica com o de maior fitness.
5. `arithmeticCrossover()`: cada gene do filho é a média dos dois pais. Os dois filhos
   do par saem iguais.
6. `mutate()`: cada gene de cada filho muda com probabilidade `1 / geneCount`
   (1/96 hoje, cerca de um gene por filho), somando um ruído normal N(0, `sigma`). Os
   dois filhos recebem sorteios diferentes, então deixam de ser iguais.
7. Volta ao passo 2 com a nova população.

Detalhes que importam:

- Um pai pode vencer vários torneios e até cruzar consigo mesmo.
- Empates no torneio e no elitismo ficam com o menor índice.
- Não há limite depois da mutação: um peso pode sair da faixa inicial.
- Os pais não são alterados; só os filhos passam pelos operadores.
- Só os genes são herdados. Vida, hormônios, posição e corpo pertencem ao episódio.

## 4. Parâmetros

Fixos, em [GeneticAlgorithm.h](../include/GeneticAlgorithm.h):

| Constante | Valor |
|---|---|
| `populationSize` | 100 |
| `eliteCount` | 2 |
| `parentPairs` | 49 |
| Torneio | 3 participantes |
| `evaluationDuration` | 300 s simulados |
| `mutationProbability` | `1.0 / geneCount` |

Configuráveis, em `Configuration`:

| Campo | Significado | Padrão |
|---|---|---|
| `sigma` | Desvio padrão da mutação (não variância), finito e ≥ 0. Zero desliga a mutação | Obrigatório |
| `seed` | Semente do gerador do AG | 42 |
| `initialMinimum` | Menor peso inicial | −12,8 |
| `initialMaximum` | Limite superior do sorteio | 12,7 |
| `transitions` | Quantas novas gerações produzir | 10 |

A faixa −12,8 a 12,7 é a dos antigos pesos inteiros (−128 a 127) divididos por 10.
`sigma` = 0,5 no exemplo é arbitrário.

**300 s é pouco.** Um episódio de 5 minutos não chega a dar fome, sede ou sono, então
todos os indivíduos terminariam com a vida cheia. Para o AG separar bons de maus
comportamentos, o avaliador precisa simular dias (a fome tira vida depois de ~1 dia
sem comer e a sede mata em ~4 dias; ver D-9.6). Esse valor deve mudar quando o
avaliador real existir.

## 5. Ligando à simulação

```cpp
using Evaluator = std::function<Fitness(const Population&, std::chrono::seconds)>;
```

O avaliador deve, a cada chamada:

1. criar um episódio novo (cenário e indivíduos do zero);
2. criar um `Human(chromosome)` para cada cromossomo, na ordem recebida;
3. avançar o tempo simulado (nunca uma espera real) com `updateBody()` e
   `instinctBehavior()` a cada passo;
4. devolver a vida (`getBody().health`) de cada um, na mesma ordem.

```cpp
namespace GA = GeneticAlgorithm;
GA::Configuration configuration{0.5};
configuration.transitions = 20;

auto evaluator = [](const GA::Population& chromosomes,
                    std::chrono::seconds duration) -> GA::Fitness {
    std::vector<Human> individuals(chromosomes.begin(), chromosomes.end());
    const long steps = duration.count() / static_cast<long>(calibratedStepSeconds);
    for (long step = 0; step < steps; ++step) {
        for (Human& human : individuals) {
            // TODO: o cenário (hora, luz, temperatura) avança aqui.
            human.updateBody();
            human.instinctBehavior();
        }
    }
    GA::Fitness fitness;
    for (const Human& human : individuals) fitness.push_back(human.getBody().health);
    return fitness;
};
auto result = GA::evolve(configuration, evaluator);
```

O esboço acima ainda não faz parte do projeto. Falta: comida e água limitadas (hoje
comer e beber sempre funcionam, P-35), consequência de vida zero (P-30) e interações
entre indivíduos. Sem isso, todos sobrevivem do mesmo jeito.

O resultado (`EvolutionResult`) traz a população final, o fitness dela e, para cada
geração, o melhor fitness e a média. A geração inicial é a geração zero: G transições
fazem G + 1 avaliações. Com avaliação aleatória, o melhor fitness pode cair, mesmo
com elitismo.

Com a mesma semente, configuração e um avaliador determinístico, o resultado se
repete na mesma biblioteca padrão. As distribuições do C++ podem sortear sequências
diferentes em outras plataformas.

## 6. Compilação e testes

Requer C++17, CMake 3.16+ e SDL2 com os arquivos de desenvolvimento.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/genetic_demo
```

Em geradores multiconfiguração, o executável pode ficar em `build/Release`.

[test_genetic_algorithm.cpp](../tests/test_genetic_algorithm.cpp) cobre: dimensões e
validação do cromossomo, faixa dos ganhos, entradas inválidas, avaliação, torneio,
elitismo, cruzamento, mutação, reavaliação e repetição com semente fixa. As
verificações continuam ativas em Release. O uso dos genes no `Human` (pressão,
limite dos ganhos, empates) é testado em
[test_utility_ai.cpp](../tests/test_utility_ai.cpp).
