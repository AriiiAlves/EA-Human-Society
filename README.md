<div align="center">

# 🧠 Algoritmo Evolutivo Aplicado ao Comportamento Humano

**Indivíduos artificiais que sentem, lembram e agem guiados por hormônios.**
 
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Status](https://img.shields.io/badge/status-em%20desenvolvimento-orange?style=for-the-badge)
![Hormônios](https://img.shields.io/badge/sinais%20hormonais-18-8A2BE2?style=for-the-badge)
![Estímulos](https://img.shields.io/badge/est%C3%ADmulos-42-2E8B57?style=for-the-badge)
![Redes neurais](https://img.shields.io/badge/redes%20neurais-6-E34F26?style=for-the-badge)
 
</div>

## 📖 Sobre o projeto
 
Este projeto simula o comportamento de indivíduos a partir de um modelo **inspirado na fisiologia humana**. Cada indivíduo tem níveis hormonais que reagem ao ambiente, às próprias ações e às interações com outros indivíduos. Esses níveis, combinados com uma memória de eventos marcantes, alimentam redes neurais que decidem o que ele faz a seguir.
 
A proposta inicial não é reproduzir o corpo humano com fidelidade, e sim **imitar seus padrões de comportamento**: fome que cresce perto da hora habitual da refeição, sono que pesa depois de um dia longo, medo diante de uma ameaça.

## 🔄 Fluxo de decisão
 
```mermaid
flowchart LR
    A[🌦️ Ambiente] --> H
    B[🤝 Outros indivíduos] --> H
    H[🧪 Níveis hormonais] --> M[💭 Memória]
    M --> N1["🧠 Rede de decisão<br/>Classe de ação"]
    H --> N1
    N1 --> N2["⚙️ Rede de decisão<br/>Ação"]
    N2 --> D[🏃🏽 Ação]
    D --> H
```

# 🧪 Modelo Hormonal

## EDO do nível hormonal

Todo hormônio vai seguir uma equação que tende a voltar ao equilíbrio. Essa equação é dinâmica (EDO):

$$H'(t)=-(H(t)-H_0)$$

- $H(t) > H_0$: A derivada é negativa. Os níveis hormonais tendem a decair naturalmente.
- $H(t) < H_0$: A derivada é positiva. Os níveis hormonais tendem a crescer naturalmente.

Vamos utilizar $H(0) = H_0$ (nível normal no início).

## Estímulos

Cada estímulo será da forma:

$$E(t) = a \sin (\frac{1}{b} (t-t_0)), \{t_0 \leq t \leq t_0 + b\pi\}$$

- $t_0$ - Início do estímulo
- $a$ - Parâmetro de "Força" e direção do estímulo. Quanto maior, mais forte o estímulo.
  - $a\gt 0$: Estímulo positivo
  - $a\lt 0$: Estímulo negativo
- $b$ - Parâmetro de "Duração" do estímulo. Quanto maior, mais tempo o estímulo dura.

## Resolvendo EDO por aproximação

A função $H(t)$ não é fixa, ela varia por intervalos devido aos estímulos, que só ocorrem em intervalos (descontínuos). Se fôssemos resolver analiticamente, teríamos que calcular uma nova função $H(t)$ para cada início e fim de intervalo, o que é complexo e custoso.

 Assim, utilizaremos um método de aproximação de EDO's.

### Range-Kutta 1° ordem (Euler)

Usamos uma única inclinação, seguindo a reta tangente durante todo o passo. É simples, mas erra quando a curva se dobra.

$$H(t+h)=H(t)+ \sum E(t) +(H_0 - H(t))\cdot h$$

### Range-Kutta 2° ordem (Heun)

Usa média entre a inclinação do início e do fim.

$$k_1 = f(t_n,y_n)$$
$$k_1 = (H_0-H(t))$$

---

$$k_2 = f(t_n+h,y_n+h\cdot k_1)$$ 
$$k_2 = (H_0 - (H(t) + h(H_0-H(t))) $$

---

$$y_{n+1}=y_n+\frac{h}{2}(k_1+k_2)$$
$$H(t)=H(t)+\frac{h}{2}[(H_0-H(t))+(H_0-(H(t)+h(H_0-H(t))))]$$
$$H(t)=H(t)+\frac{h}{2}()$$

Simplificando:

$$H(t+h)=H(t)+(h-\frac{h^2}{2})(H_0-H(t))$$

Por fim:

$$H(t+h)=H(t)+\sum E(t)+(h-\frac{h^2}{2})(H_0-H(t))$$

OBS: Válido para $h<2$. A partir disso, o sinal da EDO troca (fica instável).

## EDO final do nível hormonal

Usaremos o RK1 (Euler), pois faz o comportamento que queremos (de sempre voltar ao equilíbrio) e aceita passos grandes.

Em c++, o código fica:

```c++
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
}
```

![imagem](./assets/hormon-graph.png)

- Roxo: Função hormônio $H(t)$
- Verde: Somatória dos estímulos $E(t)$

## Uso no projeto

Temos uma função $H(t)$ que recebe estímulos $E(\text{a = força},\text{b = duração}, \text{direção})$. 

O nível hormonal de todos os indivíduos será padronizado em um mesmo valor inicial. A intenção é tentar imitar o comportamento hormonal humano, e não utilizar um modelo fiel.

Os estímulos serão quantizados e criados segundo uma tabela, por:

- Ações do indivíduo
- Ações de outros indivíduos com o indivíduo
- Fatores do ambiente: clima, horário, etc.

Vamos começar com uma tabela simples (próximos tópicos).

## Lista de hormônios (feita por modelo generativo)

**Tier 1 – essential for survival behaviour**
 
| Hormone / signal | Released by | Rhythm / half-life | What it drives |
|---|---|---|---|
| **Cortisol** | Waking, stress, low glucose, social isolation | Peak 30–45 min after waking, lowest near midnight; t½ ≈ 60–90 min | Alertness, raises glucose. Chronically high → health ↓, immunity ↓, libido ↓, sadness ↑ |
| **Melatonin** | Darkness (sunlight suppresses it; firelight only weakly) | Starts ~2 h before habitual sleep, peaks 2–4 am; t½ ≈ 30–45 min | Sleepiness, lowers body temperature |
| **Adenosine** (sleep pressure, not a hormone) | Time awake | Builds with τ ≈ 18 h awake, clears with τ ≈ 4 h asleep | Sleepiness, fatigue, poorer cognition. Melatonin + adenosine together = the two-process sleep model (Borbély) |
| **Ghrelin** | Empty stomach, habitual meal times (it learns them) | Rises before meals, falls within ~1 h after eating | Hunger, food seeking |
| **Glucose / insulin** | Meals → glucose peaks at 30–60 min → insulin brings it down | Blood glucose is tightly controlled (~70–140 mg/dL) | Low glucose → hunger, fatigue, irritability ("hangry"), poorer cognition |
| **Leptin** | Body fat stores | Slow (days) | Long-term fullness. Low leptin → hunger ↑, fertility ↓ |
| **Vasopressin (ADH)** | Body water loss (sweat, breathing, urine) | Thirst starts at ~1–2% loss of body water | Thirst, less urine produced |
| **Adrenaline / noradrenaline** | Threat, conflict, sudden cold | Seconds to minutes; t½ ≈ 2–3 min | Fear or anger (fight or flight), short strength boost, fatigue afterwards |
| **Dopamine** | Reward prediction error: better than expected → spike | Fast | Motivation, learning, Happiness ↑ |
 
**Tier 2 – social and reproductive structure**
 
| Hormone | Released by | Rhythm | What it drives |
|---|---|---|---|
| **Testosterone** (both sexes, men ~10–20× higher) | Puberty, winning competitions, sleep | Men: daily, morning peak, ~20–25% lower by evening; declines ~1%/yr after ~35–40 | Libido, muscle gain, status seeking, risk-taking, anger threshold ↓ |
| **Estradiol + progesterone** (women) | Ovarian cycle | Menstrual cycle (section 5) | Libido, mood, appetite, body temperature |
| **Oxytocin** | Touch, positive talk, sex, birth, breastfeeding | t½ ≈ 3–5 min, but it writes to memory | Trust ↑ and bonding: increases the interaction memory weight for that person ID |
| **Prolactin** | After birth, breastfeeding, after sex | Hours to months | Parental care, libido ↓ |
| **Serotonin** (neuromodulator) | Sunlight, enough food, social status, routine | Slow baseline (days) | Mood stability, impulse control. Low → irritability, aggression, sadness |
| **Endorphins** | Exercise, laughter, pain | Minutes | Happiness ↑, pain ↓ |

## Tabela de Estímulos (feita por modelo generativo)

Formato: `hormônio(força, duração, direção)`. Força relativa: 0.5 fraco · 1 médio · 2 forte · 3 muito forte.

| Tipo de estímulo | Nome do estímulo | Região de estímulo | Grupo | Estímulos gerados |
|---|---|---|---|---|
| Ambiental | Hora | SCN, BF | Hipotálamo, Tronco encefálico | melatonin(1, 20h-8h, +), adenosine(1, tempo acordado, +) |
| Ambiental | Luz solar | SCN, RN | Hipotálamo, Tronco encefálico | melatonin(2, enquanto exposto, −), serotonin(0.5, dias, +) |
| Ambiental | Escuridão | SCN, Pin | Hipotálamo | melatonin(1, enquanto escuro, +) |
| Ambiental | Luz de fogueira | SCN | Hipotálamo | melatonin(0.3, enquanto exposto, −) |
| Ambiental | Frio súbito | POA, LC | Hipotálamo, Tronco encefálico | noradrenaline(1, minutos, +), adrenaline(0.5, minutos, +) |
| Ambiental | Calor / suor | SON, PVN | Hipotálamo | vasopressin(1, horas, +) |
| Ambiental | Ameaça (predador, perigo) | Amy, Hyp, LC | Sistema límbico, Hipotálamo, Tronco encefálico | adrenaline(2, minutos, +), noradrenaline(2, minutos, +), cortisol(1, ~1-2 h, +) |
| Ação própria | Acordar | SCN, LHA | Hipotálamo | cortisol(1, pico 30-45 min, +), melatonin(1, ~1 h, −) |
| Ação própria | Dormir | VLPO, BF | Hipotálamo, Tronco encefálico | adenosine(2, durante o sono, −), testosterone(1, durante o sono, +), cortisol(0.5, início do sono, −) |
| Ação própria | Ficar sem dormir | PVN, ARC | Hipotálamo | cortisol(1, dia seguinte, +), ghrelin(0.5, dia seguinte, +), leptin(0.5, dia seguinte, −), testosterone(0.5, dia seguinte, −) |
| Ação própria | Comer | ARC, NTS | Hipotálamo, Tronco encefálico | ghrelin(2, ~1 h, −), glucose(1, pico 30-60 min, +), insulin(1, 1-2 h, +), serotonin(0.3, horas, +) |
| Ação própria | Comer algo muito saboroso | VTA, NAc | Sistema de recompensa | dopamine(1, minutos, +) |
| Ação própria | Beber água | SFO, SON, PVN | Hipotálamo | vasopressin(1, ~30 min, −) |
| Ação própria | Exercício físico | M1, Hyp | Córtex, Hipotálamo | adrenaline(1, durante, +), cortisol(0.5, ~1 h, +), endorphins(1, ~1 h após, +), glucose(0.5, horas, −), vasopressin(0.5, horas, +) |
| Ação própria | Ferir-se / sentir dor | PAG, ACC, Hyp | Tronco encefálico, Sistema límbico, Hipotálamo | endorphins(1, minutos, +), adrenaline(1, minutos, +), cortisol(1, horas, +) |
| Ação própria | Recompensa melhor que o esperado | VTA, NAc | Sistema de recompensa | dopamine(2, segundos-minutos, +) |
| Ação própria | Recompensa esperada que não vem | LHb | Sistema de recompensa | dopamine(1, minutos, −) |
| Ação própria | Vencer competição | VTA, NAc, Hyp | Sistema de recompensa, Hipotálamo | testosterone(1, horas, +), dopamine(1, minutos, +), serotonin(0.5, dias, +) |
| Ação própria | Perder competição | Amy, ACC, Hyp | Sistema límbico, Hipotálamo | testosterone(1, horas, −), cortisol(0.5, horas, +) |
| Ação própria | Seguir rotina | SCN, BG, RN | Hipotálamo, Córtex, Tronco encefálico | serotonin(0.5, dias, +), cortisol(0.3, dias, −) |
| Ação própria | Amamentar | PVN, SON, ARC | Hipotálamo | oxytocin(1, minutos, +), prolactin(1.5, horas, +), estradiol(0.5, meses, −) |
| Social | Toque / carinho | pIns, PVN | Sistema límbico, Hipotálamo | oxytocin(1, minutos, +), cortisol(0.5, ~1 h, −) |
| Social | Conversa positiva | mPFC, PVN, NAc | Córtex, Hipotálamo, Sistema de recompensa | oxytocin(0.5, minutos, +), dopamine(0.3, minutos, +) |
| Social | Rir junto | SMA, ACC | Córtex, Sistema límbico | endorphins(1, minutos, +), cortisol(0.3, ~1 h, −) |
| Social | Sexo | MPOA, PVN, VTA | Hipotálamo, Sistema de recompensa | oxytocin(2, minutos, +), dopamine(2, minutos, +), endorphins(1, minutos, +), prolactin(1, horas, +) |
| Social | Discussão / conflito | Amy, ACC, Hyp | Sistema límbico, Hipotálamo | adrenaline(1, minutos, +), cortisol(1, horas, +), testosterone(0.5, horas, +) |
| Social | Ser atacado | Amy, PAG, LC | Sistema límbico, Tronco encefálico | adrenaline(2, minutos, +), noradrenaline(2, minutos, +), cortisol(2, horas, +), endorphins(1, minutos, +) |
| Social | Ganhar status / ser elogiado | mPFC, NAc, RN | Córtex, Sistema de recompensa, Tronco encefálico | serotonin(1, dias, +), dopamine(0.5, minutos, +), testosterone(0.5, horas, +) |
| Social | Rejeição / humilhação | dACC, aIns | Sistema límbico | serotonin(1, dias, −), cortisol(1, horas, +) |
| Social | Isolamento social | Amy, DRN | Sistema límbico, Tronco encefálico | cortisol(0.5, enquanto isolado, +), serotonin(0.5, dias, −) |
| Social | Parto | PVN, SON, ARC | Hipotálamo | oxytocin(3, horas, +), endorphins(2, horas, +), prolactin(2, meses, +) |
| Interno | Estômago vazio | ARC, LHA | Hipotálamo | ghrelin(1, até comer, +), glucose(0.5, até comer, −) |
| Interno | Horário habitual de refeição | DMH | Hipotálamo | ghrelin(1, ~1 h antes, +) |
| Interno | Jejum prolongado / desnutrição | ARC, PVN | Hipotálamo | glucose(1, dias, −), cortisol(0.5, dias, +), leptin(1, dias, −), testosterone(0.5, dias, −), estradiol(0.5, dias, −) |
| Interno | Ganho de gordura | ARC | Hipotálamo | leptin(1, dias, +) |
| Interno | Doença / infecção | POA, PVN | Hipotálamo | cortisol(1, dias, +), adenosine(0.5, dias, +) |
| Interno | Fase folicular (dias 1-13) | Hyp, AdH | Hipotálamo | estradiol(1, ~2 semanas, +) |
| Interno | Ovulação (~dia 14) | AVPV, AdH | Hipotálamo | estradiol(2, ~2 dias, +), testosterone(0.5, ~2 dias, +) |
| Interno | Fase lútea (dias 15-28) | AdH | Hipotálamo | progesterone(2, ~2 semanas, +), estradiol(0.5, ~2 semanas, +) |
| Interno | Menstruação | Hyp, AdH | Hipotálamo | estradiol(1, ~5 dias, −), progesterone(2, ~5 dias, −) |
| Interno | Puberdade | ARC, AdH | Hipotálamo | testosterone(2, anos, +) nos homens, estradiol(2, anos, +) nas mulheres |
| Interno | Envelhecimento | Hyp, SCN, Pin | Hipotálamo | testosterone(~1%/ano, após 35-40 anos, −), melatonin(0.5, anos, −) |

Legenda das siglas

| Sigla | Região | Grupo |
|---|---|---|
| ACC | Córtex cingulado anterior | Sistema límbico |
| AdH | Adeno-hipófise (hipófise anterior) | Hipotálamo |
| aIns | Ínsula anterior | Sistema límbico |
| Amy | Amígdala | Sistema límbico |
| ARC | Núcleo arqueado do hipotálamo | Hipotálamo |
| AVPV | Núcleo periventricular anteroventral do hipotálamo | Hipotálamo |
| BF | Prosencéfalo basal | Tronco encefálico |
| BG | Núcleos da base | Córtex |
| dACC | Córtex cingulado anterior dorsal | Sistema límbico |
| DMH | Núcleo dorsomedial do hipotálamo | Hipotálamo |
| DRN | Núcleo dorsal da rafe | Tronco encefálico |
| Hyp | Hipotálamo | Hipotálamo |
| LC | Locus coeruleus | Tronco encefálico |
| LHA | Área hipotalâmica lateral (hipotálamo lateral) | Hipotálamo |
| LHb | Habênula lateral | Sistema de recompensa |
| M1 | Córtex motor primário | Córtex |
| mPFC | Córtex pré-frontal medial | Córtex |
| MPOA | Área pré-óptica medial do hipotálamo | Hipotálamo |
| NAc | Núcleo accumbens | Sistema de recompensa |
| NTS | Núcleo do trato solitário | Tronco encefálico |
| PAG | Substância cinzenta periaquedutal | Tronco encefálico |
| Pin | Glândula pineal | Hipotálamo |
| pIns | Ínsula posterior | Sistema límbico |
| POA | Área pré-óptica do hipotálamo | Hipotálamo |
| PVN | Núcleo paraventricular do hipotálamo | Hipotálamo |
| RN | Núcleos da rafe | Tronco encefálico |
| SCN | Núcleo supraquiasmático | Hipotálamo |
| SFO | Órgão subfornical | Hipotálamo |
| SMA | Área motora suplementar | Córtex |
| SON | Núcleo supraóptico do hipotálamo | Hipotálamo |
| VLPO | Núcleo pré-óptico ventrolateral | Hipotálamo |
| VTA | Área tegmental ventral | Sistema de recompensa |

Legenda dos grupos
 
| Grupo | Nº de ações | Para que serve | Ações ativas | Ações passivas |
|---|---|---|---|---|
| Hipotálamo | 34 | Centro de equilíbrio do corpo. Controla fome, sede, temperatura, sono, o relógio do dia e a reprodução, e comanda a liberação da maioria dos hormônios pela hipófise. Neste modelo inclui também a hipófise anterior e a glândula pineal, que trabalham sob o comando dele. | 12 | 22 |
| Sistema límbico | 9 | Centro das emoções e da memória. Reconhece perigo (medo), dá peso emocional às experiências, cria vínculos e processa a dor emocional, como rejeição e conflito. A principal região da memória, o hipocampo, também pertence a este grupo. | 3 | 6 |
| Sistema de recompensa | 7 | Centro da motivação e do prazer. Libera dopamina quando algo é bom ou melhor que o esperado e reduz quando uma recompensa esperada não vem. Faz o organismo querer repetir o que deu certo e evitar o que frustrou. | 3 | 4 |
| Tronco encefálico | 11 | Centro do alerta e da sobrevivência. Regula o nível de atenção e despertar, bloqueia a dor em emergências, recebe os sinais do estômago e dos órgãos e produz serotonina, que influencia o humor. Neste modelo inclui também o prosencéfalo basal (BF), ligado ao sono e à vigília. | 3 | 8 |
| Córtex | 5 | Centro da decisão e do movimento. Planeja, controla impulsos, avalia situações sociais, executa movimentos e transforma ações repetidas em hábitos. Neste modelo inclui também os núcleos da base (BG), ligados aos hábitos. | 4 | 1 |
 
# 💭 Modelo Racional

O ser humano, além dos impulsos naturais (hormonais), também pode fazer escolhas, ter consciência do seu arredor e fazer uso de sua memória.

## Modelando a memória

Emoções fortes reforçam a gravação da memória no cérebro. Isso é notável pois nos lembramos muito mais de dias marcantes do que dias comuns. A memória também é ativada quando uma pista, que pode ser um cheiro, uma palavra, um lugar ou um pensamento, reativa parte do padrão de neurônios que estava ativo quando ela foi gravada. Ao dormirmos, as memórias ativas são consolidadas, e memórias fracas e pouco usadas tendem a ser esquecidas. 

Na vida real, a pessoa se lembra do que viu, sentiu e ouviu. Como só temos a parte do sentir (hormonal), e faltam a parte de ver e sentir, tomaremos um modelo simplificado de relevância e lembrança de eventos.

- A memória será uma fila. Cada linha conterá: 
  - Estado hormonal completo
  - Ações nos últimos 10 minutos (feitas e recebidas, inclusive o ID da pessoa que as fez)
  - Local (label)
  - Hora
  - Variáveis ambiente.
  - Pontuação do layer final de escolha de tipo de ação
  - Índice é um "marcador de força" da memória: $M(x)e^{-i/b}$ (b é a força do esquecimento)
- A todo momento, serão comparados o estado atual e o estado de todas as memórias. Quanto mais parecido um estado, maior a pontuação daquela memória. Será selecionada a memória com a maior pontuação.
- Será feita uma média ponderada dos parâmetros atuais com os parâmetros antigos, de modo que os parâmetros atuais sempre têm muito mais peso. Isso vai no input da escolha do tipo de ação e no input de escolha da ação.

Essa será a influência da memória sobre as decisões do indivíduo.

# 👆 Modelo de decisão

O método mais adequado de decisão para uma pessoa é uma rede neural.

## 1. Consulta à memória

1. Níveis hormonais + Variáveis de ambiente + Ações vão ter sua similaridade testada com as memórias.
2. A memória com maior pontuação será selecionada (no fim, ela ganha uma posição na lista).
  $$H_\text{mem} = max(sim(H_\text{mem}, H(t)))$$
3. Será feita uma média ponderada dos níveis hormonais atuais com os da memória durante um período estabelecido.
  $$H_\text{new}=\frac{H(t)\cdot k_1 + H_\text{mem} \cdot k_2}{k_1+k_2}$$

## 2. Níveis hormonais para decidir classe de ação (input)

4. Cada nível hormonal será uma entrada da rede. 
5. No layer final, o neurônio define uma classe de ações (analogia com "região do cérbero")

## 3. Níveis hormonais para decidir ação (input)

6. Cada nível hormonal será entrada de uma segunda rede, correspondente à classe de ações escolhida.
7. No layer final, o neurônio define a ação escolhida.

## Parte racional + merge (caso venha a ter no futuro)

1. Cada feature racional será uma entrada da rede.
2. O neurônio ativado significa uma classe de ações (analogia com "região do cérbero")
3. Cada feature racional será entrada de uma segunda rede, correspondente à classe de ações escolhida.
4. Soma probabilidades (softmax) da classe de ações da parte hormonal com a parte racional e escolhe classe.
5. Soma probabilidades (softmax) das ações possíveis e escolhe ação.

# 💀 Modelo de Morte

Um indivíduo pode morrer por:

- Fome
- Sede
- Confronto
- Doença
- Machucado

Será implementado um contador simples de vida, de 0 a 100. Toda vez que a pessoa faz, deixa de fazer ou sofre uma ação que pode levar ela a óbito, o contador de vida vai diminuir.

- Fome: Diminui uma quantidade de vida proporcional ao déficit de glicose/insulina e ao tempo do déficit.
- Sede: Diminui uma quantidade de vida proporcional ao déficit de água e ao tempo do déficit.
- Machucado: Diminui uma quantidade de vida aleatória sob uma distribuição. A chance de se machucar é proporcional ao perigo da ação que o indivíduo faz. Pode vir de um confronto também.
- Doença
  - A cada minuto, existe uma chance de se pegar uma doença.
  - Ao possuir a doença, a cada minuto, existe uma chance de piorar/curar. Ações podem mudar estas chances (como dormir).
  - Quanto pior a doença, menor a chance de se curar.
  - A piora/melhora é medida pelo nível da doença (de 0 a 100).
  - A doença diminui uma quantidade de vida proporcional ao nível de doença.

O contador de vida serve como uma "chance de morte". A todo momento, será rolado um "dado" que decide se a pessoa vai morrer ou não.

Tenho dois modelos de chance de morte em mente. O primeiro é muito agressivo para quem tem vida baixa, mas torna muito difícil uma morte para uma vida alta.

$$\text{Chance de Morte} = e^{-(kh)^2}$$

- $h$: Pontos de vida (de 0 a 100)
- $k$: Taxa de morte

Já o segundo é mais equilibrado. É gradual e menos agressivo para indivíduos com vida baixa, mas oferece um risco maior para quem tem vida alta.

$$\text{Chance de Morte} = e^{-kh}$$

Segue abaixo a comparação das duas.

![imagem](./assets/letal-tax.png)

Utilizarei primeiro modelo, pois ele é mais realista (quanto mais complicações uma pessoa tem, mais chances ela tem de desenvolver mais complicações).

# 🧬 Aplicação do AG

## Primeira parte - Sobrevivência

Primeiro, quero ensinar os seres humanos a sobreviverem, ou seja, a escolherem as ações certas para conseguirem se manter vivos por um tempo. 

Esse é um primeiro panorama apenas com:

- Modelo hormonal
- Tabela de ações
- Memória

Pois, ao introduzirmos gênero, idade, etc, haverão variações bruscas nos hormônios que podem tornar a tarefa muito difícil para o AG.

Com este primeiro experimento, poderemos entender como o AG reage ao nosso modelo e o que os parâmetros aprendidos significam.

### Modelagem das redes neurais + AG

A escolha do nível de neurônios nos hidden layers foi feita com auxílio de modelo generativo.

- Rede de **escolha de classe de ação**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 12 neurônios
  - final layer: 5 neurônios (5 sistemas funcionais do cérebro ou grupos)
  - Total de pesos: $18 * 12 + 5 * 12 = 276$
- Rede do **hipotálamo**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 16 neurônios
  - 2° hidden layer: 14 neurônios
  - final layer: 12 neurônios (n° de ações ativas)
  - Total de pesos: $18 * 16 + 16 * 14 + 14 * 12 = 680$
- Rede do **tronco encefálico**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 8 neurônios
  - final layer: 3 neurônios (n° de ações ativas)
  - Total de pesos: $18 * 8 + 8 * 3 = 168$
- Rede do **sistema límbico**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 8 neurônios
  - final layer: 3 neurônios (n° de ações ativas)
  - Total de pesos: $18 * 8 + 8 * 3 = 168$
- Rede do **sistema de recompensa**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 8 neurônios
  - final layer: 3 neurônios (n° de ações ativas)
  - Total de pesos: $18 * 8 + 8 * 3 = 168$
- Rede do **córtex**
  - 18 inputs (níveis hormonais)
  - 1° hidden layer: 8 neurônios
  - final layer: 4 neurônios (n° de ações ativas)
  - Total de pesos: $18 * 8 + 8 * 4 = 176$

Total geral de pesos: 1636

Cada hidden layer utilizará uma ReLU na saída e softmax no final layer.

- Genes: Cada peso das redes neurais será um gene. No total, 1636 genes.
- Fitness: 
  - Em primeira instância, o indivíduo que sobreviver por mais tempo. Porém pode demorar muito até todos morrerem.
  - Em segunda instância: A cada T minutos, os N indivíduos com mais vida são selecionados para crossover. Em caso de empate, o desempate é decidido aleatoriamente.

### Modelagem de utility AI + AG

As redes neurais vão ficar pesadas demais e são pouco interpretáveis. Vamos utilizar [utility AI](https://en.wikipedia.org/wiki/Utility_system):

- Os estímulos são gerados e alteram os níveis hormonais
- Cada ação recebe uma nota ponderada com base nos níveis hormnoais, e o agente escolhe a de maior nota ou sorteia com peso pelas notas

Ex: 

- `nota(comer) = 2·grelina − 1·glicose`
- `nota(dormir) = 1·adenosina + 1·melatonina`

Como são 18 hormônios e 22 ações atualmente definidas, um indivíduo terá $18\cdot 22 = 396$ parâmetros para treinar. Temos menos parâmetros para o AG descobrir, e as decisões de cada indivíduo são mais interpretáveis.

- Genes: Cada peso de cada ação ativa será um gene. No total, 396 genes.
- Fitness: A cada T minutos, os N indivíduos com mais vida são selecionados para crossover. Em caso de empate, o desempate é decidido aleatoriamente.

## Estado atual do núcleo

Implementado nesta etapa:

- 18 níveis hormonais inicializados em homeostase;
- filas de estímulos com valores positivos e negativos, saturação nos limites do tipo e retorno ao equilíbrio;
- Utility AI com 22 ações, 396 pesos por indivíduo e desempate determinístico pela menor ação;
- programa de demonstração curto em `src/main.cpp`;
- testes de regressão para hormônios e Utility AI.

Planejado para etapas futuras:

- ambiente, mapa, movimento e interações sociais;
- efeitos completos das ações e memória;
- algoritmo genético, crossover, mutação e evolução dos pesos;
- interface gráfica.

## Compilar, executar e testar

O projeto requer CMake 3.16 ou superior e um compilador com suporte a C++17:

```sh
cmake -S . -B build
cmake --build build
./build/run
ctest --test-dir build --output-on-failure
```

O CMake requer SDL2 instalada com os arquivos de desenvolvimento. A dependência está vinculada ao executável para uso futuro; a demonstração atual continua sendo executada no terminal.
