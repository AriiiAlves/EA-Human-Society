# EA-Human-Society: decisões de arquitetura

Este documento explica **por que** cada parte do modelo é como é: a razão de cada
número e de cada escolha, com as fontes. O **como** fica nos comentários do código
(principalmente [BodyActivity.h](../include/BodyActivity.h) e
[Human.h](../include/Human.h)), em [GENETIC_ALGORITHM.md](GENETIC_ALGORITHM.md) e,
com simulações e gráficos, em [HUMAN_OVERVIEW.pdf](HUMAN_OVERVIEW.pdf) (como usar o
`Human` e como cada ação mexe nos hormônios) e em [necessidades.pdf](necessidades.pdf)
(da época das 12 ações).

Ele serve para consulta antes de mudar algo. Antes de alterar um valor, procure a
decisão correspondente: ela diz de onde o valor veio, o que foi descartado e o que
justificaria mudá-lo. Ao tomar uma decisão nova, acrescente uma entrada no mesmo
formato.

A fonte primária de toda a fisiologia é
[specs/stimulus-parameters.md](../specs/stimulus-parameters.md) (chamada aqui de
**spec**). As referências numeradas `[n]` são as da seção 10 da spec. As fontes
que não estão na spec aparecem com o nome do autor e estão todas na
[seção 14](#14-referências).

---

## Sumário

1. [Convenções](#1-convenções)
2. [Base do projeto](#2-base-do-projeto)
3. [Motor hormonal](#3-motor-hormonal)
4. [Estímulos](#4-estímulos)
5. [Ritmos diários e luz](#5-ritmos-diários-e-luz)
6. [Temperatura](#6-temperatura)
7. [Água do corpo](#7-água-do-corpo)
8. [Energia e fome](#8-energia-e-fome)
9. [Ameaça, doença, despertar, sono e saúde](#9-ameaça-doença-despertar-sono-e-saúde)
10. [Ações](#10-ações)
11. [Fluxo de atualização e API](#11-fluxo-de-atualização-e-api)
12. [Decisão (instinto e Utility AI) e algoritmo genético](#12-decisão-instinto-e-utility-ai-e-algoritmo-genético)
13. [Testes, pendências e problemas conhecidos](#13-testes-pendências-e-problemas-conhecidos)
14. [Referências](#14-referências)

---

## 1. Convenções

### Etiquetas de evidência

As mesmas da spec e dos comentários do código:

| Etiqueta | Significado |
|---|---|
| **M** | Medido em humanos: o valor vem do artigo citado |
| **D** | Derivado de dados humanos citados, com a conta mostrada |
| **C** | Calculado resolvendo a equação do modelo |
| **A** | Suposição do modelo: não há curva humana; não é afirmação médica |
| **P** | Substituto (*proxy*): o sinal não é medido no sangue de forma que reflita o cérebro |

### Formato de cada decisão

Cada decisão tem um número (`D-x.y`) e os campos abaixo. Campos sem conteúdo são
omitidos.

- **Decisão:** o que foi escolhido.
- **Por quê:** o raciocínio.
- **Fontes:** artigos, com etiqueta.
- **Descartado:** alternativas consideradas e o motivo.
- **Código:** onde está.
- **Teste:** o que garante o comportamento.
- **Mudaria se:** o que justificaria rever.

### Escala usada nas contas

Todo valor do modelo é uma porcentagem de H0 (nível de repouso = 100). A conversão
de uma variação medida para o modelo é sempre a mesma (D-3.2):

```
porcentagem do modelo = variação medida (%) / FS (%) × 100
força (0 a 1)         = variação medida (%) / FS (%)
```

Exemplo: a insulina sobe +300% após uma refeição e tem FS 400%, então a força é
0,75.

---

## 2. Base do projeto

### D-2.1 Linguagem e compilação

- **Decisão:** C++17, CMake 3.16 ou superior. SDL2 é exigida na compilação, mas
  ainda não é usada.
- **Por quê:** requisito do trabalho. C++17 permite `inline constexpr` em headers
  (constantes sem definição duplicada), `std::clamp` e *structured bindings*.
- **Código:** [CMakeLists.txt](../CMakeLists.txt).
- **Teste:** 7 testes registrados no CTest: `hormones`, `utility_ai`, `actions`,
  `environmental`, `application_runs`, `genetic_algorithm`, `genetic_demo_runs`.

### D-2.2 A spec como fonte única da fisiologia

- **Decisão:** todo número fisiológico sai da spec ou de um artigo citado aqui.
  Valores sem fonte são marcados **A** no código.
- **Por quê:** a tabela original do README foi gerada por um modelo de linguagem e
  três linhas dela são contraditas pela literatura (spec, seção 9). Ter a etiqueta
  ao lado de cada número permite saber o que é medido e o que é chute.
- **Descartado:** a tabela do README (serotonina ao comer, testosterona forte ao
  vencer, luz de fogueira suprimindo melatonina, adrenalina no frio, cortisol no
  isolamento). Ver spec, seções 9.1 a 9.5.

### D-2.3 Um indivíduo padrão

- **Decisão:** todos os indivíduos têm o mesmo corpo: adulto de 70 kg, 42 L de
  água, 13,5% de gordura, glicogênio cheio. Só os pesos da Utility AI (os genes)
  diferem.
- **Por quê:** pedido explícito ("a pessoa mais mediana e padrão possível; todos os
  indivíduos serão iguais"). Isola o efeito dos genes: diferenças de comportamento
  vêm só da decisão, não do corpo.
- **Código:** `defaultBodyVars` em [Human.h](../include/Human.h).
- **Mudaria se:** o projeto introduzir sexos, idades ou variação individual (por
  exemplo, ED50 da luz por indivíduo, com CV 26% [10]).

---

## 3. Motor hormonal

### D-3.1 Escala 0 a 200, com H0 = 100

- **Decisão:** cada hormônio é um `double` entre 0 e 200. O repouso H0 vale 100,
  então o nível lê direto como "% de H0".
- **Por quê:** a spec usava `uint16` com H0 = 32768. Com `double`, não há
  estouro nem arredondamento, e hormônios lentos (que mudam menos de 1 unidade por
  passo) não ficam presos. A escala só depende de `hormonTypeMax`.
- **Descartado:** inteiros (`uint16`, `int16`): o arredondamento a cada passo
  travava hormônios lentos como cortisol e serotonina.
- **Código:** `hormonTypeMax`, `H0` em [Hormones.h](../include/Hormones.h).

### D-3.2 Escala cheia (FS) e força = Δ% / FS

- **Decisão:** cada hormônio tem uma escala cheia FS (spec, seção 2): a variação
  percentual que leva o nível de H0 ao máximo. A força de um estímulo é a variação
  medida dividida pelo FS. O resultado fica entre 0 e 1.
- **Por quê:** os hormônios variam em ordens de grandeza diferentes. A adrenalina
  pode subir 20 vezes; a testosterona, poucas dezenas de %. Um FS por hormônio
  impede que qualquer estímulo citado sature a escala, e mantém a proporção entre
  estímulos do mesmo hormônio.
- **Fontes:** FS é escolha do modelo (**A**), posta logo acima da maior variação
  documentada (spec, seção 2).
- **Descartado:** um `enum Strength` (Weak, Medium, Strong). Substituído por
  porcentagens a pedido do usuário, porque perdia a informação medida.
- **Valores:**

| Hormônio | FS (%) | Hormônio | FS (%) |
|---|---|---|---|
| Cortisol | 400 | Adrenalina | 2000 |
| Melatonina | 900 | Noradrenalina | 600 |
| Adenosina | 100 | Dopamina | 300 |
| Grelina | 150 | Testosterona | 100 |
| Glicose | 100 | Estradiol | 500 |
| Insulina | 400 | Progesterona | 2000 |
| Leptina | 300 | Ocitocina | 800 |
| Vasopressina | 600 | Prolactina | 400 |
| Serotonina | 100 | Beta-endorfina | 500 |

- **Mudaria se:** um estímulo novo, medido, passar do FS. Nesse caso, aumentar o
  FS do hormônio e recalcular todas as forças dele.

### D-3.3 Decaimento próprio de cada hormônio

- **Decisão:** cada hormônio volta à base com a sua taxa, `k = ln 2 / meia-vida`,
  em min⁻¹.
- **Por quê:** as meias-vidas no sangue vão de 2,2 min (adrenalina) a cerca de 24 h
  (serotonina, substituto), um fator de 650 (spec, achado 1). Uma taxa única para
  todos não é fisiológica.
- **Fontes:**

| Hormônio | Meia-vida | k (min⁻¹) | Etiqueta | Fonte |
|---|---|---|---|---|
| Cortisol | 108 min | 0,00642 | M | Bergendahl 1996 [6] |
| Melatonina | 39,4 min | 0,01759 | M | Andersen 2016 [8] |
| Adenosina | não usa: Processo S (D-9.4) | 0,00064 (sem efeito) | A | Daan 1984 [12] |
| Grelina | 11 min | 0,06301 | M | Akamizu 2004 [15] |
| Glicose | 60 min efetivo | 0,01155 | A | Taylor 1996 [16] |
| Insulina | 5 min | 0,13863 | A | Duckworth 1998 [63] |
| Leptina | 24,9 min | 0,02784 | M | Klein 1996 [17] |
| Vasopressina | 24,1 min | 0,02876 | M | Baumann 1976 [22] |
| Adrenalina | 2,2 min | 0,31507 | M | Hilsted 1989 [66] |
| Noradrenalina | 2,5 min | 0,27726 | A | Johnson 1977 [32] |
| Dopamina | 2 min | 0,34657 | A, P | spec, seção 2 |
| Testosterona | 60 min efetivo | 0,01155 | A | Axelsson 2005 [39] |
| Estradiol | 20 min | 0,03466 | A | spec, seção 6.8 |
| Progesterona | 12 min | 0,05776 | A | spec, seção 6.8 |
| Ocitocina | 10,3 min | 0,06730 | M | Dawood 1980 [45] |
| Prolactina | 37 min | 0,01873 | M | Molitch 1987 [43] |
| Serotonina | 24 h efetivo | 0,00048 | A, P | Lambert 2002 [53] |
| Beta-endorfina | 37 min | 0,01873 | M | Foley 1979 [27] |

- **Código:** `kDecay` em [Hormones.h](../include/Hormones.h).
- **Mudaria se:** uma meia-vida marcada **A** for confirmada em artigo. A insulina
  é o elo mais fraco (spec, seção 11.3).

### D-3.4 Euler explícito com passo fixo de 60 s

- **Decisão:** a atualização é `H[n+1] = H[n] + E[n] + (base − H[n]) · k · h`, com
  `h` em minutos. O passo é fixo em 60 s (`calibratedStepSeconds`).
- **Por quê:** Euler explícito só é estável com `k · h < 1`. O hormônio mais rápido
  (dopamina, k = 0,347) limita o passo a cerca de 173 s. Com 5 min, adrenalina,
  noradrenalina e dopamina oscilam e divergem (spec, achado 3). Com 1 min, o pior
  `k · h` é 0,35. As forças da spec foram calibradas para esse passo (spec,
  seção 3, passo 5).
- **Descartado:** passo configurável por indivíduo. O passo foi fixado porque
  todas as forças e os testes assumem 60 s; mudar o passo mudaria a amplitude de
  estímulos curtos (até +11% de erro com pico de 2 min, spec, seção 3).
- **Proteção extra:** `k · h` é limitado a 1 em `hormonalUpdate`, para que passos
  grandes cheguem à base sem passar dela.
- **Código:** `hormonalUpdate`, `maxStableStepSeconds`, `isStableStep` em
  [Hormones.h](../include/Hormones.h).
- **Teste:** [test_hormones.cpp](../tests/test_hormones.cpp).
- **Mudaria se:** precisar de passo maior por desempenho. Nesse caso, trocar
  Euler por solução exata do decaimento (`base + (H − base)·e^(−k·h)`), que é
  estável para qualquer passo.

### D-3.5 A base é a referência: o nível acompanha quando ela muda

- **Decisão:** quando a base de um hormônio muda (ritmo diário, gordura), o nível
  é multiplicado por `nova base / base antiga`. Um hormônio 20% acima da base
  continua 20% acima da nova base.
- **Por quê:** sem isso, uma mudança de base apareceria como um "estímulo" falso,
  e o nível levaria várias meias-vidas para alcançar a base nova. A proporção é o
  que o organismo mantém: a resposta a um estímulo é relativa ao nível de fundo.
- **Etiqueta:** **A**.
- **Código:** fim de `Human::updateEnviron` em [Human.cpp](../src/Human.cpp).
- **Teste:** testes de base em [test_environmental.cpp](../tests/test_environmental.cpp).

---

## 4. Estímulos

### D-4.1 Estímulo único: meia senoide

- **Decisão:** um estímulo é uma meia senoide `E(n) = a · sin(n·h / b) · h · H0`,
  para `0 ≤ n·h ≤ π·b`, com `b = 2 · pico / π`. A meia senoide entra numa fila e
  é somada passo a passo.
- **Por quê:** a spec (seções 3 e 5.0) define o estímulo assim. A multiplicação
  por `h` torna o efeito independente do passo (spec, achado 2): sem ela, reduzir
  o passo pela metade reduzia o efeito pela metade.
- **Ganho:** `a = força · (k + 1/(2b))`. É uma aproximação: o erro do pico chega a
  cerca de 20% em alguns casos (pendência P-12).
- **Latência:** zeros no início da fila.
- **Código:** `applyStimulus` em [Hormones.h](../include/Hormones.h).
- **Teste:** [test_hormones.cpp](../tests/test_hormones.cpp).
- **Mudaria se:** o erro de 20% importar. A spec dá o ganho exato
  `G(k, b) = max ΔH(t)/a` (seção 3, passo 4).

### D-4.2 Condições que duram: platô

- **Decisão:** uma condição que dura (frio, desidratação, ameaça, doença, jejum)
  mantém um platô. A cada passo é somado `shift · k · h`, que repõe exatamente o
  que o hormônio perderia ao voltar para a base.
- **Por quê:** a spec (seção 6.0) propunha reemitir uma meia senoide a cada
  período T, para que as sobreposições formassem um platô. O platô direto é mais
  simples e exato: o nível fica em `base + shift` sem ondulação, e para assim que
  a condição acaba.
- **Descartado:** reemitir meias senoides a cada T (ondulava e dependia de T por
  fator).
- **Código:** `applyPersistentStimulus` em [Hormones.h](../include/Hormones.h).
  Cada efeito chama com duração de um passo, então o platô dura enquanto a condição
  for verdadeira.

### D-4.3 Conversão de porcentagem: `levelUnits`

- **Decisão:** `levelUnits(percent, H0)` converte uma porcentagem em unidades de
  nível, limitada a ±100%.
- **Por quê:** concentra num só lugar a conversão e o limite, que eram repetidos.
- **Código:** [Utils.h](../include/Utils.h). `hours()` também está lá.

---

## 5. Ritmos diários e luz

### D-5.1 Ritmos como base variável, não como estímulos

- **Decisão:** os ritmos de 24 h mudam a base `H0(t)` em vez de entrar na fila.
  A base é recalculada a cada passo, por um cosseno com pico no horário medido.
- **Por quê:** a spec (achado 4 e seção 7) recomenda: ritmos não são pulsos, e
  modelá-los como meias senoides gastaria uma fila longa por indivíduo por dia.
- **Código:** `Human::circadian` e `updateEnviron` em [Human.cpp](../src/Human.cpp);
  constantes em [BodyActivity.h](../include/BodyActivity.h).

| Hormônio | Pico | Amplitude (% de H0) | Etiqueta | Fonte e conta |
|---|---|---|---|---|
| Cortisol | 08:32 | 19 | M | Debono 2009 [1]: pico 15,5 µg/dL, nadir < 2, então ±77% em torno da média; 77 / 400 = 19 |
| Melatonina | 03:00 | 90 (só à noite) | A | Horário e amplitude assumidos; abaixo de 100 para sobrar espaço a outros estímulos. Modelo de referência: St Hilaire 2007 [11] |
| Testosterona | 08:00 | 11 | M | Brambilla 2009 [40]: 20 a 25% menor às 16:00 que às 08:00 em homens de 30 a 40 anos; metade de ~22% |
| Grelina | 01:00 | 20 | M (horário), A (amplitude) | Cummings 2001 [13]: zênite à 01:00, nadir às 09:00 |
| Prolactina | 03:00 | 25 (só à noite) | M (direção), A | Sassin 1972 [42]: mais alta durante o sono; +100 / 400 = 25 |

- **Simplificação conhecida:** um cosseno põe o mínimo 12 h depois do pico. O
  cortisol medido tem mínimo à 00:18, não às 20:32; a grelina, às 09:00, não às
  13:00.
- **Só à noite:** melatonina e prolactina usam só a metade positiva do cosseno
  (`nightOnly`), porque ficam em H0 durante o dia.
- **Mudaria se:** o formato do dia importar. Trocar o cosseno por uma curva com
  mínimo no horário certo (soma de dois harmônicos, ou tabela por hora).

### D-5.2 Supressão da melatonina pela luz: sigmoide em log-lux

- **Decisão:** `supressão = 1 / (1 + (ED50 / lux)^n)`, com ED50 = 50 lux e
  n = 1,5. A elevação noturna da melatonina é multiplicada por `1 − supressão`.
- **Por quê:** a resposta é logística no logaritmo da iluminância, não linear
  (spec, seção 6.3).
- **Fontes:** Zeitzer 2000 [9]: ED50 de cerca de 100 lux, quase toda a resposta
  entre 30 e 300 lux (**M**). Phillips 2019 [10]: ED50 de 24,6 lux, faixa
  individual de 6 a 350 lux (**M**). O valor 50 é o compromisso recomendado pela
  spec (**A**).
- **Descartado:** escolher um dos dois estudos. Eles discordam por um fator 4 e a
  questão está aberta na literatura.
- **Consequência:** luz de fogueira (poucos lux) quase não suprime a melatonina, o
  que corrige a tabela do README (spec, seção 9.3).
- **Código:** `suppressionED50`, `suppressionExponent`.

---

## 6. Temperatura

### D-6.1 Tabela por temperatura do ar, interpolada

- **Decisão:** uma tabela de oito linhas, de −20 °C a 40 °C, dá o platô de
  noradrenalina, dopamina, adrenalina, cortisol e prolactina para uma pessoa em
  repouso com pouca roupa. Entre duas linhas, interpolação linear; fora da tabela,
  a linha mais próxima.
- **Por quê:** a spec dá só dois pontos de frio, ambos em água. Água a 14 °C
  esfria muito mais rápido que ar a 14 °C, então os valores de água superestimam o
  efeito do ar. A tabela usa estudos em ar, convertidos com o FS de cada hormônio.
- **Descartado:** os valores em água da spec (+226% a 10 °C, +530% a 14 °C) como
  valores de ar. Foram mantidos só como razão dopamina/noradrenalina.
- **Código:** `temperatureEffects` em [BodyActivity.h](../include/BodyActivity.h),
  `applyTemperatureEffect` em [Human.cpp](../src/Human.cpp).

| °C | Nora | Dopa | Adre | Cort | Prol | Origem |
|---|---|---|---|---|---|---|
| −20 | 100 | 100 | 0 | 7,75 | −12 | Nora +700% com o núcleo 1,3 °C mais frio (Frank 1997 [34]), limitado a 100. Cortisol e prolactina repetem a linha de 0 °C (**A**) |
| 0 | 57,7 | 54,4 | 0 | 7,75 | −12 | Costa 2010: ar a 0 °C até o núcleo chegar a 35,9 °C, nora +346% (346/600), cortisol +31% (31/400) (**M**) |
| 5 | 42,7 | 40,3 | 0 | 1,375 | −12 | Reed 1989 (Aviat Space Environ Med): 30 min a 5 °C, nora 2,01 → 7,15 nmol/L = +256% (**M**). Cortisol entre as vizinhas (**A**) |
| 10 | 16,7 | 15,7 | 0 | −5 | −12 | Leppäluoto 1988: 2 h a 10 °C, nora +40%, cortisol −20%, prolactina −48%. Korhonen 2001: 1 h a 10 °C, nora 2,2 a 2,5 vezes. Usado +100% (**M**) |
| 22 | 0 | 0 | 0 | 0 | 0 | Temperatura crítica inferior de 22 a 23 °C (Brychta 2024): abaixo dela o corpo produz calor (**M**) |
| 28 | 0 | 0 | 0 | 0 | 0 | Termoneutro. Acima, o corpo perde calor suando (D-7.4) (**A**) |
| 35 | 0 | 0 | 1 | −2 | 4 | Ainda compensado: fração pequena da linha de 40 °C (**A**) |
| 40 | 0 | 0 | 3,5 | −5 | 12,5 | Hipertermia leve. Ver abaixo |

**Regras aplicadas em toda a tabela:**

- **Dopamina:** só foi medida em água fria, onde subiu 250/530 do que a
  noradrenalina subiu (Šrámek 2000 [33]). Essa razão é mantida em todas as
  temperaturas e dividida pelo FS da dopamina (300). Exemplo a 0 °C:
  346 × 250/530 = 163; 163/300 = 54,4. **M, P**.
- **Adrenalina no frio:** zero. Não muda no frio na maioria dos estudos: Šrámek
  2000 [33], Frank 1997 [34], Leppäluoto 1988, Korhonen 2001 (**M**). Corrige a
  tabela do README (spec, seção 9.4). Exceção: Reed 1989 viu +47% a 5 °C em 30
  min; não usado por ser isolado.
- **Cortisol no frio:** cai com frio moderado (Leppäluoto 1988, Šrámek 2000 [33])
  e só sobe quando o núcleo esfria (Costa 2010).

**Linha de 40 °C:**

- **Prolactina** é o hormônio do calor: +82% após 20 min de calor que subiu o
  núcleo 0,3 a 0,4 °C (Vähä-Eskeli 1991); dobrou numa sauna a 80 °C
  (Kukkonen-Harjula 1989). Assumido +50% a 40 °C no ar: 50/400 = 12,5 (**D, A**).
- **Cortisol** cai com calor moderado (Kukkonen-Harjula 1989), como no frio
  moderado, e só sobe quando o núcleo sobe 1 a 3 °C (Matsumoto 2001, revisão).
  Usado −20%: −20/400 = −5 (**M** direção, **A** valor).
- **Adrenalina:** +116% a 48 °C em 30 min (Reed 1989: 161 → 348 pmol/L).
  Interpolado para 40 °C: cerca de +70%, 70/2000 = 3,5 (**D**).
- **Noradrenalina:** os estudos discordam. +24% em 30 min a 48 °C (Reed 1989);
  queda de cerca de 30% após 3 h a 41 a 47 °C (McKenna 2024). Mantido 0 (**A**).

- **Teste:** bloco de temperatura em [test_environmental.cpp](../tests/test_environmental.cpp).
- **Mudaria se:** houver habituação (P-6), roupa ou abrigo, ou temperatura do
  núcleo como variável. Com núcleo modelado, a linha de −20 °C pode seguir Frank
  1997 [34] diretamente (+400% a −0,7 °C, +700% a −1,3 °C).

---

## 7. Água do corpo

### D-7.1 Água em L/kg, sem osmolalidade

- **Decisão:** o estado de hidratação é a água corporal por kg de massa
  (`getWaterPerKg`). O normal é 0,6 L/kg: 42 L em 70 kg.
- **Por quê:** o usuário questionou se a osmolalidade era o melhor parâmetro. Como
  os solutos não mudam no modelo, a osmolalidade só segue a água, e manter as duas
  seria redundante. A água em L/kg é o que as ações mudam diretamente (beber,
  suar).
- **Fontes:** água corporal de cerca de 60% da massa em homens e 50% em mulheres
  (**M**, valor de livro-texto). Cheuvront 2013 e 2014 revisam a fisiologia da
  desidratação e a diferença entre perda de água pura e perda de volume. Fixado em 0,6 enquanto não houver sexos.
- **Descartado:** osmolalidade como variável de estado (removida); faixas de
  osmolalidade como categorias.
- **Código:** `normalWaterPerKg`, `BodyVars::bodyWaterL`, `bodyKg`.

### D-7.2 Leis de sede e vasopressina convertidas para L/kg

- **Decisão:** as duas leis medidas de Thompson 1986 [21] foram resolvidas para
  L/kg:

```
vasopressina (pmol/L) = 0,4 · (osmolalidade − 285)      r = 0,96   M
sede (cm, escala visual) = 0,3 · (osmolalidade − 281)   r = 0,92   M
```

- **Conta (D):** osmolalidade = 283 · água normal / água atual. A massa é
  `resto + água`, com o resto fixo (28 kg). Então `w = W / (28 + W)`, com
  `W = 42 · 283 / osmolalidade`:
  - 285 mOsm/kg → W = 41,705 L → **0,5983 L/kg** (limiar da vasopressina);
  - 281 mOsm/kg → **0,6017 L/kg** (limiar da sede);
  - inclinação perto de 0,6: 0,000848 L/kg por mOsm/kg, então a sede é
    0,3 / 0,000848 = **353,75 cm por L/kg**.
- **Por quê:** mantém as leis medidas sem precisar da osmolalidade. O limiar da
  sede (281) é próximo ao da vasopressina (285): a sede não é um alarme tardio,
  cresce continuamente (spec, seção 6.5). Por isso `getThirsty` é contínua, não
  um gatilho.
- **Limite:** é uma reta em torno de 0,6 L/kg. A curva real se dobra; em
  desidratação profunda a leitura fica até cerca de 7% baixa.
- **Mudança:** o limiar da sede foi depois fixado no normal (0,6 L/kg); ver D-7.8.
  A inclinação medida continua.
- **Valor normal de 283:** escolhido entre os dois limiares (**A**). Para
  comparação, o nível de decisão para desidratação é 301 ± 5 mOsm/kg (Cheuvront
  2010).
- **Código:** `vasopressinThreshold`, `thirstThreshold`, `thirstSlope`;
  `getThirsty`.

### D-7.3 Resposta da vasopressina à desidratação

- **Decisão:** abaixo do limiar, a vasopressina sobe em platô até +20% de H0,
  alcançado 0,005 L/kg abaixo do limiar.
- **Fontes:** +120% medido (spec, seção 6.5, de [21]); 120/600 = 20 (**D**). A
  faixa de 0,005 L/kg (cerca de 6 mOsm/kg) é **A**.
- **Código:** `dehydrationPercent`, `dehydrationRange`, `applyHydrationEffect`.

### D-7.4 Perdas de água por atividade e calor

- **Decisão:** perda por hora: Repouso 0,05 L, Normal 0,12 L, Exercício 0,6 L,
  Exercício intenso 1,2 L. O suor do calor soma até 1,5 L/h, crescendo
  linearmente de 28 °C a 40 °C.
- **Por quê:** Repouso e Normal dão cerca de 1,2 e 2,9 L por dia, compatíveis com
  a ingestão adequada de 3,7 L/dia para homens, que inclui a água dos alimentos
  (Sawka 2005 [56]). A renovação diária varia com tamanho, atividade, clima e
  altitude (Yamada 2022 [55]).
- **Etiqueta:** **A** (valores por atividade e suor).
- **Código:** `waterLossPerHour`, `sweatOnset`, `sweatFull`, `maxSweatPerHour`.
- **Mudaria se:** usar as equações de predição de Yamada 2022 [55].

### D-7.5 Rins: removem o excesso, até 1 L/h

- **Decisão:** a água acima do normal sai pela urina, até 1 L/h. Beber mais rápido
  que isso hiper-hidrata.
- **Por quê:** sem rins, beber deixaria o indivíduo hiper-hidratado para sempre.
- **Detalhe:** o normal é recalculado a partir da massa que não é água, para que a
  massa siga a água.
- **Etiqueta:** **A**.
- **Código:** `maxUrinePerHour`, `applyHydrationEffect`.

### D-7.6 Beber: 200 mL e reflexo imediato

- **Decisão:** cada `Drink` adiciona 0,2 L de água e 0,2 kg de massa, e aplica uma
  queda de vasopressina de até 45% (força 0,075) com latência de 3 min e pico em 9 min.
  A força é multiplicada pela desidratação **antes** do gole: 0 em 0,6 L/kg ou mais
  (limiar da sede, o normal, D-7.8), 1 em 0,5933 L/kg ou menos (limiar da vasopressina
  menos a faixa de desidratação, onde o platô de desidratação é cheio), linear entre
  os dois. Hidratado não há reflexo (antes, com o limiar em 0,6017, valia cerca de 0,2).
- **Por quê:** a vasopressina cai em minutos após beber, muito antes da
  osmolalidade mudar (30 a 60 min). Sem esse reflexo, o indivíduo continuaria
  bebendo por cerca de 30 min depois de hidratado (spec, seção 5.4).
- **Por que escalar:** o reflexo foi medido em pessoas desidratadas por 24 h. Com a
  força fixa, um indivíduo hidratado que bebia ficava com a vasopressina perto de 70%
  de H0, abaixo da base: para a IA, beber muito parecia "menos sede que o normal"
  (visto na simulação de [necessidades.pdf](necessidades.pdf)).
- **Fontes:** Geelen 1984 [20]: 3,3 → 2,4 pg/mL em 3 min e 1,8 em 9 min (**M**);
  −45 / 600 = 0,075. A escala linear entre os dois limiares é **A**; os limiares vêm
  de Thompson 1986 [21] (D-7.2) e de D-7.3.
- **Descartado:** constante nova para a faixa do reflexo (os dois limiares já
  existentes bastam); função nova (pedido: fazer tudo em `activeActionStimulus`).
- **Código:** `case ActiveAction::Drink` em [Actions.cpp](../src/Actions.cpp).
- **Teste:** reflexo cheio desidratado, metade no meio da faixa, nenhum a partir de
  0,6 L/kg
  ([test_actions.cpp](../tests/test_actions.cpp)).

### D-7.7 Limite de desempenho

- **Referência:** perda acima de 2% da massa por falta de água prejudica o
  desempenho (ACSM 2007 [57]). Usado no início da perda de vida (D-9.6) e no
  impulso 1 da sede (D-12.8).

### D-7.8 Sede zero no normal

- **Decisão:** `thirstThreshold = normalWaterPerKg` (0,6 L/kg, 283 mOsm/kg), em vez
  dos 281 mOsm/kg medidos (0,6017 L/kg). A inclinação medida (0,3 cm por mOsm/kg)
  continua.
- **Por quê:** com 281, o indivíduo hidratado já sentia 0,6 cm de sede, e os rins,
  que trazem a água de volta a 0,6 (D-7.5), o mantinham ali. Quem bebe "enquanto tem
  sede" nunca parava: na simulação, um gole a cada poucos minutos, para sempre
  ([HUMAN_OVERVIEW.pdf](HUMAN_OVERVIEW.pdf), 3.3; P-54). Pedido do usuário.
- **Consequências:** hidratado, `getThirsty()` = 0; beber hidratado não dispara o
  reflexo da vasopressina (D-7.6); a escala do impulso da sede é 2,83 cm (D-12.8).
- **Etiqueta:** **M** na inclinação, **A** no limiar.
- **Teste:** "Thirst starts at the normal water", "Hydrated: thirst 0"
  ([test_environmental.cpp](../tests/test_environmental.cpp)).

---

## 8. Energia e fome

### D-8.1 Duas reservas: glicogênio e gordura

- **Decisão:** a energia fica em duas reservas no `BodyVars`: glicogênio
  (`glycogenKcal`, rápida, dura cerca de um dia) e gordura (`fatKg`, lenta, dura
  semanas).
- **Por quê:** é o modelo de dois compartimentos de Flatt 1987: o glicogênio é
  pequeno e controlado de perto, a gordura é grande e absorve o desequilíbrio. A
  fome segue o glicogênio, não o balanço total.
- **Fontes:** Flatt 1987, Flatt 1996 (**M**, modelo fisiológico); Cahill 2006 para
  as fases do jejum.
- **Descartado:** uma reserva única (perderia a diferença entre "fome hoje" e
  "magreza ao longo de semanas"); proteína como terceira reserva (adiada para o
  modelo de morte por inanição, spec [64]).
- **Código:** `BodyVars` em [Human.h](../include/Human.h).

### D-8.2 Gasto: MET × massa

- **Decisão:** gasto por hora = MET da atividade × massa (kg), pois 1 MET é cerca
  de 1 kcal/kg/h. MET: Repouso 1,0; Normal 1,5; Exercício 5,0; Exercício intenso
  10,0.
- **Fontes:** Compêndio de Atividades Físicas (Ainsworth 2011; Herrmann 2024):
  dormir 0,95; sentado quieto 1,3; caminhar a 6,4 km/h 5,0; correr a 9,7 km/h 9,8
  (**M**). Qual atividade representa cada nível é **A**.
- **Dia padrão:** 8 h Repouso + 14 h Normal + 2 h Exercício = 39 MET-h, cerca de
  **2730 kcal** a 70 kg. Coletores Hadza têm gasto total parecido com o de
  ocidentais (Pontzer 2012).
- **Código:** `metByActivity`, `applyHungryEffect`.
- **Efeito colateral conhecido:** como o gasto usa `bodyKg`, desidratação reduz o
  gasto (P-10).

### D-8.3 Glicogênio máximo: 2000 kcal

- **Decisão:** 500 g × 4 kcal/g = 2000 kcal.
- **Fontes:** Acheson 1988: o glicogênio absorve cerca de 500 g antes que o
  carboidrato extra vire gordura (lipogênese de novo); capacidade de cerca de 15
  g/kg após depleção (**M**). Taylor 1996 [16]: o fígado guarda cerca de 19% do
  carboidrato de uma refeição.
- **Código:** `glycogenMaxKcal`.

### D-8.4 Gordura normal: 9,45 kg

- **Decisão:** 13,5% de 70 kg.
- **Fontes:** homens coletores têm 9 a 18% de gordura (Pontzer 2018) (**M**); 13,5%
  é o meio da faixa.
- **Código:** `normalFatKg`.

### D-8.5 Energia da gordura: 7700 kcal/kg

- **Decisão:** regra de 3500 kcal por libra.
- **Fontes:** Hall 2008: é uma regra prática que superestima a perda em pessoas
  magras (**M**, regra prática).
- **Mudaria se:** a perda de peso importar no longo prazo. O modelo de Hall
  (energia por kg depende da gordura inicial) é o substituto.
- **Código:** `fatKcalPerKg`.

### D-8.6 Quem paga o gasto: `carbShare` × fração de glicogênio

- **Decisão:** o glicogênio paga `carbShare × (glicogênio / máximo)` do gasto; a
  gordura paga o resto. `carbShare` = 0,5.
- **Por quê:** o corpo queima, em média, a mesma mistura que come (Flatt 1995),
  então a fração de carboidrato da dieta também divide o gasto. Conforme o
  glicogênio acaba, ele paga menos, como medido: num jejum de 68 h, o glicogênio
  deu 36%, depois 18%, depois 4% da glicose (Rothman 1991) (**M**).
- **Consequência:** o glicogênio cai como `exp(−t / τ)`, com
  τ = 2000 / (1,5 × 70 × 0,5) = **38,1 h** no nível Normal. Isso funciona como
  relógio do jejum (D-8.8).
- **Etiqueta:** a metade é **A** para dieta mista.
- **Código:** `carbShare`, `applyHungryEffect`.

### D-8.7 Refeição fixa de 900 kcal

- **Decisão:** cada `Eat` é uma refeição de 900 kcal. O carboidrato
  (900 × 0,5 = 450 kcal) vai para o glicogênio até encher; o resto, incluindo o
  que não coube, vai para a gordura.
- **Por quê:** 900 kcal é um terço do dia padrão, a maior carga de Callahan 2004
  [14] (33% do gasto diário, grelina −39%; ver D-8.13).
  Três refeições pagam o dia. Carboidrato que não cabe vira gordura (Acheson 1988).
- **Etiqueta:** **M/D**.
- **Código:** `mealKcal`, `case ActiveAction::Eat`.
- **Mudaria se:** houver alimentos como itens com tamanhos diferentes. O ganho de
  saciedade já escala com o tamanho (D-8.13); falta só o tamanho variar.

### D-8.8 Jejum: leptina cai, cortisol sobe

- **Decisão:** abaixo de metade do glicogênio (cerca de 26 h sem comer), a leptina
  e o cortisol mantêm platôs que crescem linearmente com a falta de glicogênio:

| Constante | Valor | Significado |
|---|---|---|
| `fastingOnset` | 0,5 | início: 38,1 × ln 2 = 26 h |
| `leptinFastingFull` | 0,151 | exp(−72/38,1): resposta completa em 72 h |
| `cortisolFastingFull` | 0,043 | exp(−120/38,1): resposta completa em 5 dias |
| `leptinFastingPercent` | −20,6 | platô da leptina |
| `cortisolFastingPercent` | +20 | platô do cortisol |

- **Fontes:**
  - Leptina −70% em 72 h de jejum em homens magros (Chan 2003 [19]): **M** na
    direção, **A** no valor. −70/300 = −23,3% de H0 no total.
  - Cortisol: 5 dias de jejum aumentaram 1,8 vez a produção em 24 h (Bergendahl
    1996 [6]) (**M**). +80/400 = +20.
- **Por que −20,6 e não −23,3:** em 72 h o indivíduo perde 0,76 kg de gordura
  (8%), o que já baixa a base da leptina em 2,7% de H0 (D-8.9). O platô de jejum é
  o restante. Na simulação, o total em 72 h dá −23,1.
- **Por que o glicogênio como relógio:** o modelo não guarda "horas desde a última
  refeição". O glicogênio restante já conta isso, e volta sozinho quando o
  indivíduo come.
- **Código:** `applyHungryEffect`.
- **Teste:** jejum contra controle alimentado em
  [test_environmental.cpp](../tests/test_environmental.cpp): leptina dentro de 1%
  em 24 h, −23,3 ± 5% em 72 h, cortisol +20 ± 10% em 120 h.

### D-8.9 Base da leptina segue a gordura

- **Decisão:** a base da leptina é proporcional à gordura:
  `(gordura / normal − 1) × 100 / 300`. 10% menos gordura dá 3,33% de H0 a menos.
- **Fontes:** leptina 31,3 ng/mL em obesos e 7,5 em pessoas de peso normal,
  r = 0,85 com % de gordura, n = 275 (Considine 1996 [18]) (**M** na relação;
  **A** na proporcionalidade).
- **Descartado:** pulso de leptina ao comer. A leptina não responde a refeições;
  segue a gordura (spec, seção 5.3).
- **Código:** fim de `updateEnviron`; `leptinFullScale`.

### D-8.10 Grelina não sobe com o jejum (correção)

- **Decisão:** o jejum **não** aumenta a grelina no modelo.
- **Por quê:** numa conversa anterior foi sugerido que a grelina deveria subir com
  o tempo desde a última refeição. A literatura contradiz:
  - Chan 2004: 3 dias de jejum não aumentaram a grelina de 24 h, mas aboliram o
    padrão ligado às refeições;
  - Avram 2005: grelina média igual após 2 dias de jejum;
  - Koutkia 2005: grelina média caiu cerca de 18% após 4 dias de jejum;
  - Natalucci 2005: em 24 h de jejum, a grelina ainda subia e descia nos horários
    de refeição de costume, com queda geral (contradiz Chan 2004 quanto ao padrão);
  - Müller 2002: o jejum induz um ritmo diário da grelina, não uma subida contínua.
- **Conclusão:** a subida antes das refeições segue o horário de costume, não o
  estômago vazio. Cummings 2001 [13] viu a grelina quase dobrar antes de cada
  refeição num horário fixo.
- **Teste:** a diferença de grelina entre jejum e controle é zero (nenhum dos dois
  come; o controle só tem o glicogênio reposto).
- **Pendência:** pulso antecipatório 60 min antes do horário de refeição aprendido
  (P-2). A volta da saciedade (D-8.13) já faz a grelina subir depois de cada
  refeição.

### D-8.11 `getHungry`: estômago e glicogênio, de 0 a 1,5

- **Decisão atual (D-12.8):** `getHungry() = 0,5 / (1 + (Q / 2)²) + (1 − glicogênio /
  máximo)`. O estômago vazio vale 0,5; o glicogênio soma 0,5 pela metade e 1 vazio.
  Então 1 = estômago vazio com metade do glicogênio, onde o jejum começa a tirar
  vida. A versão abaixo, de 0 a 2, foi substituída por essa calibração.
- **Versão anterior (substituía a de 0 a 100):**
  `getHungry() = 1 / (1 + (Q / 2)²) + falta`, com
  `falta = clamp((0,5 − glicogênio / máximo) / 0,5, 0, 1)`.
- **Por quê:** a versão antiga só subia com o glicogênio, e o indivíduo levava cerca
  de 29 h para sentir fome ([necessidades.pdf](necessidades.pdf)). Agora a fome é o
  estado padrão, que a refeição silencia por algumas horas (primeira parcela, ligada
  a `Q`, D-8.13), e o jejum longo a dobra (segunda parcela: a ingestão segue o
  glicogênio, Flatt 1987).
- **Valores:** 1 com estômago vazio e glicogênio cheio; perto de 0 logo após comer;
  0,5 quando `Q` = 2; perto de 2 em jejum de dias.
- **Etiqueta:** **D** (largura 2, ajustada a Callahan 2004); **A** (forma da curva e
  soma das parcelas).
- **Nome da função interna:** `applyHungryEffect`, não `applyHungry`, para seguir o
  padrão `apply*Effect` das outras.

### D-8.12 Gordura ainda não entra em `bodyKg`

- **Decisão:** perder gordura não muda a massa por enquanto.
- **Por quê:** pedido do usuário. Há um efeito colateral a resolver antes: o normal
  de água é calculado a partir da massa que não é água, então 1 kg de gordura a
  menos baixaria o normal em 1,5 L.
- **Código:** TODO em `BodyVars` ([Human.h](../include/Human.h)).
- **Pendência:** P-3.

### D-8.13 Saciedade `Q`

- **Decisão:** cada `Eat` soma a saciedade `Q` (em % da base medida da grelina), que
  some com o tempo e silencia a fome:
  - ganho = `14,6 + 75,2 × (kcal / 2730)`; abaixo de 7,5% do dia, cai em linha reta
    até 0; `Q` não passa de 100;
  - `Q ← Q · exp(−t / 108 min)`, em `applyHungryEffect`;
  - fome volta pela metade quando `Q` cai a 2 (D-8.11).
- **Por quê:** Callahan 2004 (n = 10) deu cargas de 7,5%, 16% e 33% do gasto diário:
  a grelina caiu a 80,2%, 72,7% e 60,8% da base, e o pedido da refeição seguinte
  veio após 247, 286 e 321 min.
  - Mínimos quadrados nos três pontos dão exatamente `14,60 + 75,21 × fração`.
  - 108 min e o limiar 2 reproduzem os intervalos: `108 × ln(Q₀ / 2)` = 250, 280 e
    322 min.
  - Uma refeição de 900 kcal dá `Q` = 39,4: grelina a 61% da base medida.
- **Cuidado:** no próprio Callahan, a regressão de Cox não ligou o perfil da grelina
  ao pedido da refeição. Por isso `Q` é a saciedade em geral (estômago, insulina e
  grelina juntos), e não prova de que a grelina sozinha decide comer.
- **Fontes:** Callahan 2004 [14] (**M** nos pontos); **D** no ajuste; **A** na reta
  abaixo de 7,5% e no teto de 100.
- **Código:** `satiety` em `BodyVars`; `satietyBase`, `satietyPerDay`,
  `smallMealShare`, `satietyFadeMinutes`, `satietyHungerHalf`, `satietyMax`,
  `standardDayKcal` em [BodyActivity.h](../include/BodyActivity.h).
- **Teste:** satiety em [test_actions.cpp](../tests/test_actions.cpp) (ganho, soma,
  teto) e em [test_environmental.cpp](../tests/test_environmental.cpp) (some com
  108 min, próxima refeição em cerca de 322 min, fome 0,5 em `Q` = 2).

### D-8.14 Grelina pela base, sem meia senoide

- **Decisão:** a refeição não enfileira mais o estímulo de grelina (força 0,26). A
  base da grelina passa a ser `circadiana − Q × 100 / 150`, em `updateEnviron`.
- **Por quê:**
  - **Contar uma vez só:** com `Q` e a meia senoide juntas, a refeição baixaria a
    grelina duas vezes.
  - **Base, não platô:** um platô passaria pelo `kDecay` da grelina (τ de cerca de
    16 min) e atrasaria a queda; o vale ficaria perto de 72, e não 61% da base
    medida. Pela base, o nível acompanha na hora (D-3.5).
  - **FS 150:** a proposta original escrevia `grelina = 100 − Q`, direto no nível.
    Isso quebraria a convenção D-3.2: uma queda medida de 39% vale 26% de `H0`. Por
    isso `Q` fica em % medido e a base cai `Q / 1,5`.
- **Limitação:** a queda é imediata; o vale medido vem em até 1 h (P-28).
- **Código:** `shift(Hormone::Ghrelin, ...)` em `updateEnviron`
  ([Human.cpp](../src/Human.cpp)); `ghrelinFullScale`.
- **Teste:** "Ghrelin baseline follows satiety" em
  [test_environmental.cpp](../tests/test_environmental.cpp); "Meal: no ghrelin
  half-sine" em [test_actions.cpp](../tests/test_actions.cpp).

### Resultados verificados

| Cenário | Resultado |
|---|---|
| Três refeições por dia, nível padrão | 2730 kcal gastas, 2700 comidas; glicogênio estável perto de 1700 |
| Jejum, glicogênio em 72 h | 302 kcal |
| Jejum, leptina (diferença do controle) | −0,7 em 24 h; −23,1 em 72 h |
| Jejum, cortisol em 120 h | +21,3 |
| Jejum, grelina | diferença 0 |
| Duração da gordura em jejum | 44,5 / 29,7 / 8,9 / 4,5 dias (Repouso / Normal / Exercício / Intenso) |
| Conservação de energia | exata |

---

## 9. Ameaça, doença, despertar, sono e saúde

### D-9.1 Ameaça

- **Decisão:** enquanto `threat` for verdadeiro, platôs de adrenalina +25,
  noradrenalina +76 e cortisol +30.
- **Fontes:** adrenalina +500% (500/2000 = 25) e noradrenalina +455% (455/600 = 76)
  em esforço máximo (Galbo 1975 [23]); cortisol +150% no teste de estresse social
  (Kirschbaum 1993 [28]).
- **Observação:** 150/400 daria 37,5. O código usa 30 (pendência P-13).
- **Código:** `threatAdrenaline`, `threatNoradrenaline`, `threatCortisol`.

### D-9.2 Doença

- **Decisão:** platô de cortisol +20 e noradrenalina +10, escalado pela gravidade
  (0 a 100).
- **Fontes:** endotoxina em 28 voluntários aumentou cortisol e noradrenalina
  (Engler 2016 [36]). Cortisol +80/400 = 20; noradrenalina +60/600 = 10. **M** na
  direção, **A** no valor.
- **Falta:** adenosina deveria subir (sonolência), mas a spec não dá valor.

### D-9.3 Despertar: ação passiva

- **Decisão:** ao acordar, um pulso de cortisol de força 0,10 com pico em 38 min.
- **Por quê:** a resposta ao despertar é uma reação à transição sono-vigília,
  distinta da subida circadiana (Wilhelm 2007 [5]). Sobe nos primeiros 30 a 45 min
  (Stalder 2016 [4]). Não é decisão; por isso é ação passiva (D-10.1).
- **Etiqueta:** **M** na direção e no tempo; **A** no valor.
- **Cuidado:** a resposta é sensível ao horário exato da coleta [4].
- **Disparo:** o fim do sono chama `WakeUp` sozinho, em `updateBody`, quando a
  sonolência chega a 0 (D-9.5) ou no limite de 16 h (spec 5.10 e 7.1: "emitir
  automaticamente ao acordar"). Chamar à mão só para um despertar que não venha de
  `Sleep`.
- **Código:** `PassiveAction::WakeUp` em [Actions.cpp](../src/Actions.cpp);
  `wakePercent`, `wakePeak`.

### D-9.4 Pressão de sono: Processo S na adenosina

- **Decisão:** a adenosina segue o Processo S. `S` vai de 0 a 1 e aparece como
  `H0 × (1 + S × FS/100)`, com FS 100: de 100 a 200. A cada passo:
  - acordado: `S ← 1 − (1 − S) · exp(−h / 18,2 h)`;
  - dormindo: `S ← S · exp(−h / 4,2 h)`.
- **Como:** `applySleepEffect`, chamada em `updateEnviron`, lê `S` do próprio nível,
  calcula o próximo valor e põe na fila (por `applyPersistentStimulus`) o estímulo
  exato para chegar nele. O estímulo paga também a volta à base que `updateHormones`
  faria com o `kDecay`, então o nível cai exatamente no Processo S. Dormir é o campo
  `sleep` de `BodyVars`: a ação `Sleep` liga, e `updateBody` desliga quando a
  sonolência zera (D-9.5), chamando `WakeUp` (D-9.3).
- **Por quê:** a spec (seção 6.1) diz que a adenosina é o único sinal que não pode
  usar meia senoide. Sem isso, nada crescia com o tempo acordado: na simulação de
  [necessidades.pdf](necessidades.pdf), quem não dormia ficava com a adenosina em 100,
  igual a quem dormia, e a IA não tinha como sentir sono.
- **Por que ler `S` do nível:** dispensa um campo a mais em `BodyVars`, e qualquer
  outro estímulo de adenosina (por exemplo, doença, P-20) passa a somar pressão de
  sono.
- **Fontes:** Daan, Beersma e Borbély 1984 [12] (**M** no modelo). 18,2 h e 4,2 h
  são a parametrização usual; a spec pede conferir na tabela do artigo (**A** nos
  valores).
- **Descartado:** meia senoide no `Sleep` (contra a spec); platô com o `kDecay` da
  adenosina (τ de 26 h, atrasaria tudo); base móvel da adenosina com `S` guardado
  à parte (exigia um campo a mais).
- **Valores:** 16 h acordado: 158; 18,2 h: 163; deitar às 22h30 com 160 e acordar
  sozinho às 06h27 (7,95 h): 109; dias sem dormir: perto de 200. Começa descansado
  (`S` = 0), mesmo ao meio-dia.
- **Código:** `applySleepEffect` em [Human.cpp](../src/Human.cpp);
  `sleepPressureRiseHours`, `sleepPressureFallHours`, `adenosineFullScale` em
  [BodyActivity.h](../include/BodyActivity.h).
- **Teste:** bloco "Pressão de sono" em
  [test_environmental.cpp](../tests/test_environmental.cpp): sobe a cada passo
  acordado, bate com a fórmula em 16 h e a cada passo de sono, acorda sozinho
  quando a sonolência zera, dispara o cortisol do despertar, tende a 1 sem passar do
  máximo.

### D-9.5 Sonolência e fim do sono: limiares circadianos

- **Decisão:** `getSleepy()` compara `S` com dois limiares que seguem o relógio:
  - `inferior = 0,17 + 0,10 · cos(2π (hora − 16) / 24)`;
  - `superior = inferior + 0,50`;
  - `sonolência = (S − inferior) / 0,50`: 1 no limiar superior (adormecer), 0 no
    inferior (acordar).

  O sono termina em `updateBody` quando a sonolência chega a 0. `Sleep` agora tem
  só um limite de segurança de 16 h (`maxSleepHours`).
- **Por quê:** é o modelo de dois processos de Daan 1984: o sono começa quando `S`
  sobe ao limiar superior e termina quando cai ao inferior, e os dois limiares
  variam com o relógio circadiano. Sem o relógio, o indivíduo cochilaria ao
  meio-dia (era a P-8). A largura de 0,50 é a diferença entre os limiares (0,67 −
  0,17).
- **Fontes:** Daan, Beersma e Borbély 1984 [12] (**M** no modelo: o resumo descreve
  os limiares superior e inferior modulados pelo relógio, sem dar números).
  0,17, 0,67 e 0,10 são os valores usuais atribuídos a Daan 1984; **não foi possível
  confirmá-los no texto**: em Skeldon 2014, que os tabela, a tabela e as equações são
  imagens (**A** nos valores). O pico às 16h é suposto (**A**). Skeldon 2014 mostra
  que um modelo de neurônios que se inibem (Phillips e Robinson 2007) é
  matematicamente próximo deste.
- **Descartado:**
  - **Duração fixa de 8 h:** não dependia de quanto o indivíduo estava cansado.
  - **Neurônios vigília/sono** (Phillips 2007): mais fiel, mas com muitos
    parâmetros.
  - **Inércia no sono** (`sono + 1` enquanto dorme, da proposta): desnecessária,
    porque o sono bloqueia o instinto até acabar.
- **Valores:** meio-dia descansado: −0,44; 22h30 após 14 h acordado: 0,88; 04h após
  16 h: 1,03. Quem deita às 04h com `S` = 0,585 acorda às 09h31 (5,5 h), porque o
  limiar inferior sobe de manhã.
- **Código:** `getSleepy` e `updateBody` em [Human.cpp](../src/Human.cpp);
  `sleepLowerThreshold`, `sleepThresholdGap`, `sleepThresholdAmplitude`,
  `sleepThresholdPeakHour`, `maxSleepHours` em
  [BodyActivity.h](../include/BodyActivity.h).
- **Teste:** bloco "Pressão de sono" em
  [test_environmental.cpp](../tests/test_environmental.cpp): fórmula, acordar quando
  a sonolência cruza 0, minuto exato do despertar, descansado acorda no primeiro
  passo.
- **Mudaria se:** o relógio vier da melatonina (P-22), para acompanhar a luz.

### D-9.6 Saúde: `healthMonitor`

- **Decisão:** `BodyVars::health` vai de 100 (saudável) a 0 (morto) e começa em 100.
  `healthMonitor`, chamada por `updateBody` a cada passo (depois de corpo e
  hormônios atualizados), concentra tudo o que pode matar e tira a vida que cada
  causa custa. Cada causa tira um pouco por segundo, em proporção à sua força:

```
perda por passo = (0,0098 × max(0; 0,592 − L/kg)
                + 4,3e-5 × clamp((0,5 − glicogênio / máximo) / 0,5; 0; 1)) × passo (s)
```

- **Desidratação:** começa em 0,592 L/kg, a perda de 2% da massa (1,4 L em 70 kg), onde
  o desempenho começa a cair (ACSM 2007 [57], D-7.7). Assim, a noite sem beber
  (cerca de 0,4 L) e a sede leve não custam vida.
  - **Descartado:** o limiar da sede (era 0,6017; hoje 0,6, D-7.8). Quem bebe
    normalmente passa um pouco abaixo dele várias vezes por dia: perderia cerca de
    0,8 por dia e morreria em uns 4 meses.
  - **Calibração (A):** sem água, em atividade `Normal` a 22 °C, a vida chega a 0 em
    96 h (4 dias), com 16,5% da massa perdida (0,521 L/kg). A sobrevivência sem água
    costuma ser posta entre 3 e 5 dias; não há medida humana controlada. Como a
    perda cresce com a desidratação, a vida cai cada vez mais rápido.
- **Fome:** proporcional à falta de glicogênio abaixo da metade (a segunda parte da
  versão anterior de `getHungry`, D-8.11). Quem come normalmente nunca perde vida; quem jejua começa
  depois de cerca de 26 h.
  - **Descartado:** `getHungry` inteiro (o estômago vazio entre refeições tiraria
    vida todo dia) e a gordura perdida.
  - **Calibração (D/A):** sem comida, em `Normal`, bebendo à vontade, a vida chega a
    0 em 29,7 dias, quando a gordura acaba (3,7 por dia com o glicogênio vazio). A
    sobrevivência no jejum depende da reserva de gordura (Leiter 1982 [64]).
- **As constantes foram medidas no próprio modelo:** a integral de cada medida até o
  tempo de morte escolhido; a constante é 100 dividido por essa integral.
- **Ainda não:** nada acontece em 0 (P-30), a vida não se recupera (P-31), e sono,
  frio, calor, ameaça e doença ainda não custam vida (P-26).
- **Código:** `healthMonitor` em [Human.cpp](../src/Human.cpp); `maxHealth`,
  `dehydrationHealthOnset`, `dehydrationHealthPerSecond`, `starvationHealthPerSecond`
  em [BodyActivity.h](../include/BodyActivity.h).
- **Teste:** bloco "Health" em [test_environmental.cpp](../tests/test_environmental.cpp):
  começa em 100, hidratado e alimentado não perde, perda exata de um passo nas duas
  causas, proporcional à desidratação, nada acima de 0,592 nem com metade do
  glicogênio, morte em cerca de 96 h sem água e de 30 dias sem comida, não passa de 0,
  nunca volta.

---

## 10. Ações

### D-10.1 Ações ativas e passivas

- **Decisão:** duas funções. `activeActionStimulus` trata o que o indivíduo decide
  (12 ações; hoje 5, D-10.2a). `passiveActionStimulus` trata o que o corpo faz sozinho (hoje só
  `WakeUp`).
- **Por quê:** a spec (seção 5.10) tirou `WakeUp` das ações porque não é decisão.
  Separar as funções deixa claro o que entra no cromossomo (só ativas) e evita
  genes para algo que o indivíduo não escolhe.
- **Código:** [Actions.h](../include/Actions.h), [Actions.cpp](../src/Actions.cpp).

### D-10.2 Conjunto de 12 ações (hoje só 5 ativas: D-10.2a)

- **Decisão:** Sleep, Rest, Eat, Drink, ForageFood, FetchWater, Travel, Fight,
  Flee, Affiliate, Shelter, Tend. 12 × 18 = 216 genes (eram 396).
- **Por quê:** a spec (seção 5.10) agrupou ações com o mesmo bloco de estímulos e
  removeu as sem curva hormonal medida para quem age:

| Removida | Motivo |
|---|---|
| WakeUp | Não é decisão: virou ação passiva |
| StayAwake | É não escolher Sleep |
| EatTasty | Propriedade do alimento, não do ato |
| Exercise | Já coberto por coletar, buscar água, viajar, fugir e lutar |
| Touch, Talk, Laugh, Praise | Um só bloco afiliativo: Affiliate |
| Confront, Attack, Compete | Um só bloco: Fight |
| Reject, Isolate, FollowRoutine | Sem curva hormonal publicada para quem age |
| Court, Mate, Breastfeed | Reprodução: fase 2 |

### D-10.2a Redução temporária a 5 ações

- **Decisão:** por enquanto, só `Sleep` (0), `Rest` (1), `Eat` (2), `Drink` (3) e
  `Shelter` (4) estão ativas; `ActiveAction::Count` = 5. ForageFood, FetchWater,
  Travel, Fight, Flee, Affiliate e Tend estão **comentadas** em
  [Actions.h](../include/Actions.h) (enum e `activeActionMap`) e em
  [Actions.cpp](../src/Actions.cpp) (os `case` de `activeActionStimulus`), com
  seus valores e durações preservados para voltar.
- **Por quê:** o usuário quer testar primeiro só as ações ligadas às necessidades.
  `Shelter` ficou porque o frio e o calor do instinto a pressionam (D-12.3); ela
  mudou do id 10 para o 4.
- **Consequências:** o cromossomo passa a ter 6 + 5 × 18 = 96 genes, e a mutação,
  probabilidade 1/96 (os dois se ajustam sozinhos pelo `Count`). `resolveFight`
  continua existindo, mas nada a chama. Os testes das ações comentadas também
  estão comentados em [test_actions.cpp](../tests/test_actions.cpp); nos testes do
  instinto, a "atividade comum" passou de `Affiliate` para `Rest` (e `Eat` no teste
  do cansaço). A linha de `Flee` em [main.cpp](../src/main.cpp) está comentada.
- **Efeito na escala K = 25 (D-12.3):** K foi calibrado com 12 ações. Com 5, a melhor
  ação fica menos à frente de uma ação qualquer (Monte Carlo com os pesos iniciais:
  P50 15,9, P75 28,8, P90 40,5, P99 60,6, contra 24,6, 36,8, 47,8 e 66,9 com 12). Uma
  necessidade normal passa a vencer em cerca de 2/3 dos indivíduos, em vez de metade.
  K não foi mudado; rever junto com P-29 quando as ações voltarem.
- **Para voltar:** descomentar as linhas, devolver os ids originais (Shelter = 10),
  `Count` = 12, e descomentar os testes. As tabelas de D-10.3 e D-10.4 continuam
  descrevendo todas as 12.

### D-10.3 Estímulos de cada ação

Força = variação medida / FS. Pico e latência em minutos.

| Ação | Hormônio | Dir | Força | Pico | Lat. | Conta | Etiqueta | Fonte |
|---|---|---|---|---|---|---|---|---|
| Sleep | Testosterona | ↑ | 0,65 | 480 | 0 | +65/100 | M/D | Axelsson 2005 [39] |
| Sleep | Cortisol | ↓ | 0,075 | 120 | 0 | −30/400 | A/M | Weitzman 1983 [2] |
| Sleep | Prolactina | ↑ | 0,25 | 180 | 0 | +100/400 | A/M | Sassin 1972 [42] |
| Eat | Grelina | ↓ | pela base (`Q`) | — | — | −39/150 | M/D | Callahan 2004 [14]; D-8.13, D-8.14 |
| Eat | Glicose | ↑ | 0,40 | 45 | 10 | +40/100 | A/M | Taylor 1996 [16] |
| Eat | Insulina | ↑ | 0,75 | 45 | 10 | +300/400 | A | Hampton 1996 [65] |
| Drink | Vasopressina | ↓ | 0,075 × desidratação | 9 | 3 | −45/600 | M (A na escala) | Geelen 1984 [20] |
| Esforço moderado | Noradrenalina | ↑ | 0,25 | 30 | 2 | +150/600 | D | Galbo 1975 [23] |
| Esforço moderado | Adrenalina | ↑ | 0,05 | 30 | 2 | +100/2000 | D | Galbo 1975 [23], Zouhal 2008 [24] |
| Esforço moderado | Cortisol | ↑ | 0,05 | 35 | 10 | +20/400 | M/D | Hill 2008 [25] |
| Esforço moderado | Glicose | ↓ | 0,10 | 40 | 15 | −10/100 | A | Galbo 1975 [23] |
| Esforço moderado | Vasopressina | ↑ | 0,05 | 40 | 20 | +30/600 | D | spec, seção 6.5 |
| Fight, Flee | Adrenalina | ↑ | 0,25 | 5 | 0 | +500/2000 | D | Galbo 1975 [23], Zouhal 2008 [24] |
| Fight, Flee | Noradrenalina | ↑ | 0,76 | 5 | 0 | +455/600 | M/D | Galbo 1975 [23] |
| Fight, Flee | Cortisol | ↑ | 0,375 | 20 | 0 | +150/400 | M | Kirschbaum 1993 [28] |
| Fight, Flee | Beta-endorfina | ↑ | 0,81 | 10 | 0 | +405/500 | M | Goldfarb 1990 [26] |
| Fight, Flee | Testosterona | ↑ | 0,15 | 15 | 0 | +15/100 | M (fraca) | Kraemer 2001 [30] |
| Affiliate | Ocitocina | ↑ | 0,0625 | 5 | 0 | +50/800 | A | Light 2005 [46], McCullough 2013 [49] |
| Affiliate | Beta-endorfina | ↑ | 0,20 | 15 | 0 | +100/500 | M, P | Manninen 2017 [48] |
| Affiliate | Cortisol | ↓ | 0,05 | 20 | 0 | −20/400 | M (direção) | Heinrichs 2003 [47] |
| resolveFight | Testosterona | ± | 0,05 | 15 | 0 | ±5/100 | M (fraca) | Geniole 2017 [31] |

"Esforço moderado" é ForageFood, FetchWater e Travel (40 a 60% do VO₂máx).

**Escolhas específicas:**

- **Rest sem estímulo:** é a ação nula. Sem ela, a Utility AI seria forçada a gastar
  energia a cada decisão (spec, seção 5.2).
- **Sem beta-endorfina no esforço moderado:** não sobe abaixo de 70% do VO₂máx
  (Goldfarb 1990 [26]).
- **Sem leptina ao comer:** D-8.9.
- **Shelter e Tend sem estímulo:** não há curva hormonal para quem cuida. Shelter
  deve agir no ambiente (frio, calor, luz) e Tend na saúde de outro (Sugiyama 2004
  [60], Hill 2007 [59], Holt-Lunstad 2010 [58]).
- **Ocitocina com valor assumido:** o estudo de abraços é correlacional e os
  ensaios de ocitocina no sangue não são confiáveis [46][49].
- **Endorfina da risada é central (PET), não plasmática** [48].
- **Vencer/perder: só ±5%.** O efeito médio é pequeno e heterogêneo
  (D = 0,20; 0,08 em laboratório; −0,04 em mulheres) [31].
- **Adenosina no sono:** não é meia senoide; cai pelo Processo S (D-9.4).

### D-10.4 Duração das ações, em segundos

- **Decisão:** cada ação ocupa o indivíduo por um tempo fixo em segundos
  (`setActionDuration`). Enquanto dura, `takeAction` e `takeCustomAction` não fazem
  nada. O passo só desconta o tempo; uma ação mais curta que um passo termina no
  primeiro.
- **Por quê:** sem duração, o indivíduo decidiria a cada passo e poderia alternar
  entre comer e fugir a cada minuto. Em segundos, nenhuma duração depende do passo.
- **Etiqueta:** todas **A**. A spec mede hormônios, não quanto tempo cada ato leva.

| Ação | Duração | Razão |
|---|---|---|
| Sleep | até a sonolência zerar; limite de 16 h | D-9.5 |
| Rest | 5 min | Ação nula: precisa deixar o indivíduo livre para reagir logo |
| Eat | 20 min | Uma refeição mista à mesa |
| Drink | 15 s | 200 mL descem em segundos; o reflexo da vasopressina é mais lento |
| ForageFood | 2 h | Coleta |
| FetchWater | 25 min | Ida e volta à fonte |
| Travel | 90 min | Deslocamento |
| Fight | 120 s | Esforço quase máximo não se sustenta |
| Flee | 60 s | Corrida mais curta que a luta |
| Affiliate | 20 min | Em torno do pico de endorfina |
| Shelter | 20 min | Construir ou entrar no abrigo |
| Tend | 15 min | Cuidar de alguém ferido ou doente |

- **Os hormônios duram mais que a ação:** comer leva 20 min, mas a curva de
  insulina dura 90.
- **Código:** `actionRemainingSeconds`, `setActionDuration`, `isActionActive`,
  `updateBody`.
- **Teste:** tabela de durações em [test_actions.cpp](../tests/test_actions.cpp);
  bloqueio em [test_utility_ai.cpp](../tests/test_utility_ai.cpp).

### D-10.5 Andar: `moveStimulus(human, direction)`, fora das ações ativas

- **Decisão:** andar é uma função própria em [Actions.cpp](../src/Actions.cpp), com um
  `Direction` (`Left`, `Right`, `Top`, `Down`) e um `switch` na direção. **Não** é uma
  `ActiveAction`: a Utility AI não escolhe andar e andar não tem genes. Cada chamada
  é um passo (`calibratedStepSeconds`, 60 s) de caminhada.
- **Por quê:** no futuro, a ação escolhida é que guia o indivíduo (Drink → andar até
  a água ou procurar uma; P-50). Andar é o meio, não a decisão.
- **Posição:** cada `case` do `switch` só tem um TODO. Quando houver mapa, é ali que
  `x` e `y` mudam (`Left` x − 1, `Right` x + 1, `Top` y − 1, `Down` y + 1, com y
  crescendo para baixo, como na tela) (P-40).
- **Hormônios (caminhada leve, escolha do usuário):** a spec só mede deslocamento no
  bloco 5.5 (40 a 60% do VO₂máx). Caminhar devagar fica abaixo disso, então:

| Hormônio | No 5.5 | Ao andar | Por quê |
|---|---|---|---|
| Noradrenalina | +150/600 (0,25) | **+75/600, platô de 12,5** | Metade: cresce com a intensidade (Galbo 1975 [23]) |
| Adrenalina | +100/2000 (0,05) | **+50/2000, platô de 2,5** | Idem |
| Cortisol | +20/400 | 0 | Esforço baixo não mexe no cortisol (+5,7 ± 11% a 40%, Hill 2008 [25]) |
| Glicose | −10/100 | 0 | A queda foi medida em trabalho moderado prolongado |
| Vasopressina | +30/600 | 0 | No 5.5 ela segue o suor; `applyHydrationEffect` já responde à água perdida |

- **Platô, e não meia senoide:** as catecolaminas sobem e caem em minutos. Cada
  chamada segura o platô por um passo (`applyPersistentStimulus`, como a ameaça,
  D-9.1). Andar N passos segura N passos; andar 60 passos não empilha 60 curvas de
  30 min. Ao parar, voltam à base em poucos minutos.
- **Atividade:** `Activity::Normal` (1,5 MET), então andar não gasta mais que ficar em
  pé e **não cansa**. Caminhar de verdade custa 2,5 a 5 MET (Compendium); falta um
  nível entre Normal e Exercise (P-51).
- **Não ocupa o indivíduo:** não chama `setActionDuration`; a ação que guia a
  caminhada é que vai ocupar.
- **Etiqueta:** D/A (direção medida, metade suposta).
- **Teste:** bloco "Andar" em [test_actions.cpp](../tests/test_actions.cpp): direção
  inválida ignorada, as 4 direções iguais, platô de 12,5 e 2,5, sem cortisol, sem
  empilhar, volta à base ao parar, não ocupa.

---

## 11. Fluxo de atualização e API

### D-11.1 Fluxo de um passo

```
instinctBehavior()      decide (ignorado se há ação em curso): nota da Utility AI
                        + pressão dos impulsos; takeCustomAction(vencedora)
  activeActionStimulus  enfileira estímulos, define atividade, duração, água,
                        energia, saciedade
updateBody()
  updateEnviron()       avança o relógio; aplica temperatura, água, fome (energia,
                        cansaço, saciedade), sono, ameaça, doença; recalcula a base
  updateHormones(step)  aplica base + fila
  healthMonitor()       tira a vida da desidratação e da fome
  desconta actionRemainingSeconds; se dorme e a sonolência zerou (ou chegou ao
  limite), encerra a ação e acorda (WakeUp)
```

- **Por quê:** a ordem garante que os efeitos de água e fome leiam o corpo depois
  de atualizado, e que a base nova já valha no mesmo passo.
- **Código:** [Human.cpp](../src/Human.cpp).

### D-11.2 Setters só guardam o valor

- **Decisão:** `setTimeOfDay`, `setLight`, `setTemperature`, `setThreat`,
  `setIllness` e `setActivity` só guardam. A base é recalculada em
  `updateEnviron`.
- **Por quê:** antes os setters chamavam `updateBaseline()`, que foi incorporada a
  `updateEnviron`. Recalcular só num lugar evita aplicar o efeito duas vezes no
  mesmo passo.
- **Teste:** os testes de base chamam `updateEnviron()` depois dos setters.

### D-11.3 Estruturas de estado

- **Decisão:** `EnvironVars` guarda o mundo em volta (hora, luz, temperatura; ainda
  sem posição, D-10.5);
  `BodyVars` guarda o corpo (água, massa, glicogênio, gordura, atividade, ameaça,
  doença, se está dormindo, saciedade `satiety`, cansaço `tiredness`, vida `health`, perdas do
  último passo).
- **Por quê:** separar o que vem de fora do que o indivíduo carrega de um passo
  para o outro.

### D-11.4 Nomes

- `ActiveAction` (era `Action`); `activeActionMap` (era `actionMap`);
  `activeActionStimulus` (era `actionStimulus`).
- `Bimap::byId` e `Bimap::byLabel` (eram `byLeft` e `byRight`): dizem o que se
  busca.
- `BodyActivity` (era o namespace `Environmental`) e
  [BodyActivity.h](../include/BodyActivity.h) (era `Environmental.h`): quase todas as
  constantes são do corpo (água, energia, sono, saciedade, vida), não do ambiente.
  O enum `Activity` e o teste `test_environmental` mantiveram o nome.
- `updateHormones` e `updateEnviron` são públicas para os testes.
- `instinctBehavior` (camelCase, como os outros métodos), `PrimitiveAction` com
  `Sleep`, `Eat`, `Drink`, `Rest`, `ShelterCold`, `ShelterHeat`, e
  `getSleepy` (como `getHungry` e `getThirsty`). Código e comentários novos em
  inglês, a pedido do usuário.

---

## 12. Decisão (instinto e Utility AI) e algoritmo genético

### D-12.1 Utility AI: soma ponderada

- **Decisão:** a pontuação de cada ação é `Σ peso[1 + ação][hormônio] × nível / 200`
  (a linha 0 é do instinto, D-12.3). A maior vence.
- **Por quê:** é a forma mais simples de Utility AI, e os pesos formam diretamente
  o cromossomo do algoritmo genético. Interpretar os pesos aprendidos é um dos
  objetivos do trabalho.
- **Limitação:** em repouso todos os níveis valem 0,5, então a decisão depende só
  da soma dos pesos (D-12.5, P-21).
- **Código:** `Human::takeAction`.
- **Teste:** [test_utility_ai.cpp](../tests/test_utility_ai.cpp).

### D-12.2 Algoritmo genético

Descrito em detalhe em [GENETIC_ALGORITHM.md](GENETIC_ALGORITHM.md). Resumo:

| Parâmetro | Valor | Razão |
|---|---|---|
| População | 100 | Requisito do trabalho |
| Elitismo | 2 | Preserva os melhores sem reduzir a diversidade |
| Seleção | Torneio de 3 | Pressão moderada, sem precisar escalar a aptidão |
| Cruzamento | Média aritmética de cada gene | Genes são reais |
| Genes | 6 ganhos do instinto + 12 × 18 pesos da Utility AI = 222 (hoje 6 + 5 × 18 = 96, D-10.2a) | D-12.4 |
| Mutação | Probabilidade 1/`geneCount` por gene (1/96 hoje), ruído normal com desvio `sigma` | Cerca de um gene mutado por filho |
| Avaliação | 300 s simulados | Contrato atual (ver P-11) |
| Semente | 42 | Execução reproduzível |

- **Fontes:** operadores padrão de algoritmos evolutivos com genes reais (Eiben e
  Smith 2015, livro-texto).
- **`sigma`:** 0,5 no exemplo, sem calibração.

### D-12.3 Instinto como pressão sobre a Utility AI (`instinctBehavior`)

- **Decisão:** o instinto não escolhe a ação. Ele soma uma pressão à nota da Utility
  AI da ação ligada a cada impulso, recalculada a cada decisão, e vence a maior nota
  (empate: menor id):

```
nota(ação) = Σ peso[1 + ação][hormônio] × nível / 200  +  pressão(ação)
pressão    = K × ganho × max(impulso, 0)²,   K = 25,   ganho limitado a [0,5; 1,5]
```

| `PrimitiveAction` | Impulso | Pressiona |
|---|---|---|
| `Sleep` | `getSleepy()` (D-9.5) | `Sleep` |
| `Eat` | `getHungry()` (D-8.11) | `Eat` |
| `Drink` | `getThirsty() / 2,83 cm` (D-12.8) | `Drink` |
| `Rest` | cansaço (D-12.6) | `Rest` |
| `ShelterCold` | frio (D-12.7) | `Shelter` |
| `ShelterHeat` | calor (D-12.7) | `Shelter` |

- **Histórico:** a primeira versão (proposta "B. Hipotálamo") fazia o instinto
  escolher sozinho: cada impulso vezes um peso, vencia o maior, e um sétimo peso
  (`Active`) passava a escolha à Utility AI. O usuário trocou pela pressão, para o
  indivíduo ter liberdade de fazer outra coisa e ir sendo cada vez mais pressionado.
  Assim, o limiar de cada impulso e o `Active` deixaram de ser necessários.
- **Impulso 1 = início do dano** (D-12.8; antes era "necessidade normal do dia", o
  que deixava a sede e a fome com urgências diferentes). O fator 0,4 da proposta ("o
  sono abafa a fome", que não agia) saiu.
- **Ao quadrado:** numa simulação só do sono, com ações valendo de 0,4 a 1,0, a
  pressão linear tinha um teto (cerca de 1,86) e, com uma tarefa valendo 2, o
  indivíduo não dormiu em 6 dias; ao quadrado, cedeu entre 19 e 40 h acordado
  (simulação da proposta, não do código).
- **K = 25 (D):** com os pesos sorteados em [−12,8; 12,7], a nota da melhor das 12
  ações fica à frente de uma ação qualquer por 25 na mediana (Monte Carlo em
  repouso, 20 000 indivíduos: P75 37, P90 48, P99 67). O indivíduo mediano cede
  quando a necessidade começa a custar; o P90 cede em impulso 1,39, e o P99 em 1,63. Escolhido pelo
  usuário entre três opções (normalizar a nota ou limitar os pesos foram as outras).
  Se a evolução aumentar os pesos das ações, o instinto passa a pesar menos.
- **Ganhos:** sorteados em [0,5; 1,5] e limitados a essa faixa ao ler: criam
  personalidades sem permitir desligar um instinto. A mutação pode tirar o gene da
  faixa, mas o efeito fica no limite.
- **Sono:** continua bloqueando tudo até a sonolência zerar (D-9.5), então a inércia
  da proposta (+0,85 enquanto dorme) não é necessária. **Sem colapso:** quem tem uma
  ação valendo o bastante pode ficar acordado indefinidamente (escolha do usuário).
- **Sede:** era `/ 10 cm` (a escala visual inteira: 6% da massa, ~36 h sem beber,
  muito depois de a vida começar a cair). Hoje `/ 2,83 cm`, os 2% da massa (D-12.8).
- **Frio e calor:** dois impulsos com ganhos próprios que somam na mesma ação. Hoje
  `Shelter` não muda a temperatura, então a pressão não cai (P-23).
- **Não adotado (da proposta):** tirar da soma os hormônios que já formam o
  instinto (adenosina em `Sleep`), pressão da fome em `ForageFood` (P-25), perigo
  reduzindo as outras pressões.
- **Resultado** (indivíduo livre por 7 dias, ganhos 1, só `Affiliate` com nota, em
  [necessidades.pdf](necessidades.pdf)):
  - atividade valendo 9: deita com sonolência 0,6, cedo demais; o horário escorrega
    cerca de 2 h por dia, e come de 6 em 6 h, também de madrugada;
  - atividade valendo 25: dorme sempre perto de 00h30, mas come só 1 ou 2 vezes por
    dia, e a sede chega a 11 cm.

  A calibração da pressão contra o valor das outras ações decide o comportamento
  (P-29).
- **Fontes:** Keramati e Gutkin 2014 (escolher pela redução do desequilíbrio,
  descartado como mecanismo: exige prever o efeito de cada ação).
- **Código:** `instinctBehavior` em [Human.cpp](../src/Human.cpp); `PrimitiveAction`
  em [Actions.h](../include/Actions.h) (não em `Human.h`, porque `Chromosome.h`
  precisa de `PrimitiveAction::Count`); `instinctPressureScale`, `instinctGainMin`,
  `instinctGainMax` em [Chromosome.h](../include/Chromosome.h). `takeAction` continua
  sendo a Utility AI pura, sem pressão.
- **Teste:** bloco "Instinct" em [test_utility_ai.cpp](../tests/test_utility_ai.cpp):
  K exato (25 vence 24,9 e perde para 25,1), pressão ao quadrado (fome 2 vence),
  ganho multiplica e é limitado nos dois lados, cada impulso pressiona sua ação,
  frio e calor somam, impulso negativo não pressiona, ocupado ou dormindo não decide.

### D-12.4 Cromossomo: os ganhos do instinto vêm primeiro

- **Decisão:** linha 0 (`instinctRow`) com `PrimitiveAction::Count` (6) ganhos; linhas
  1 a 12 (`firstActionRow + ação`) com 18 pesos cada. `geneCount` = 222 (hoje 96, com
  5 ações: D-10.2a).
- **Por quê:** o usuário pediu que os pesos do instinto fossem os primeiros genes.
  Uma linha a mais mantém o resto da matriz igual. Cruzamento e mutação percorrem as
  linhas pelo tamanho de cada uma; a inicialização sorteia a linha 0 na faixa dos
  ganhos.
- **Código:** [Chromosome.h](../include/Chromosome.h),
  [GeneticAlgorithm.cpp](../src/GeneticAlgorithm.cpp), construtor e `takeAction` em
  [Human.cpp](../src/Human.cpp).
- **Teste:** tamanho e faixas em [test_utility_ai.cpp](../tests/test_utility_ai.cpp)
  e [test_genetic_algorithm.cpp](../tests/test_genetic_algorithm.cpp); o formato
  antigo é rejeitado.

### D-12.5 Entrada da Utility AI: adiada

- **Decisão:** a Utility AI continua lendo `nível / 200` dos 18 hormônios (hoje 5 × 18; 12 × 18 com todas as ações).
- **Por quê:** o usuário vai decidir depois ("Essa decisão é importante... Mantenha
  tudo como está"). As sugestões registradas: usar o desvio do nível em relação a
  100 fixo (não à base da hora, para não apagar a melatonina e o relógio), um peso
  constante por ação, e talvez fome e sonolência como entradas.
- **Pendência:** P-21.

### D-12.6 Cansaço físico

- **Decisão:** `tiredness`, de 0 a 1, vai na direção da parte de esforço da
  atividade, `(MET − 1,5) / (10 − 1,5)` (0 em `Rest` e `Normal`, 0,41 em `Exercise`, 1
  em `HighExercise`). Sobe com τ de 30 min e cai com τ de 20 min, em
  `applyHungryEffect` (a mesma função que gasta a energia do esforço).
- **Por quê:** o usuário pediu um impulso de cansaço que leve a `Rest`, separado do
  sono (`Sleep`). Não foi encontrada uma lei medida simples para o cansaço físico.
- **Etiqueta:** tudo **A** (P-24).
- **Teste:** "Tiredness" em [test_environmental.cpp](../tests/test_environmental.cpp).

### D-12.7 Frio e calor

- **Decisão:** frio = 0 a 22 °C e 1 a 0 °C; calor = 0 a 28 °C e 1 a 40 °C; em linha reta.
- **Por quê:** 22 °C é a temperatura crítica inferior, onde o corpo começa a produzir
  calor (Brychta 2024); a 0 °C o núcleo esfriou a 35,9 °C (Costa 2010). 28 °C e 40 °C
  são o começo e o máximo do suor (D-7.4). Assim os impulsos começam onde o corpo
  começa a responder (D-6.1).
- **Etiqueta:** **M** nas pontas, **A** na reta.
- **Código:** `coldOnset`, `coldFull`, `sweatOnset`, `sweatFull`.

### D-12.8 Calibração: impulso 1 = início do dano, para todos

- **Decisão (escolha do usuário entre "início do dano", "necessidade normal do dia"
  e "mesmo tempo de privação"):** cada impulso vale 0 sem necessidade e **1 onde
  adiar começa a custar**, com âncoras medidas. Assim, 1 é a mesma urgência em todos
  e um ganho de 1 tem o mesmo peso em todos.

| Impulso | 1 quando | Âncora | Mudou? |
|---|---|---|---|
| Sono | sonolência 1: limiar superior do Processo S, ~16–17 h acordado | Após 17–19 h sem dormir, o desempenho fica igual ou pior que com 0,05% de álcool no sangue (Williamson 2000 †) **M** | Não |
| Fome | estômago vazio e metade do glicogênio (~26 h sem comer) | Onde o jejum começa a tirar vida (D-9.6). 0,5 = estômago vazio com glicogênio cheio (hora de refeição); 1,5 = glicogênio vazio **A** | Sim: era 1 com o estômago vazio (~5 a 7 h depois de comer) |
| Sede | 2% da massa a menos (0,592 L/kg): 2,83 cm, ~11 h sem beber | Onde o desempenho cai (ACSM 2007 [57]) e a desidratação tira vida (D-9.6) **M** | Sim: era 10 cm (6% da massa, ~36 h) |
| Frio | 0 °C | Núcleo a 35,9 °C (Costa 2010), perto da hipotermia (35 °C) **M** | Não |
| Calor | 40 °C | Hipertermia leve (D-6) **M/A** | Não |
| Cansaço | esforço quase máximo sustentado | Sem medida **A** | Não (fora do pedido) |

- **Código:** `thirstScaleCm = thirstSlope × (thirstThreshold − dehydrationHealthOnset)`
  e `stomachHungerShare` = 0,5 em [BodyActivity.h](../include/BodyActivity.h);
  `getHungry` em [Human.cpp](../src/Human.cpp).
- **Consequência:** só pelo instinto (ganho 1, K = 25), o indivíduo mediano cede a
  cada necessidade quando ela começa a custar. Comer nos horários normais (impulso
  ~0,5 a 0,7) e beber antes dos 2% passam a depender da Utility AI ou de ganhos
  maiores.
- **Teste:** "Thirst drive 1 at 2% lost", "Hunger drive 1 where starvation starts"
  ([test_environmental.cpp](../tests/test_environmental.cpp)); escala da pressão com
  fome 1 ([test_utility_ai.cpp](../tests/test_utility_ai.cpp)).

---

## 13. Testes, pendências e problemas conhecidos

### D-13.1 Como os testes são verificados

- Após cada mudança: compilar, **conferir o código de saída da compilação**, e só
  então rodar o CTest. O CTest pode rodar binários antigos se a compilação falhar.
- Testes de mutação: alterar um valor (por exemplo, tirar o desconto da gordura na
  leptina) e confirmar que algum teste falha. Já foram cobertos: leptina sem
  desconto, cortisol de jejum zero, grelina com jejum, refeição só no glicogênio,
  leptina sem seguir a gordura, Eat com 21 s, guarda de `takeCustomAction`
  removida, Drink com 61 s, Processo S desligado, τ de 5 h dormindo, τ de 20 h
  acordado, não acordar, não disparar o despertar, não pagar o `kDecay`, reflexo de
  beber sem escala, saciedade sem sumir, grelina sem FS, fome sem glicogênio, fome
  linear em `Q`, acordar sem sonolência, sonolência sem relógio, `takeAction` com o
  índice antigo, um só τ no cansaço, saciedade sem teto, população sem a linha do
  instinto; na pressão: ganho sem limite, pressão linear, K = 20, impulso negativo
  ao quadrado, calor pressionando `Rest`, pressões que não somam, sede zerada,
  ganhos sorteados na faixa antiga (no construtor e no AG), instinto sem a nota da
  Utility AI; na vida: `healthMonitor` não chamado, zero da sede no limiar da sede,
  sem o termo da desidratação, sem o termo da fome, sem o piso em 0, sem multiplicar
  pelo passo, constantes trocadas, fome contada desde o glicogênio cheio. O `if (dehydration > 0.0)` do reflexo não é
  pego porque é equivalente: força 0 só enfileira zeros. O limite de 16 h do sono
  também não: `S` sempre chega ao limiar inferior em menos de cerca de 11 h, então
  trocar por 8 h não muda nada hoje.
- Testes de energia mantêm o indivíduo hidratado (`hydrate()`), senão a massa cai e
  o gasto cai junto (P-10). Testes de ritmo diário alimentam o indivíduo
  (`feed()`), senão o jejum soma cortisol.

### Pendências

| # | Pendência | Fonte ou motivo |
|---|---|---|
| P-1 | **Habituação ao frio:** a resposta da noradrenalina deveria cair após cerca de 5 dias | Leppäluoto 2001 [35] |
| P-2 | **Grelina antecipatória** no horário de refeição aprendido. O pulso de +78% não foi somado: a volta de `Q` já sobe a grelina de 61 para 100 (+64%), e não está claro se os 78% de Cummings partem do vale ou da base | Cummings 2001 [13], Natalucci 2005, spec 6.6 |
| P-3 | **Gordura no peso:** fazer `fatKg` entrar em `bodyKg` e o normal de água deixar de contar a gordura | D-8.12 |
| P-4 | **Atraso do pico do cortisol no jejum:** cerca de 2 h | Bergendahl 1996 [6] |
| P-5 | **Inanição:** quando a gordura acaba, o resto do gasto não é pago. A vida já chega a 0 nesse ponto (D-9.6), mas o corpo continua "funcionando" | Leiter 1982 [64] |
| P-6 | **Sobreposição da leptina:** o −20,6 foi calibrado para o nível Normal; com outra atividade, a perda de gordura em 72 h muda e o total desvia de −23,3 | D-8.8 |
| P-7 | **Interromper o sono** deveria cancelar os estímulos pendentes | spec 5.1 |
| P-8 | ~~Limiar circadiano do sono~~ **Resolvida:** limiares circadianos em `getSleepy` (D-9.5) | Daan 1984 [12], spec 6.1 |
| P-9 | ~~Velocidade da adenosina~~ **Resolvida:** o Processo S usa `exp(−h/τ)` direto e o `kDecay` da adenosina não age (D-9.4) | spec 6.1 |
| P-10 | **Desidratação reduz o gasto,** porque o gasto usa MET × `bodyKg` | D-8.2 |
| P-11 | **Episódio de 7 dias** em vez de 300 s: fome, sede e jejum não aparecem em 5 min | spec, achado 6 |
| P-12 | **Ganho exato do estímulo:** o ganho atual erra até cerca de 20% | spec 3 |
| P-13 | **Cortisol da ameaça:** 30 no código, 37,5 pela conta da spec | D-9.1 |
| P-14 | **Fila paramétrica:** a fila pré-expandida custa memória em estímulos longos | spec, achado 5 e seção 8 |
| P-15 | **Afiliação como multiplicador:** a spec prefere multiplicar o cortisol por cerca de 0,6 com companhia | spec 5.7 |
| P-16 | **Perda de sono** (grelina +28%, leptina −18%, fome +24%, testosterona −10%); e o contrário: a grelina ativa a orexina, que mantém acordado, e a leptina a inibe (camundongos), então fome forte poderia baixar a sonolência | Spiegel 2004 [37], Leproult 2011 [38], Yamanaka 2003 |
| P-17 | **Serotonina** acompanhando a exposição ao sol ao longo de dias | Lambert 2002 [53] |
| P-18 | **Ciclo menstrual** como curvas de base | Stricker 2006 [54] |
| P-19 | ~~Grelina proporcional ao tamanho da refeição~~ **Resolvida** pelo ganho de `Q` (D-8.13); falta só a refeição ter tamanhos diferentes | Callahan 2004 [14] |
| P-20 | **Adenosina na doença:** a doença deveria somar pressão de sono, mas a spec não dá valor | Engler 2016 [36], spec 6.7 |
| P-21 | **Entrada da Utility AI** (desvio de 100 fixo, peso constante, fome e sonolência como entradas) | D-12.5 |
| P-22 | **Relógio da melatonina:** o pico dos limiares está fixo às 16h | D-9.5 |
| P-23 | **Abrigo eficaz:** `Shelter` deveria mudar a temperatura; hoje a pressão do frio e do calor nunca cai | D-12.3 |
| P-24 | **Cansaço medido:** o cansaço físico é todo suposto | D-12.6 |
| P-25 | **Fome em `ForageFood`:** sem comida por perto, a fome deveria levar a buscar | proposta B |
| P-26 | **Custos reais:** fome e sede já custam vida (D-9.6). Falta o sono (senão a evolução aprende a ignorar o sono), frio e calor extremos, ameaça, ferimentos e doença | proposta B, D-9.6 |
| P-27 | **Acordar para comer:** hoje o sono bloqueia tudo | D-12.3 |
| P-28 | **Queda da grelina em até 1 h,** e não imediata | Cummings 2001 [13], D-8.14 |
| P-29 | **Calibrar a pressão** contra o valor das outras ações: com atividade valendo 9 o sono escorrega; com 25, come pouco e a sede chega a 11 cm. Antes da calibração D-12.8, com Rest valendo 9 e 5 ações, bebia só com 6 cm de sede e perdia 21 de vida em 5 dias. Depois dela (1 = início do dano): bebe com 1,7 cm (máximo 2,55 cm), come 2,2 vezes por dia (fome 0,6), vida 100 em 5 dias. Falta: o horário de dormir só fica estável com ganho do sono 0,5 (deita com sonolência 0,85); com 1,0 escorrega (deita às 20h15, 18h05, 16h02, 0h57...) | D-12.3, [HUMAN_OVERVIEW.pdf](HUMAN_OVERVIEW.pdf) |
| P-30 | **Morte:** o que acontece quando a vida chega a 0 (sair da simulação, contar para o fitness) | D-9.6 |
| P-31 | **Recuperação da vida:** hoje ela só cai; comer, beber, dormir e `Tend` deveriam devolver | D-9.6 |
| P-32 | **Chance de morte:** `randomDeath()` em `Probs.h` usa a vida fixa em 35; deve usar `health` | `Probs.h` |
| P-33 | **Ferimentos:** o sorteio de dano de `Probs.h` não é usado; lutar e fugir deveriam ferir | `Probs.h` |
| P-34 | **Doença:** contágio, piora e cura; hoje a gravidade é fixa | D-9.2 |
| P-35 | **Comida e água como itens:** `PickedItem` e `itemMap` existem, mas não são usados; comer e beber não dependem de ter o item | `Actions.h` |
| P-36 | **Laço de simulação:** ambiente, hormônios, decisão e ação repetidos ao longo do tempo, fora de testes e demonstrações | — |
| P-37 | **Avaliador real do AG:** criar 100 `Human` a partir dos cromossomos, simular o episódio e devolver a vida como fitness | D-12.2 |
| P-38 | **Escolher `sigma`** com experimentos; 0,5 é arbitrário | D-12.2 |
| P-39 | **Analisar os pesos e ganhos aprendidos,** um dos objetivos do trabalho | D-12.1 |
| P-40 | **Mapa e movimento:** `setPosition()` não faz nada, e os `case` de `moveStimulus` só têm um TODO; o `x`, `y` do indivíduo deve mudar ali | D-10.5 |
| P-41 | **Luz e temperatura** que acompanhem a hora e o lugar, em vez de valores fixos | D-5.1 |
| P-42 | **Interações entre indivíduos,** incluindo o efeito de *receber* uma ação (ser atacado, elogiado, rejeitado) | spec 5.7 |
| P-43 | **Memória** de eventos marcantes, influenciando a decisão | — |
| P-44 | **Decisão em dois níveis:** primeiro a classe de ação, depois a ação | — |
| P-45 | **Interface gráfica:** a SDL2 é exigida na compilação, mas não é usada | `CMakeLists.txt` |
| P-46 | **Reprodução** (estradiol e progesterona dependem dela; ver também P-18) | spec 5.10 |
| P-47 | **Passo único:** usar o passo guardado em `Human` também em `updateHormones` e `applyPersistentStimulus`, e permitir configurá-lo | D-3.4 |
| P-48 | **Dopamina de recompensa:** hoje só responde ao frio | spec 6.4 |
| P-49 | **README desatualizado:** ainda fala em redes neurais e em escala própria para cada hormônio; o link para `genetic-algorithm.md` quebrou com a troca de nome para `GENETIC_ALGORITHM.md` | README.md |
| P-50 | **Ações guiam o movimento:** a ação escolhida leva o indivíduo até onde ela acontece (Drink → andar até a água ou procurar uma; Eat → até a comida), chamando `moveStimulus` a cada passo do caminho | D-10.5 |
| P-51 | **Gasto de andar:** hoje andar é `Activity::Normal` (1,5 MET); caminhar custa 2,5 a 5 MET e deveria cansar um pouco | D-10.5 |
| P-52 | **"Não fazer nada":** com os pesos da Utility AI em zero, a fome residual (nunca exatamente 0) sempre vence: come 30 vezes por dia e a gordura dobra em 3 dias. Falta um limiar mínimo de pressão ou um valor-base para Rest | HUMAN_OVERVIEW 6.2 |
| P-53 | **Cochilos de 1 minuto:** Sleep pode vencer com sonolência perto de 0; ele acorda no passo seguinte e cada despertar soma o pico do cortisol. Pressionar Sleep só acima de um mínimo, ou exigir duração mínima | HUMAN_OVERVIEW 6.2 |
| P-54 | ~~Sede no normal~~ **Resolvida:** a sede agora zera no normal (D-7.8). Fica só o detalhe dos rins, que tiram qualquer excesso a 1 L/h: quem bebe sempre que passa de 0,6 L/kg toma 17 L/dia | D-7.8 |
| P-55 | **Reflexo da vasopressina por gole:** cada Drink de 200 mL dispara um reflexo inteiro; 18 goles seguidos levam a vasopressina a 8. Escalar pelo volume recente ou limitar | D-10.3, HUMAN_OVERVIEW 3.3 |
| P-56 | **Custo da temperatura:** o frio não aumenta o gasto de energia; o suor do calor é o mesmo dormindo (perde ~10 L numa noite a 38 °C) | D-6, HUMAN_OVERVIEW 4 |
| P-57 | **Glicose no jejum:** a base da glicose não cai com o glicogênio; só as refeições a mexem | D-8, HUMAN_OVERVIEW 5.1 |
| P-58 | **Sem limite de estômago:** a saciedade baixa a pressão de Eat (fome 0,01 e pressão 0,0025 vinte minutos depois de comer), mas nada impede outra refeição. Três refeições seguidas: saciedade 99, insulina e glicose em 200, 256 g de gordura em 8 h. Com pesos zero, come 33 vezes por dia. Sugestão: teto de estômago (Eat recusado ou reduzido com `Q` alto) ou custo de comer cheio | D-8.11, HUMAN_OVERVIEW 3.2.1 |

### Roteiro

A ordem segue as dependências: cada etapa precisa das anteriores. Os itens são as
pendências acima.

1. **Fechar o ciclo de decisão:** laço de simulação (P-36); entrada da Utility AI
   (P-21); calibrar a pressão dos impulsos (P-29); "não fazer nada" (P-52); cochilos
   de 1 minuto (P-53).
2. **Dar consequências às ações:** comida e água como itens (P-35); abrigo eficaz
   (P-23); fome em `ForageFood` (P-25); grelina antecipatória (P-2); acordar cedo e
   acordar para comer (P-7, P-27); relógio da melatonina (P-22); sono e fome se
   influenciando (P-16); doença (P-34, P-20); cansaço medido (P-24); gordura no peso
   (P-3).
3. **Vida e morte:** custos de cada causa (P-26); morte (P-30); recuperação (P-31);
   chance de morte (P-32); ferimentos (P-33); inanição (P-5); `Tend` cuidando de
   alguém (D-10.3).
4. **Ligar o algoritmo genético:** avaliador real (P-37); episódio de dias (P-11);
   `sigma` (P-38); análise dos pesos e ganhos (P-39).
5. **Mundo e sociedade:** mapa (P-40); ações guiando o movimento (P-50) e o gasto de
   andar (P-51); luz e temperatura do lugar (P-41); interações
   (P-42, P-15); memória (P-43); decisão em dois níveis (P-44); interface (P-45);
   reprodução e ciclo hormonal (P-46, P-18).
6. **Ajustes no que já existe:** passo único (P-47); serotonina (P-17); dopamina
   (P-48); adaptação ao frio (P-1); ganho exato do estímulo (P-12); fila paramétrica
   (P-14); cortisol da ameaça (P-13); sobreposição da leptina (P-6); queda da grelina
   em até 1 h (P-28); desidratação reduzindo o gasto (P-10); sede e rins (P-54); reflexo
   da vasopressina por gole (P-55); custo da temperatura (P-56); glicose no jejum
   (P-57); limite de estômago (P-58); README (P-49).

### Problemas conhecidos no código

- `const bool isActionActive() const` em [Human.h](../include/Human.h) pode gerar aviso
  `-Wignored-qualifiers`: o primeiro `const` não tem efeito. Trocar por
  `bool isActionActive() const`.

---

## 14. Referências

As referências `[n]` são as da seção 10 da spec, com DOI e PMID lá. As abaixo
foram acrescentadas por este projeto. Os metadados das marcadas com † foram
conferidos no PubMed.

### Energia e jejum

- Acheson KJ, et al. Glycogen storage capacity and de novo lipogenesis during
  massive carbohydrate overfeeding in man. *Am J Clin Nutr* 1988;48:240–7.
  [doi:10.1093/ajcn/48.2.240](https://doi.org/10.1093/ajcn/48.2.240) †
- Ainsworth BE, et al. 2011 Compendium of Physical Activities. *Med Sci Sports
  Exerc* 2011;43:1575–81.
  [doi:10.1249/MSS.0b013e31821ece12](https://doi.org/10.1249/MSS.0b013e31821ece12) †
- Herrmann SD, et al. 2024 Adult Compendium of Physical Activities. *J Sport
  Health Sci* 2024;13:6–12.
  [doi:10.1016/j.jshs.2023.10.010](https://doi.org/10.1016/j.jshs.2023.10.010) †
- Cahill GF Jr. Fuel metabolism in starvation. *Annu Rev Nutr* 2006;26:1–22.
  [doi:10.1146/annurev.nutr.26.061505.111258](https://doi.org/10.1146/annurev.nutr.26.061505.111258) †
- Flatt JP. The difference
  in the storage capacities for carbohydrate and for fat, and its implications in
  the regulation of body weight. *Ann N Y Acad Sci* 1987;499:104–23.
  [doi:10.1111/j.1749-6632.1987.tb36202.x](https://doi.org/10.1111/j.1749-6632.1987.tb36202.x) †
- Flatt JP. Use and storage of carbohydrate and fat. *Am J Clin Nutr*
  1995;61(4 Suppl):952S–959S.
  [doi:10.1093/ajcn/61.4.952S](https://doi.org/10.1093/ajcn/61.4.952S) †
- Flatt JP. Carbohydrate balance and body-weight regulation. *Proc Nutr Soc*
  1996;55:449–65.
  [doi:10.1079/pns19960041](https://doi.org/10.1079/pns19960041) †
- Hall KD. What is the required energy deficit per unit weight loss? *Int J Obes*
  2008;32:573–6.
  [doi:10.1038/sj.ijo.0803720](https://doi.org/10.1038/sj.ijo.0803720) †
- Pontzer H, et al. Hunter-gatherer energetics and human obesity. *PLoS One*
  2012;7:e40503.
  [doi:10.1371/journal.pone.0040503](https://doi.org/10.1371/journal.pone.0040503) †
- Pontzer H, Wood BM, Raichlen DA. Hunter-gatherers as models in public health.
  *Obes Rev* 2018;19(Suppl 1):24–35.
  [doi:10.1111/obr.12785](https://doi.org/10.1111/obr.12785) †
- Rothman DL, et al. Quantitation of hepatic glycogenolysis and gluconeogenesis in
  fasting humans with ¹³C NMR. *Science* 1991;254:573–6.
  [doi:10.1126/science.1948033](https://doi.org/10.1126/science.1948033) †
- Taylor 1996 [16], Callahan 2004 [14], Chan 2003 [19], Considine 1996 [18],
  Bergendahl 1996 [6], Cummings 2001 [13], Leiter 1982 [64]: ver spec.

### Grelina e jejum

- Chan JL, et al. Ghrelin levels are not regulated by recombinant leptin
  administration and/or three days of fasting in healthy subjects. *J Clin
  Endocrinol Metab* 2004;89:335–43.
  [doi:10.1210/jc.2003-031412](https://doi.org/10.1210/jc.2003-031412) †
- Avram AM, et al. Endogenous circulating ghrelin does not mediate growth hormone
  rhythmicity or response to fasting. *J Clin Endocrinol Metab* 2005;90:2982–7.
  [doi:10.1210/jc.2004-1785](https://doi.org/10.1210/jc.2004-1785) †
- Koutkia P, et al. Reciprocal changes in endogenous ghrelin and growth hormone
  during fasting in healthy women. *Am J Physiol Endocrinol Metab*
  2005;289:E814–22. Em 4 dias de jejum, a grelina média caiu de 441 para 360 pg/mL.
  [doi:10.1152/ajpendo.00093.2005](https://doi.org/10.1152/ajpendo.00093.2005) †
- Natalucci G, et al. Spontaneous 24-h ghrelin secretion pattern in fasting
  subjects: maintenance of a meal-related pattern. *Eur J Endocrinol*
  2005;152:845–50.
  [doi:10.1530/eje.1.01919](https://doi.org/10.1530/eje.1.01919) †
- Müller AF, et al. Ghrelin drives GH secretion during fasting in man. *Eur J
  Endocrinol* 2002;146:203–7.
  [doi:10.1530/eje.0.1460203](https://doi.org/10.1530/eje.0.1460203) †

### Sono, saciedade e decisão

- Williamson AM, Feyer AM. Moderate sleep deprivation produces impairments in
  cognitive and motor performance equivalent to legally prescribed levels of alcohol
  intoxication. *Occup Environ Med* 2000;57:649–55.
  [doi:10.1136/oem.57.10.649](https://doi.org/10.1136/oem.57.10.649) †

- Callahan HS, Cummings DE, Pepe MS, et al. Postprandial suppression of plasma
  ghrelin level is proportional to ingested caloric load but does not predict
  intermeal interval in humans. *J Clin Endocrinol Metab* 2004;89:1319–24. É a [14]
  da spec. [doi:10.1210/jc.2003-031267](https://doi.org/10.1210/jc.2003-031267) †
- Daan S, Beersma DG, Borbély AA. Timing of human sleep: recovery process gated by
  a circadian pacemaker. *Am J Physiol* 1984;246:R161–83. É a [12] da spec.
  [doi:10.1152/ajpregu.1984.246.2.R161](https://doi.org/10.1152/ajpregu.1984.246.2.R161) †
- Skeldon AC, Dijk DJ, Derks G. Mathematical models for sleep-wake dynamics:
  comparison of the two-process model and a mutual inhibition neuronal model.
  *PLoS One* 2014;9:e103877. Texto completo lido; a tabela de parâmetros e as
  equações são imagens.
  [doi:10.1371/journal.pone.0103877](https://doi.org/10.1371/journal.pone.0103877) †
- Phillips AJK, Robinson PA. A quantitative model of sleep-wake dynamics based on
  the physiology of the brainstem ascending arousal system. *J Biol Rhythms* 2007.
  [doi:10.1177/0748730406297512](https://doi.org/10.1177/0748730406297512) †
- Keramati M, Gutkin B. Homeostatic reinforcement learning for integrating reward
  collection and physiological stability. *eLife* 2014;3:e04811.
  [doi:10.7554/eLife.04811](https://doi.org/10.7554/eLife.04811) †
- Yamanaka A, et al. Hypothalamic orexin neurons regulate arousal according to
  energy balance in mice. *Neuron* 2003. Em camundongos.
  [doi:10.1016/s0896-6273(03)00331-3](https://doi.org/10.1016/s0896-6273(03)00331-3) †
- Spiegel K, et al. Sleep curtailment in healthy young men is associated with
  decreased leptin levels, elevated ghrelin levels, and increased hunger and
  appetite. *Ann Intern Med* 2004;141:846–50. É a [37] da spec.
  [doi:10.7326/0003-4819-141-11-200412070-00008](https://doi.org/10.7326/0003-4819-141-11-200412070-00008) †
- Cummings DE, et al. A preprandial rise in plasma ghrelin levels suggests a role in
  meal initiation in humans. *Diabetes* 2001;50:1714–9. É a [13] da spec.
  [doi:10.2337/diabetes.50.8.1714](https://doi.org/10.2337/diabetes.50.8.1714) †

### Temperatura

- Brychta RJ, et al. The thermoneutral zone in women takes an "arctic" shift
  compared to men. *Proc Natl Acad Sci USA* 2024;121:e2311116121.
  [doi:10.1073/pnas.2311116121](https://doi.org/10.1073/pnas.2311116121) †
- Costa RJS, et al. The effects of two nights of sleep deprivation with or without
  energy restriction on immune indices at rest and in response to cold exposure.
  *Eur J Appl Physiol* 2010;109:417–28.
  [doi:10.1007/s00421-010-1378-x](https://doi.org/10.1007/s00421-010-1378-x) †
- Korhonen I, Hassi J, Leppäluoto J. Serum concentrations of thyroid and adrenal
  hormones and TSH in men after repeated 1 h-stays in a cold room. *Int J
  Circumpolar Health* 2001;60:604–8. PMID 11768440 (sem DOI) †
- Kukkonen-Harjula K, et al. Haemodynamic and hormonal responses to heat exposure
  in a Finnish sauna bath. *Eur J Appl Physiol* 1989;58:543–50.
  [doi:10.1007/BF02330710](https://doi.org/10.1007/BF02330710) †
- Leppäluoto J, et al. Serum levels of thyroid and adrenal hormones, testosterone,
  TSH, LH, GH and prolactin in men after a 2-h stay in a cold room. *Acta Physiol
  Scand* 1988;132:543–8.
  [doi:10.1111/j.1748-1716.1988.tb08363.x](https://doi.org/10.1111/j.1748-1716.1988.tb08363.x) †
- McKenna ZJ, et al. Plasma epinephrine and norepinephrine responses to extreme
  heat exposures in young and older adults. *Am J Physiol Regul Integr Comp
  Physiol* 2024;327:R188–94.
  [doi:10.1152/ajpregu.00111.2024](https://doi.org/10.1152/ajpregu.00111.2024) †
- Reed HL, et al. Oxygen saturation of brachial venous blood correlates with
  fingertip temperatures between 11 and 39 °C. *Aviat Space Environ Med*
  1989;60:1068–71. PMID 2818397 (sem DOI) †
- Vähä-Eskeli K, et al. Effect of thermal stress on serum prolactin, cortisol and
  plasma arginine vasopressin concentration in the pregnant and non-pregnant
  state. *Eur J Obstet Gynecol Reprod Biol* 1991. Encontrado pelo Consensus; DOI e
  PMID não confirmados no PubMed. Usado só o grupo de não grávidas.
- Matsumoto T, et al. Endocrine responses to heat and cold stress. Capítulo de
  livro (Springer), 2001. Revisão; não indexado no PubMed.
- Šrámek 2000 [33], Frank 1997 [34], Johnson 1977 [32], Leppäluoto 2001 [35]: ver
  spec.

### Água

- Cheuvront SN, et al. Biological variation and diagnostic accuracy of dehydration
  assessment markers. *Am J Clin Nutr* 2010;92:565–73.
  [doi:10.3945/ajcn.2010.29490](https://doi.org/10.3945/ajcn.2010.29490) †
- Cheuvront SN, et al. Physiologic basis for understanding quantitative
  dehydration assessment. *Am J Clin Nutr* 2013;97:455–62.
  [doi:10.3945/ajcn.112.044172](https://doi.org/10.3945/ajcn.112.044172) †
- Cheuvront SN, Kenefick RW. Dehydration: physiology, assessment, and performance
  effects. *Compr Physiol* 2014;4:257–85.
  [doi:10.1002/cphy.c130017](https://doi.org/10.1002/cphy.c130017) †
- Arai S, Stotts N, Puntillo K. Thirst in critically ill patients: from physiology
  to sensation. *Am J Crit Care* 2013;22:328–35 (fisiologia da sede).
  [doi:10.4037/ajcc2013533](https://doi.org/10.4037/ajcc2013533) †
- Thompson 1986 [21], Geelen 1984 [20], Baumann 1976 [22], Sawka 2005 [56],
  Yamada 2022 [55], ACSM 2007 [57]: ver spec.

### Algoritmo genético

- Eiben AE, Smith JE. *Introduction to Evolutionary Computing*, 2ª ed. Springer,
  2015. [doi:10.1007/978-3-662-44874-8](https://doi.org/10.1007/978-3-662-44874-8)
  (livro-texto; não conferido no PubMed).

### Como atualizar esta lista

1. Procure o artigo no PubMed e confira título, ano e DOI.
2. Acrescente aqui, no grupo certo, com † se conferido.
3. Cite pelo nome do autor na decisão e ponha a etiqueta de evidência.
4. Se o valor entrar no código, ponha a mesma etiqueta e o autor no comentário.
