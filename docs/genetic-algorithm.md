# Algoritmo genético

O módulo `GeneticAlgorithm` evolui os pesos da Utility AI. Ele não calcula vida,
não executa estímulos e não avança o modelo hormonal. A avaliação biológica deve
ser fornecida pela simulação através de `Evaluator`.

## Fluxo implementado

1. Criar 100 cromossomos aleatórios com pesos reais.
2. Entregar a população ao avaliador, solicitando 300 segundos de tempo simulado.
3. Preservar os cromossomos dos dois indivíduos com maior pontuação.
4. Selecionar 49 pares por torneios de três participantes.
5. Gerar dois filhos por par, pela média aritmética de cada gene dos pais.
6. Mutar cada gene dos filhos com probabilidade `1.0 / geneCount`, somando
   um ruído normal de média zero e desvio padrão `sigma`.
7. Avaliar novamente os 98 filhos e os dois elites.

Cada torneio sorteia três índices distintos da população inteira. Os torneios
são independentes: um pai pode vencer várias vezes e pode ser selecionado nos
dois lados de um cruzamento. Os elites também participam. Empates, tanto no
torneio quanto no elitismo, favorecem o menor índice original.

A média simples produz dois filhos iguais antes da mutação. As decisões de
mutação e os ruídos são sorteados separadamente para cada filho. Os elites não
passam por nenhum desses operadores. Genes podem ultrapassar a faixa inicial:
não há saturação após a mutação. Valores não finitos são rejeitados.

## Representação e parâmetros

`Chromosome` preserva a matriz `vector<vector<double>>`, indexada por ação e
hormônio. As dimensões vêm dos enums, atualmente 22 × 18 = 396 genes.
O peso é efetivo: o antigo inteiro 25, antes dividido por dez na Utility AI,
agora corresponde ao gene 2.5. A escala hormonal e a soma ponderada não mudaram.

São fixos: população de 100, dois elites, 49 pares, torneio de três, 300 segundos
simulados por avaliação e probabilidade de mutação `1.0 / geneCount`.

`Configuration` permite configurar:

| Campo | Significado | Padrão |
|---|---|---|
| `sigma` | Desvio padrão da mutação, finito e não negativo | Deve ser informado |
| `seed` | Semente do gerador exclusivo do AG | 42 |
| `initialMinimum` | Menor peso inicial | -12.8 |
| `initialMaximum` | Limite superior do sorteio uniforme | 12.7 |
| `transitions` | Quantas novas gerações produzir | 10 |

A faixa inicial preserva a escala efetiva do projeto. Sigma zero desativa a
perturbação. O exemplo usa sigma 0.5, sem alegar calibração biológica.

O construtor legado de `Human` continua sorteando pesos como antes, agora
convertidos para reais. `Human(chromosome)` recebe os genes sem consumir sorteios
do gerador biológico. O AG usa somente seu próprio `mt19937`.

## Integração com a simulação

O avaliador tem a assinatura:

```cpp
Fitness(const Population& population, std::chrono::seconds duration);
```

Ele deve criar um episódio novo, reinicializar cenário e indivíduos, executar
300 segundos simulados e devolver os pontos de vida na ordem recebida. A lista
deve conter 100 valores finitos e não negativos. Zero é uma pontuação válida.

Exemplo de adaptação (as funções de cenário abaixo pertencem à futura simulação):

```cpp
namespace GA = GeneticAlgorithm;
GA::Configuration configuration{0.5};
configuration.transitions = 20;

auto evaluator = [](const GA::Population& chromosomes,
                    std::chrono::seconds duration) -> GA::Fitness {
    std::vector<Human> individuals;
    individuals.reserve(chromosomes.size());
    for (const auto& chromosome : chromosomes) {
        individuals.emplace_back(chromosome);
    }
    // A implementar pelo responsável pela simulação:
    // criar cenário novo, avançar duration.count() segundos simulados
    // e retornar um valor de vida por indivíduo, na mesma ordem.
    return simulateEpisodeAndReadLife(individuals, duration);
};
auto result = GA::evolve(configuration, evaluator);
```

`simulateEpisodeAndReadLife` é apenas um nome ilustrativo, não uma função do
projeto. Não se deve substituir essa função por uma espera real.

Cada chamada ao avaliador inclui todos os indivíduos, inclusive os elites.
Somente genes são herdados: vida, cenário e outros estados pertencem ao episódio.
O módulo descarta as avaliações antigas ao gerar uma população; uma lista vazia
indica avaliação pendente e não é aceita pela seleção.

A população inicial avaliada é a geração zero. G transições executam G+1
avaliações completas. `EvolutionResult` contém a população final, seu fitness e
o melhor fitness e a média de cada geração. Uma avaliação estocástica pode
reduzir o melhor fitness mesmo com elitismo.

Com semente, configuração e avaliador determinístico iguais, o resultado se
repete na mesma implementação da biblioteca padrão. Distribuições aleatórias
não garantem a mesma sequência entre plataformas.

## Compilação e testes

O projeto continua requerendo C++17, CMake 3.16+ e SDL2 com arquivos de desenvolvimento.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/genetic_demo
```

Em geradores multiconfiguração, o executável pode ficar em `build/Release`.
A demonstração é separada da main hormonal: executa cinco transições com uma
avaliação artificial que favorece pesos próximos de zero. Ela recebe o contrato
de 300 segundos, mas não executa a simulação biológica. Sua melhoria de pontuação
não demonstra sobrevivência, validade científica ou otimização de vida real.

Os testes novos usam verificações que permanecem ativas em Release. Cobrem
dimensões, entradas inválidas, avaliação, seleção, operadores, elitismo,
reavaliação e reprodução de resultados com semente fixa. A conexão com a
avaliação real permanece sob responsabilidade do módulo de simulação.
