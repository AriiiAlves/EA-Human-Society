# Stimulus Parameter Specification

Physiology-grounded parameters for the half-sine stimulus model
`E(t) = a·sin((t − t₀)/b)` and the homeostatic ODE `H' = −k(H − H₀) + ΣE(t)`.

Scope: parameters for every **internal action** in `Actions.h` and every
**environmental stimulus**, plus the fixed re-sampling period `T` at which each
external stimulus is re-evaluated and re-issued.

Every numeric value carries a tag and a source:

| Tag | Meaning |
|---|---|
| **M** | Measured in humans, value taken from the cited paper |
| **D** | Derived by this document from cited human data (arithmetic shown) |
| **C** | Computed here by solving the ODE (Section 3) |
| **A** | Model assumption — no human time course exists; not a medical claim |
| **P** | Proxy — the signal is not measurable in plasma in a way that reflects the brain |

Article metadata and abstracts were retrieved from **PubMed** (NLM); DOIs are given for every reference in Section 10.

---

## 1. Summary of what changes relative to the current code

| # | Finding | Action required |
|---|---|---|
| 1 | A single decay rate for all 18 signals is not physiological: plasma half-lives span **2.2 min (adrenaline) to ~24 h (serotonin proxy)**, a factor of ~650. | Replace the scalar `step` in the decay term with a per-hormone `k[i] = ln2 / t½[i]` (Section 4). |
| 2 | In the current `applyStimulus`, the queue stores `a·sin(φ)` as an absolute increment, so **the response amplitude scales with 1/step**: halving the step halves the hormonal effect of the same stimulus. | Store `a·sin(φ)·h`, i.e. treat `a` as a **rate per minute**. All `a` values in this document use that convention. |
| 3 | Euler stability requires `k·h < 1`. At `h = 5 min`, adrenaline (`k·h = 1.57`), noradrenaline (1.39) and dopamine (1.73) **oscillate and diverge**. | Fix the hormonal tick at **h = 1 simulated minute** (max `k·h = 0.35`). |
| 4 | Circadian rhythms (cortisol, melatonin, testosterone, ghrelin, prolactin) are *not* pulses. Modelling them as queued half-sines costs one long queue per agent per day. | Make `H₀` time-varying: `H₀ᵢ(t)` is computed **once per tick for the whole population** (clock time is global), not per agent. Section 7. |
| 5 | A pre-expanded queue for a long stimulus (fasting: 2880 entries × 4 B × 17 signals × 100 agents ≈ **19 MB**) dominates memory. | Keep active stimuli parametrically: `{int32 a; float inv_b; uint32 t_end;}` = 12 B per active stimulus, evaluated with a 1024-entry sine LUT. Section 8. |
| 6 | The GA contract evaluates **300 simulated seconds** per generation. Hunger, thirst, sleep pressure and fasting act over hours to days; nothing survival-relevant is observable in 5 minutes. | Episode length ≥ **7 simulated days** (10 080 ticks). Cost estimate in Section 8. |
| 7 | Three claims in the README's generated stimulus table are contradicted by the literature. | Corrections in Section 9. |

---

## 2. Signal inventory, decay constants and scale

`H` is `uint16` with `H₀ = 32768` at homeostasis. Define the **full-scale deviation**
`FS` as the percentage change from the reference level that maps to code level
65535; level 0 is −100 % of reference. Normalised deviation:

```
u = Δ% / FS          (clipped to [−1, +1])
ΔH = 32768 · u
```

`FS` is a **model scale choice (A)**, set just above the largest excursion documented
in Sections 5–6 so that no cited stimulus saturates the integer range.
The half-lives below are the physiological content and are sourced individually.

| # | Signal | Plasma t½ | Tag | Source | k = ln2/t½ (min⁻¹) | k·h at h=1 min | FS (%) |
|---|---|---|---|---|---|---|---|
| 0 | Cortisol | 108 ± 9.7 min | **M** | Bergendahl 1996, deconvolution in 8 healthy men, fed state [6] | 0.00642 | 0.006 | 400 |
| 1 | Melatonin | 39.4 ± 3.6 min (i.v.) | **M** | Andersen 2016, 12 male volunteers [8] | 0.01759 | 0.018 | 900 |
| 2 | Adenosine / Process S | not a half-life — two-process model | **M** | Daan, Beersma & Borbély 1984 [12] | see Section 6.1 | — | 100 |
| 3 | Ghrelin (acyl) | 9–13 min | **M** | Akamizu 2004, i.v. ghrelin, n = 18 [15] | 0.06301 (11 min) | 0.063 | 150 |
| 4 | Glucose | ~60 min effective homeostatic return | **A** | anchored on Taylor 1996: hepatic glucose output fully suppressed within 30 min, back to basal by ~255 min [16] | 0.01155 | 0.012 | 100 |
| 5 | Insulin | ~5 min | **A** (textbook) | degradation reviewed in Duckworth 1998 [63] — the review does not state a single plasma t½; verify before publication | 0.13863 | 0.139 | 400 |
| 6 | Leptin | 24.9 ± 4.4 min | **M** | Klein 1996, arteriovenous balance, 14 men [17] | 0.02784 | 0.028 | 300 |
| 7 | Vasopressin | 24.1 min | **M** | Baumann & Dingman 1976, ¹²⁵I-AVP in 10 normal subjects [22] | 0.02876 | 0.029 | 600 |
| 8 | Adrenaline | ~2.2 min (initial disappearance) | **M** | tracer kinetics, non-neuropathic subjects, Hilsted 1989 [66] | 0.31507 | **0.315** | 2000 |
| 9 | Noradrenaline | ~2.5 min | **A** (textbook) | consistent with the fall to basal within ~30 min of rewarming in Johnson 1977 [32] | 0.27726 | **0.277** | 600 |
| 10 | Dopamine (plasma) | ~2 min | **A**, **P** | plasma dopamine does not index brain dopamine | 0.34657 | **0.347** | 300 |
| 11 | Testosterone | ~60 min effective | **A** | anchored on the log-linear rise/fall across 8 h sleep/wake in Axelsson 2005 [39] | 0.01155 | 0.012 | 100 |
| 12 | Estradiol | ~20 min | **A** | cycle-driven, see Section 6.7 | 0.03466 | 0.035 | 500 |
| 13 | Progesterone | ~12 min | **A** | cycle-driven, see Section 6.7 | 0.05776 | 0.058 | 2000 |
| 14 | Oxytocin | 10.3 ± 1.6 min (range 5.3–17.3) | **M** | Dawood 1980, i.v. infusion in 8 men [45] | 0.06730 | 0.067 | 800 |
| 15 | Prolactin | 37 ± 10 min | **M** | Molitch 1987, purified hPRL infusion, 5 normal men [43] | 0.01873 | 0.019 | 400 |
| 16 | Serotonin (mood proxy) | ~24 h | **A**, **P** | >95 % of blood serotonin is platelet/gut; the brain measure in Lambert 2002 is jugular-vein turnover, not a plasma level [53] | 0.00048 | 0.0005 | 100 |
| 17 | β-endorphin | 37 min (terminal, i.v.) | **M** | Foley 1979, human β-endorphin in 3 patients [27] | 0.01873 | 0.019 | 500 |

**Worst-case `k·h` is 0.347 at h = 1 min — stable. At h = 5 min, signals 8–10 exceed 1 and the explicit Euler scheme diverges.** Fix the hormonal tick at 1 simulated minute.

---

## 3. Calibration recipe (half-sine → ODE)

For one stimulus acting on one signal:

1. **Direction** → sign of `a`.
2. **Latency** → `t₀ = t_event + latency`.
3. **Time to the hormonal peak** `T_peak` (the quantity papers report) →
   `b = 2·T_peak/π`, total duration `π·b = 2·T_peak`.
   Note the half-sine `E` peaks at `π·b/2 = T_peak`, but `H` peaks **later**, because
   `H` keeps integrating while `E` is still positive. Column `t_H` in Sections 5–6
   gives the true peak time of `H`; it is 5–60 % later than `T_peak`. Where a paper
   reports the *hormone* peak (the usual case) this is already handled by choosing
   `b` so that the computed `t_H` matches the paper — the published `a`/`b` pairs below
   were solved that way.
4. **Magnitude** → the analytic solution on `[0, π·b]` with `ω = 1/b` is

```
ΔH(t) = a/(k² + ω²) · [ k·sin(ωt) − ω·cos(ωt) + ω·e^(−kt) ]
```

   `G(k,b) = max_t ΔH(t)/a` is the gain; `a = ΔH_target / G`.
5. **Discretisation correction.** The scheme is *linear in a*, so the exact discrete
   amplitude is obtained in one pass: `a_discrete = a_cont · ΔH_target / peak_euler(a_cont)`.
   All `a` values tabulated below are already corrected for `h = 1 min`.

Resolution limit at `h = 1 min`, measured on the discrete scheme (**C**):

| T_peak | steps in the stimulus | error of the uncorrected `a` |
|---|---|---|
| 1 min | 2 | +3.4 % |
| 2 min | 4 | **+11.0 %** |
| 3 min | 6 | +9.2 % |
| 5 min | 10 | +5.5 % |
| 10 min | 20 | +2.9 % |
| 20 min | 40 | +0.9 % |
| ≥45 min | ≥90 | ≤0.2 % |

**Rule: do not specify `T_peak < 5 min` at a 1-minute tick.** Sub-minute events
(the dopamine reward-prediction-error burst, 100–500 ms in primate midbrain neurons
[52]) cannot be resolved and are issued as a single one-tick impulse instead.

---

## 4. Required code changes

```cpp
// Hormones.h — per-signal decay, in min^-1, k = ln2 / t_half
inline constexpr double kDecay[Hormone::Count] = {
    0.00642, // Cortisol        t½ 108 min
    0.01759, // Melatonin       t½ 39.4 min
    0.00064, // Adenosine       Process S, wake τ = 18.2 h  (see §6.1)
    0.06301, // Ghrelin         t½ 11 min
    0.01155, // Glucose         effective 60 min
    0.13863, // Insulin         t½ 5 min
    0.02784, // Leptin          t½ 24.9 min
    0.02876, // Vasopressin     t½ 24.1 min
    0.31507, // Adrenaline      t½ 2.2 min
    0.27726, // Noradrenaline   t½ 2.5 min
    0.34657, // Dopamine        t½ 2 min   (proxy)
    0.01155, // Testosterone    effective 60 min
    0.03466, // Estradiol
    0.05776, // Progesterone
    0.06730, // Oxytocin        t½ 10.3 min
    0.01873, // Prolactin       t½ 37 min
    0.00048, // Serotonin       effective 24 h (proxy)
    0.01873, // Endorphin       t½ 37 min
};

// decay term: was (H0 - H) * step
//             now (H0_t[i] - H) * kDecay[i] * step
// stimulus:   was E = a*sin(phase)
//             now E = a*sin(phase) * step      <- step-invariant
```

`H0_t[i]` is the circadian baseline of Section 7, recomputed once per tick for the
whole population.

---

## 5. Internal actions

One row per (action, signal). `Δ%` is the peak change relative to the signal's
reference level; `T_peak` is the time from `t₀` to the peak **of the hormone**;
`b`, `a` and `ΔH` are computed (**C**) from `Δ%` and `T_peak` by Section 3;
`a` is in code units per simulated minute.

### 5.0 Convention

```
E_queue_entry(n) = a · sin(n·h / b) · h ,   for 0 ≤ n·h ≤ π·b
```

### 5.1 `Sleep`

Issued once at sleep onset. Interrupting sleep must cancel the pending stimuli.

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Adenosine/S | ↓ | 0 | — | exponential, **not a half-sine** | — | — | — | — | **M** | Process S decays during sleep, τ ≈ 4.2 h [12] — Section 6.1 |
| Testosterone | ↑ | 0 | **+65 %** | 480 min | 305.58 | 960 | +255.5 | +21299 | **M**/D | 15.3 → 25.3 nmol/L across night sleep and 17.3 → 26.4 across *day* sleep in 7 men; T falls while awake; circadian effect marginal [39]. Δ% = (25.3−15.3)/15.3 |
| Cortisol | ↓ | 0 | −30 % | 120 min | 76.39 | 240 | −28.7 | −2458 | **A** (magnitude) / **M** (timing) | cortisol secretion is inhibited during the **first 4 h** of sustained sleep, even when sleep is displaced; not in the last 4 h [2] |
| Prolactin | ↑ | 0 | +100 % | 180 min | 114.59 | 360 | +168.1 | +8192 | **A** (magnitude) / **M** (timing) | highest values during sleep, episodic release, 20-min sampling over 24 h in 6 adults [42] |

Sleep **cancels** the Process-S accumulation of Section 6.1 and switches the circadian
cortisol baseline suppression on for the first 4 h only.

### 5.2 `Rest`

**No stimulus is issued.** `Rest` is the explicit null action: catecholamines decay
toward `H₀` at their own `k`, which at t½ 2.2–2.5 min returns adrenaline and
noradrenaline to within 5 % of baseline in ~10 min. Keeping `Rest` in the action set
matters for the Utility AI: without a null option the agent is forced to spend energy
every tick.

### 5.3 `Eat` (one mixed meal)

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Ghrelin | ↓ | 0 | **−39 %** | 45 min | 28.65 | 90 | −603.0 | −8520 | **M** | nadir 60.8 ± 2.7 % of baseline after a preload of 33 % of daily energy expenditure; 72.7 % at 16 %; 80.2 % at 7.5 %; n = 10 [14]. **Scale Δ% with meal size using these three points.** Trough is reached within 1 h of eating [13] |
| Glucose | ↑ | 10 min | +40 % | 45 min | 28.65 | 90 | +347.7 | +13107 | **A** (magnitude) / **M** (timing) | hepatic glucose output completely suppressed within 30 min of a liquid mixed meal and returning to basal by ~255 min, n = 6 [16] |
| Insulin | ↑ | 10 min | +300 % | 45 min | 28.65 | 90 | +3498.4 | +24576 | **A** (magnitude) | postprandial insulin AUC over 0–360 min after a mixed meal [65]; the paper reports AUC, not peak fold-change |
| Leptin | — | — | — | — | — | — | — | — | **M** | **do not pulse leptin on a meal.** Leptin tracks fat mass: 31.3 ± 24.1 ng/mL in obese vs 7.5 ± 9.3 in normal weight, r = 0.85 with % body fat, n = 275 [18]. Drive it from the energy store (Section 6.6) |

Recovery of ghrelin does **not** determine when the next meal is requested
(Cox regression, n = 10 [14]) — so do not use a ghrelin threshold as a hard trigger
to eat; let the Utility AI weight it.

### 5.4 `Drink`

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Vasopressin | ↓ | **<3 min** | **−45 %** | 9 min | 5.73 | 18 | −267.1 | −2458 | **M** | in 8 subjects dehydrated 24 h, AVP fell 3.3 → 2.4 pg/mL within **3 min** of drinking and reached the water-replete 1.8 pg/ml at **9 min**, while serum Na⁺ and osmolality did not change until 30–60 min [20]. Δ% = (1.8−3.3)/3.3 |

This is the **oropharyngeal reflex**: the fall precedes any osmotic change. It is the
single most important timing fact for a drinking agent — if AVP is driven only by
osmolality (Section 6.5) the agent will keep drinking for ~30 min after it is replete.

### 5.5 `ForageFood`, `FetchWater`, `Travel` (sustained moderate exertion)

The same stimulus block, scaled by duration. Based on exercise at ~40–60 % VO₂max.

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Noradrenaline | ↑ | 2 min | +150 % | 30 min | 19.10 | 60 | +2300.9 | +8192 | **D** | 0.40 ± 0.06 → 2.22 ± 0.39 ng/mL at 100 % VO₂max, graded with intensity, 8 men [23]; +150 % interpolates the graded curve at moderate load |
| Adrenaline | ↑ | 2 min | +100 % | 30 min | 19.10 | 60 | +521.1 | +1638 | **D** | 0.07 ± 0.01 → 0.42 ± 0.13 ng/mL at 100 % VO₂max [23]; range 1.5× to >20× basal depending on intensity and duration [24] |
| Cortisol | ↑ | 10 min | **+20 %** | 35 min | 22.28 | 70 | +44.9 | +1638 | **M**/D | 30 min of exercise changed cortisol by −6.6 ± 3.5 % (rest), **+5.7 ± 11.0 % at 40 %**, **+39.9 ± 11.8 % at 60 %**, **+83.1 ± 18.5 % at 80 % VO₂max**, n = 12 [25]. Interpolate on intensity; low-intensity work gives no cortisol response |
| Glucose | ↓ | 15 min | −10 % | 40 min | 25.46 | 80 | −94.0 | −3277 | **A** | insulin depressed during work; blood glucose fell significantly 30 min after prolonged exercise [23] |
| Vasopressin | ↑ | 20 min | +30 % | 40 min | 25.46 | 80 | +69.9 | +1638 | **D** | secondary to the osmotic rise from sweating — Section 6.5 |
| β-endorphin | — | — | **0** | — | — | — | — | — | **M** | **no response below 70 % VO₂max.** 60 % VO₂max did not elevate β-endorphin at any time point; ≥70 % for ≥15 min is required, n = 12 [26] |

### 5.6 `Fight` and `Flee` (acute threat + near-maximal exertion)

Issued together with `THREAT` (Section 6.4) when the trigger is another agent or a predator.

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Adrenaline | ↑ | 0 | +500 % | 5 min | 3.18 | 10 | +3233.2 | +8192 | **D** | 0.07 → 0.42 ng/mL at 100 % VO₂max [23]; up to >20× basal in extreme exercise [24] |
| Noradrenaline | ↑ | 0 | **+455 %** | 5 min | 3.18 | 10 | +9008.2 | +24849 | **M**/D | 0.40 → 2.22 ng/mL at 100 % VO₂max [23]. Δ% = (2.22−0.40)/0.40 |
| Cortisol | ↑ | 0 | **+150 %** | 20 min | 12.73 | 40 | +543.2 | +12288 | **M** | the Trier Social Stress Test reliably produces **2- to 4-fold** salivary cortisol elevations, peaking after the stressor ends, across six independent studies [28]. Δ% = +150 % is the middle of that range |
| β-endorphin | ↑ | 0 | **+405 %** | 10 min | 6.37 | 20 | +2457.7 | +26542 | **M** | 4.34 ± 0.36 → peak 21.91 ± 2.03 pmol/L at 80 % VO₂max, peak **5 min into recovery**, n = 12 [26]. Δ% = (21.91−4.34)/4.34 |
| Testosterone | ↑ | 0 | +15 % | 15 min | 9.55 | 30 | +300.7 | +4915 | **M** (weak) | testosterone, cortisol and lactate rose significantly after **each match** of a simulated wrestling tournament, n = 12 [30] |

**Winner/loser modifier.** After a resolved `Fight`, apply an additional testosterone
stimulus scaled by outcome — but keep it small. The meta-analysis over 60 effect sizes
and >2500 participants gives winners *vs* losers **D = 0.20**, highly heterogeneous:
**D = 0.43** outside the laboratory, **D = 0.08** in the laboratory, **D = 0.15** in men,
**D = −0.04** in women [31]. A ±5 % testosterone step is already at the generous end of
this evidence.

### 5.7 `Affiliate` (talk, touch, laugh, share)

| Signal | Dir | Latency | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| Oxytocin | ↑ | 0 | +50 % | 5 min | 3.18 | 10 | +422.4 | +2048 | **A** (magnitude) | **the magnitude is not measured.** Light 2005 is correlational: women reporting more frequent partner hugs had higher *baseline* plasma oxytocin, n = 59 — it is not an acute single-hug response [46]. Peripheral oxytocin assays are additionally unreliable: unextracted immunoassays read orders of magnitude higher than validated extracted methods and may not track true oxytocin at all [49] |
| β-endorphin | ↑ | 0 | +100 % | 15 min | 9.55 | 30 | +436.8 | +6554 | **M**, **P** | social laughter triggered endogenous opioid release in thalamus, caudate and anterior insula, measured by PET with [¹¹C]carfentanil, 12 healthy males [48]. This is **central μ-opioid receptor availability, not a plasma level** |
| Cortisol | ↓ | 0 | −20 % | 20 min | 12.73 | 40 | −72.4 | −1638 | **M** (direction) | salivary cortisol responses to the TSST were suppressed by social support from a friend, n = 37 [47] |

**Design note.** The cortisol effect in [47] is a *buffering* of a stressor, not a
baseline drop. Implement it preferably as a multiplier (≈0.6) on any cortisol stimulus
issued while a companion is present, rather than as its own negative pulse.

### 5.8 `Shelter`

**No hormonal stimulus of its own.** `Shelter` acts on the environment: it removes the
agent from the cold/heat stimulus of Section 6.4 and from the light stimulus of
Section 6.3 (fire-lit shelter ≈ a few lux, well below the melatonin ED₅₀, so melatonin
is **not** suppressed by firelight at the intensities in [9][10]).

### 5.9 `Tend` (wound and illness care)

**No validated human hormone time course exists for being the person who tends.**
`Tend` acts on the health counter, not on the endocrine state. Its justification is
demographic rather than endocrine: in a forager population, 678 injuries and illnesses
were documented in 40 individuals, and most living individuals had survived a
temporarily disabling health crisis that would likely have been lethal without
provisioning by others [60]; adult mortality in foragers is high and dominated by
violence and disease [59]. Social integration itself carries a large survival effect
(OR = 1.50 for stronger social relationships, 148 studies, 308 849 participants [58]) —
this belongs in the fitness/health model, **not** as an acute hormonal pulse.

### 5.10 Actions that were removed, and why

| Removed | Reason |
|---|---|
| `WakeUp` | Not a decision. The cortisol awakening response is a consequence of awakening — it is a distinct response to the sleep-wake transition, not a chosen act [5]. Issue it automatically at wake (Section 7.1). |
| `StayAwake` | The logical complement of `Sleep`; it is what the agent does by not choosing `Sleep`. Its physiology is sleep debt (Section 6.2), not an action. |
| `EatTasty` | Differs from `Eat` by a property of the food, not by the act. Model palatability as a parameter of the food item that adds a dopamine pulse, instead of doubling the gene block. |
| `Exercise` | Not a survival goal in itself; the exertion physiology is already carried by `ForageFood`, `FetchWater`, `Travel`, `Flee` and `Fight`. |
| `Touch`, `Talk`, `Laugh`, `Praise` | One affiliative stimulus block in the literature; collapsed into `Affiliate`. |
| `Confront`, `Attack`, `Compete` | One aggressive-confrontation stimulus block; collapsed into `Fight`. |
| `Reject`, `Isolate`, `FollowRoutine` | No published acute human hormonal time course for the *actor*. |
| `Court`, `Mate`, `Breastfeed` | Reproduction and parental care, not adult survival. Reserved for phase 2. |

Gene count: **12 actions × 18 signals = 216 genes**, down from 396 (−45 %).

---

## 6. Environmental and internal-state stimuli

### 6.0 Fixed re-sampling period `T`

Each continuous external factor is re-evaluated every `T` simulated minutes; if the
factor is still present, a **new half-sine is issued** with `π·b = T`, so overlapping
stimuli sum to a plateau. `T` is set from the measured reaction speed of the
governing signal, and is always ≥ 5 min by the resolution rule of Section 3.

| Factor | Governing signal | Measured reaction speed | Source | **T** |
|---|---|---|---|---|
| Acute threat | adrenaline, noradrenaline | seconds; catecholamine t½ 2.2–2.5 min | [23][24] | **5 min** (event-driven) |
| Cold | noradrenaline | already +79 % after **2 min** of immersion; falls ~8 min after rewarming | [32] | **5 min** |
| Light | melatonin | suppression within minutes; 5-h exposures resolve a full dose-response | [9][10] | **5 min** |
| Heat / dehydration | vasopressin | tracks osmolality; osmolality itself moves over 30–60 min | [20][21] | **10 min** |
| Time of day | cortisol, melatonin, testosterone | circadian, hours | [1][40][42] | **10 min** |
| Illness | cortisol, noradrenaline | response measured over a 6-h window | [36] | **30 min** |
| Energy / fat store | leptin | days | [18][19] | **60 min** |
| Menstrual cycle | estradiol, progesterone | days | [54] | **1440 min** |

### 6.1 Sleep pressure (Process S) — not a half-sine

Adenosine is the one signal that must **not** use the half-sine machinery. The
two-process model derives its time constants from the rate of change of EEG slow-wave
power density during regular sleep and during recovery from sleep deprivation [12]:

```
awake:   S(t+h) = 1 − (1 − S(t))·exp(−h/τ_wake)
asleep:  S(t+h) =      S(t) ·exp(−h/τ_sleep)
```

Widely used parameterisation: `τ_wake ≈ 18.2 h`, `τ_sleep ≈ 4.2 h`
(**A** — these exact numbers are the standard parameterisation of the model in [12];
the abstract does not state them, so check them against the paper's Table before
publishing them as measured values).
Map `S ∈ [0,1]` onto the adenosine channel as `H = 32768·(1 + S·FS/100)`.

Two processes, not one: sleep timing in [12] is the interaction of S with a
**circadian threshold**, which is why an agent gets sleepy at a time of day and not
only after N hours awake. Implement both or the agent will nap at noon.

### 6.2 Sleep loss

Issued once per missed sleep opportunity, on the following day.

| Signal | Dir | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|
| Ghrelin | ↑ | **+28 %** | 840 min | 534.76 | 1680 | +385.6 | +6117 | **M** | p < 0.04, 2 days of 4-h bedtimes vs 2 days of 12-h, crossover, 12 healthy men [37] |
| Leptin | ↓ | **−18 %** | 840 min | 534.76 | 1680 | −54.9 | −1966 | **M** | p = 0.04, same study [37]; hunger +24 % (p < 0.01), appetite +23 % |
| Testosterone | ↓ | **−10 %** | 840 min | 534.76 | 1680 | −38.3 | −3277 | **M** | 18.4 ± 3.8 → 16.5 ± 2.8 nmol/L during 08:00–22:00 after 8 nights of 5-h bedtimes, n = 10, p = .049 [38]. Δ% = (16.5−18.4)/18.4 |
| Cortisol | ↑ | +20 % | 600 min | 381.97 | 1200 | — | — | **A** | magnitude not taken from a specific trial; see the fasting row for a sourced HPA elevation |

### 6.3 Light intensity → melatonin

Dose-response is **logistic in log-illuminance**, not linear:

```
suppression(lux) = 1 / (1 + (ED50 / max(lux, 0.01))^n)
melatonin stimulus amplitude  ∝  −suppression(lux)
```

| Parameter | Value | Tag | Source |
|---|---|---|---|
| ED₅₀ | **~100 lux**; nearly all of the change from no response to maximal response occurs between **30 and 300 lux**; a 6.5-h exposure in the early biological night, 23 volunteers | **M** | Zeitzer 2000 [9] |
| ED₅₀ | **24.6 lux** (group fit), individual range **6–350 lux**, CV 26 %; 5-h evening exposures 10–2000 lux, 55 participants aged 18–30 | **M** | Phillips 2019 [10] |
| Phase-delay of melatonin onset | **22 / 77 / 109 min** at 10 / 30 / 50 lux | **M** | Phillips 2019 [10] |
| Recommended model value | **ED₅₀ = 50 lux, n = 1.5** | **A** | compromise between [9] and [10]; individual ED₅₀ can be made a per-agent trait with CV 26 % [10] |

**The two studies disagree by a factor of 4.** This is a real open question in the
literature (different protocols, durations and populations) — pick one, state which,
and do not present the figure as settled.

Illuminance of the simulated environments is a **model assumption (A)** unless you
source a photometric table; the only values anchored by the papers above are the
indoor/evening range 10–2000 lux actually used in [10] and the ~9000 lux "bright light"
condition of [9]. Firelight is far below the ED₅₀ in either paper, so a camp fire should
*not* suppress melatonin appreciably — which contradicts the README table
(Section 9.3).

Light also feeds the serotonin proxy: turnover of serotonin by the brain was lowest in
winter and was **directly related to the prevailing duration of bright sunlight**
(r = 0.294, p = 0.010), internal-jugular sampling in 101 healthy men [53]. **M**, **P** —
this is a brain turnover measure, not a plasma level; model it as a slow (days) drift
of the serotonin baseline, not a pulse.

### 6.4 Ambient temperature

| Stimulus | Signal | Dir | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| `COLD` (cold water 10 °C) | Noradrenaline | ↑ | **+226 %** | 45 min | 28.65 | 90 | +3442.0 | +12343 | **M** | 359 ± 32 → 642 ± 138 pg/mL after only **2 min**, maximum 1171 ± 226 pg/mL at **45 min**, 6 healthy men; falls ~8 min after rewarming begins, before core temperature recovers [32]. Δ% = (1171−359)/359 |
| `COLD_SEVERE` (14 °C, 1 h) | Noradrenaline | ↑ | **+530 %** | 60 min | 38.20 | 120 | +8051.5 | +28945 | **M** | head-out immersion, young men; metabolic rate +350 % [33] |
| `COLD_SEVERE` | Dopamine | ↑ | **+250 %** | 60 min | 38.20 | 120 | +9481.4 | +27307 | **M**, **P** | same study [33] |
| `COLD_SEVERE` | Adrenaline | — | **0** | — | — | — | — | — | **M** | **plasma adrenaline was unchanged** during 14 °C immersion [33]; it was also unchanged during isolated core cooling of −0.7 °C and −1.3 °C [34] |
| `COLD_SEVERE` | Cortisol | — | **0 / ↓** | — | — | — | — | — | **M** | cortisol concentrations *tended to decrease* in cold water [33]; unchanged during core cooling [34] |
| Core cooling | Noradrenaline | ↑ | +400 % at −0.7 °C core, **+700 % at −1.3 °C** | — | — | — | — | — | **M** | i.v. cold saline, awake subjects; O₂ consumption +30 % and +112 % [34]. Use to scale `Δ%` with core temperature deficit |

**Habituation.** The noradrenaline response to repeated cold air (2 h at 10 °C daily
for 11 days, 6 men) was **reduced by days 5 and 10** [35]. If agents live in a cold
biome, add a habituation factor or they will carry a permanent catecholamine load.

### 6.5 Water balance, heat and thirst

Two directly implementable linear laws from hypertonic saline infusion in 10 healthy
volunteers [21] (**M**):

```
plasma AVP (pmol/L) = 0.4 · (P_osm − 285)      r = +0.96, p < 0.001
thirst (cm VAS)     = 0.3 · (P_osm − 281)      r = +0.92, p < 0.001
```

So the osmotic threshold for thirst (281 mosmol/kg) is close to the theoretical
threshold for vasopressin release (285) — thirst is **not** a late alarm, it rises
progressively across the whole range [21]. Use thirst as a continuous drive, not a
trigger.

| Quantity | Value | Tag | Source |
|---|---|---|---|
| `DEHYDRATION` stimulus, vasopressin | +120 % at `T_peak` 30 min, b = 19.10, dur 60, a = +320.6, ΔH = +6554 | **C** from [21] | re-issued every `T` = 10 min while `P_osm > 285` |
| Daily water turnover | measured by ²H in 5604 people, 23 countries, ages 8 days–96 y; depends on body size, composition, activity, athletic status, pregnancy, latitude, altitude, air temperature and humidity — prediction equations in the paper | **M** | Yamada 2022 [55] |
| Adequate total water intake | 3.7 L/day (men), 2.7 L/day (women) | **M** | Sawka 2005 [56] |
| Performance-relevant deficit | **>2 % body mass loss** from water deficit | **M** | ACSM position stand [57] |

### 6.6 Food availability and energy store

| Stimulus | Signal | Dir | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|---|
| `EMPTY_STOMACH` (pre-meal) | Ghrelin | ↑ | **+78 %** | 60 min | 38.20 | 120 | +1153.9 | +17039 | **M** | plasma ghrelin increased **nearly twofold immediately before each meal** and fell to trough within 1 h after eating, 38 samples over 24 h, 10 subjects on a fixed meal schedule [13] |
| `FASTING` (prolonged) | Cortisol | ↑ | **+80 %** | 1440 min | 916.73 | 2880 | +42.7 | +6554 | **M** | 5-day fast raised the 24-h cortisol production rate **1.8-fold** (2504 ± 308 → 4528 ± 488 nmol/L distribution volume, p < 0.006) by increasing secretory burst mass, 8 normal men; the acrophase was also **delayed** from 09:30–13:34 to 11:16–16:12 [6] |
| `FASTING` | Leptin | ↓ | −70 % | 1440 min | 916.73 | 2880 | −213.0 | −7646 | **M** (direction) / **A** (magnitude) | 72-h fast in healthy lean men; the fall in leptin is both necessary and largely sufficient for the starvation-induced changes in the gonadal axis [19] |
| Fat store | Leptin baseline | — | — | — | — | — | — | — | **M** | drive the leptin **baseline** from the energy store: 31.3 ± 24.1 (obese) vs 7.5 ± 9.3 ng/mL (normal weight), r = 0.85 with % body fat, n = 275 [18] |

Habitual meal times: the preprandial ghrelin rise occurred before **each** meal on a
fixed schedule [13], so make the `EMPTY_STOMACH` stimulus anticipatory — issue it
60 min before the agent's learned meal time, not only when the stomach is empty.

Fat as a survival reserve: survival during fasting depends on fat as well as protein
stores [64] — use it as the time-to-death scale for the starvation branch of the death
model.

### 6.7 Illness

| Signal | Dir | Δ% | T_peak | b | dur | a | ΔH | Tag | Source |
|---|---|---|---|---|---|---|---|---|---|
| Cortisol | ↑ | +80 % | 180 min | 114.59 | 360 | +62.6 | +6554 | **M** (direction, window) / **A** (magnitude) | i.v. endotoxin 0.4 ng/kg in 28 healthy volunteers produced a significant cortisol increase, larger in women, measured over 6 h [36] |
| Noradrenaline | ↑ | +60 % | 180 min | 114.59 | 360 | +908.9 | +3277 | **M** (direction) | significant noradrenaline increase after the same challenge, no sex difference [36] |
| Adenosine/S | ↑ | — | — | — | — | — | — | **A** | sickness behaviour includes impaired mood and increased anxiety [36]; sleepiness is plausible but not quantified there |

### 6.8 Menstrual cycle (optional, days-scale)

From daily sampling across the cycle in 20 women aged 20–36 with normal cycles,
synchronised to the LH peak (day 0), medians (5th–95th percentile) [54] (**M**):

| Phase (days vs LH peak) | Estradiol | Progesterone |
|---|---|---|
| Early follicular (−15…−6) | low | 0.64 (0.32–1.59) nmol/L |
| LH peak (day 0) | 671 (482–1425) pmol/L | 2.54 (1.24–4.13) nmol/L |
| Early luteal (+1…+4) | 313 (178–566) pmol/L | 13.67 (3.15–39.65) nmol/L |
| **Mid-luteal (+5…+9)** | — | **36.25 (21.21–54.28) nmol/L** |
| Late luteal (+10…+14) | declining | 13.99 (1.96–49.18) nmol/L |

Implement as two broad baseline curves (estradiol peaking at day 0, progesterone at
~day +7), not as queued stimuli.

---

## 7. Circadian baselines `H₀ᵢ(t)` — computed once per tick, shared by all agents

### 7.1 Cortisol

From cosinor analysis of 33 healthy reference subjects [1] (**M**):

| Parameter | Value |
|---|---|
| Peak | **15.5 µg/dL** (95 % reference range 11.7–20.6) |
| Acrophase | **08:32** (95 % CI 07:59–09:05) |
| Nadir | **<2 µg/dL** (95 % range 1.5–2.5) |
| Time of nadir | **00:18** (95 % CI 23:39–00:58) |
| Quiescent phase (below mesor) | **19:43 – 05:31** |

Underlying structure for reference: diurnal cortisol is a train of secretory bursts
modulated circadianly, and can be written as a single stochastic differential equation
plus measurement error [7]; a deconvolution study in normal men resolved **22 ± 1.4
bursts per 24 h** with a **65 ± 4.0 min** interburst interval [6] (**M**). Summing your
half-sines reproduces exactly this structure — you may add ~20 small random bursts per
day for realism, at negligible cost.

**Cortisol awakening response.** On top of the circadian curve, issue at the moment of
waking: a marked increase over the **first 30–45 min** after awakening [4] (**M**).
It is a genuine response to the sleep-wake transition, distinct from the circadian
morning rise: cortisol and ACTH rose significantly more steeply **after** awakening
than before, in 16 men studied under laboratory conditions [5] (**M**).
**Caveat:** the CAR is highly sensitive to sampling accuracy and requires strict
adherence to the awakening time; the expert consensus guidelines exist precisely
because of this [4].

### 7.2 Melatonin

Use the circadian pacemaker plus the light suppression term of Section 6.3. A
physiologically based plasma/saliva melatonin model with ocular light suppression,
coupled to a model of the circadian pacemaker, is published and can be reproduced [11]
(**M**).

### 7.3 Testosterone

Diurnal variation in 66 men aged 30–80, six visits each [40] (**M**):
testosterone was **20–25 % lower at 16:00 than at 08:00 in men aged 30–40**, falling to
a **10 % difference at age 70**. The sleep-dependent component dominates: testosterone
rose log-linearly across sleep and fell across waking in both night and day sleep,
with only marginal circadian effects, n = 7 [39] (**M**).

Ageing: total testosterone declines **1.6 %/yr** longitudinally within subjects, and
bioavailable testosterone **2–3 %/yr**, in 1156 men followed 7–10 years [41] (**M**).

### 7.4 Ghrelin, prolactin

Ghrelin shows a diurnal rhythm in phase with leptin, rising through the day to a
**zenith at 01:00** and falling to a **nadir at 09:00** [13] (**M**).
Prolactin shows marked diurnal variation with highest values during sleep [42] (**M**).

---

## 8. Computational cost

| Item | Cost |
|---|---|
| Hormonal tick | 18 multiply-adds + saturation per agent per tick |
| Circadian baselines | computed **once per tick for the population** (clock time is global): ~5 cosines total, not per agent |
| Active stimuli | `{int32 a; float inv_b; uint32 t_end;}` = 12 B each; evaluate `sin` from a 1024-entry LUT. Typical load ≤8 active stimuli per agent |
| Light suppression | one logistic per agent per `T` = 5 min, not per tick |
| Memory, parametric | 100 agents × 18 signals × 8 active × 12 B ≈ **173 kB** |
| Memory, current pre-expanded queue | a single `FASTING` stimulus is 2880 `int32` entries; across 17 signals and 100 agents ≈ **19 MB** |
| **Episode of 7 simulated days** | 10 080 ticks × 100 agents × 18 signals ≈ **1.8 × 10⁷ updates**, well under a second in C++ |

So the recommended episode is ~2000× longer than the current 300-second contract and
still cheap. Use the 1-minute tick for the hormonal ODE and the Utility AI; the
decision layer can run at a coarser tick (e.g. every 5 min) if profiling demands it,
since actions last minutes to hours.

---

## 9. Corrections to the README's generated stimulus table

The table in the README was produced by a generative model. Three of its rows are
contradicted by the literature.

### 9.1 "Comer → serotonin(0.3, horas, +)"
**Not supported.** There is no human evidence for a multi-hour plasma serotonin rise
after eating, and plasma serotonin would not index brain serotonin in any case
(>95 % is platelet and gut). The one sourced human link between an environmental
input and brain serotonin turnover is **sunlight**, not food [53]. **Remove this row.**

### 9.2 "Vencer competição → testosterone(1, horas, +)"
**Overstated.** Meta-analysis of 60 effect sizes and >2500 participants: winners vs
losers **D = 0.20**, highly heterogeneous; **D = 0.08** in laboratory studies,
**D = −0.04** in women [31]. A "strength 1, hours" testosterone surge is far larger
than the evidence supports. Use ±5 % as in Section 5.6, and treat the effect as
context-dependent rather than reliable.

### 9.3 "Luz de fogueira → melatonin(0.3, enquanto exposto, −)"
**Questionable.** Melatonin suppression has an ED₅₀ of 24.6 lux [10] to ~100 lux [9];
nearly all the response occurs between 30 and 300 lux [9]. Firelight at a camp distance
is well below that range, so the suppression term should be ≈0, not 0.3.

### 9.4 "Frio súbito → adrenaline(0.5, minutos, +)"
**Contradicted.** Plasma adrenaline was **unchanged** during 1 h of 14 °C immersion
[33] and during isolated core cooling of up to −1.3 °C [34], while noradrenaline rose
+530 % and +700 % respectively. Cold is a **noradrenaline** stimulus. Cortisol also did
not rise — it tended to fall [33]. Fixed in Section 6.4.

### 9.5 "Isolamento social → cortisol(0.5, enquanto isolado, +)"
**Not supported as an acute pulse.** No validated acute human cortisol time course for
social isolation was found. What is well established is a *mortality* association:
OR = 1.50 for stronger social relationships across 148 studies and 308 849 participants
[58]. Model isolation in the health/fitness layer, not as an endocrine stimulus.

### 9.6 Open caveats to keep visible in any write-up

1. **Peripheral oxytocin assays are unreliable** — unextracted immunoassays disagree
   with validated extracted methods; all oxytocin magnitudes here are qualitative [49].
2. **Dopamine and serotonin are proxies**, not plasma measurements. The dopamine
   reward-prediction-error signal is a sub-second midbrain burst in primates [52]; it
   cannot be resolved at a 1-minute tick and is not a plasma phenomenon.
3. **The β-endorphin response to laughter is central (PET), not plasma** [48].
4. **The CAR is sampling-sensitive** [4].
5. **The light ED₅₀ disagreement (24.6 vs ~100 lux) is unresolved** [9][10].

---

## 10. References

Metadata retrieved from **PubMed** (U.S. National Library of Medicine).

1. Debono M, Ghobadi C, Rostami-Hodjegan A, et al. Modified-release hydrocortisone to provide circadian cortisol profiles. *J Clin Endocrinol Metab* 2009;94:1548–54. PMID 19223520. doi:10.1210/jc.2008-2380
2. Weitzman ED, Zimmerman JC, Czeisler CA, Ronda J. Cortisol secretion is inhibited during sleep in normal man. *J Clin Endocrinol Metab* 1983;56:352–8. PMID 6822642. doi:10.1210/jcem-56-2-352
3. Weitzman ED, Fukushima D, Nogeire C, et al. Twenty-four hour pattern of the episodic secretion of cortisol in normal subjects. *J Clin Endocrinol Metab* 1971;33:14–22. PMID 4326799. doi:10.1210/jcem-33-1-14
4. Stalder T, Kirschbaum C, Kudielka BM, et al. Assessment of the cortisol awakening response: expert consensus guidelines. *Psychoneuroendocrinology* 2016;63:414–32. PMID 26563991. doi:10.1016/j.psyneuen.2015.10.010
5. Wilhelm I, Born J, Kudielka BM, Schlotz W, Wüst S. Is the cortisol awakening rise a response to awakening? *Psychoneuroendocrinology* 2007;32:358–66. PMID 17408865. doi:10.1016/j.psyneuen.2007.01.008
6. Bergendahl M, Vance ML, Iranmanesh A, Thorner MO, Veldhuis JD. Fasting as a metabolic stress paradigm selectively amplifies cortisol secretory burst mass and delays the time of maximal nyctohemeral cortisol concentrations in healthy men. *J Clin Endocrinol Metab* 1996;81:692–9. PMID 8636290. doi:10.1210/jcem.81.2.8636290
7. Brown EN, Meehan PM, Dempster AP. A stochastic differential equation model of diurnal cortisol patterns. *Am J Physiol Endocrinol Metab* 2001;280:E450–61. PMID 11171600. doi:10.1152/ajpendo.2001.280.3.E450
8. Andersen LPH, Werner MU, Rosenkilde MM, et al. Pharmacokinetics of oral and intravenous melatonin in healthy volunteers. *BMC Pharmacol Toxicol* 2016;17:8. PMID 26893170. doi:10.1186/s40360-016-0052-2
9. Zeitzer JM, Dijk DJ, Kronauer R, Brown E, Czeisler C. Sensitivity of the human circadian pacemaker to nocturnal light: melatonin phase resetting and suppression. *J Physiol* 2000;526:695–702. PMID 10922269. doi:10.1111/j.1469-7793.2000.00695.x
10. Phillips AJK, Vidafar P, Burns AC, et al. High sensitivity and interindividual variability in the response of the human circadian system to evening light. *Proc Natl Acad Sci USA* 2019;116:12019–24. PMID 31138694. doi:10.1073/pnas.1901824116
11. St Hilaire MA, Gronfier C, Zeitzer JM, Klerman EB. A physiologically based mathematical model of melatonin including ocular light suppression and interactions with the circadian pacemaker. *J Pineal Res* 2007;43:294–304. PMID 17803528. doi:10.1111/j.1600-079X.2007.00477.x
12. Daan S, Beersma DG, Borbély AA. Timing of human sleep: recovery process gated by a circadian pacemaker. *Am J Physiol* 1984;246:R161–83. PMID 6696142. doi:10.1152/ajpregu.1984.246.2.R161
13. Cummings DE, Purnell JQ, Frayo RS, et al. A preprandial rise in plasma ghrelin levels suggests a role in meal initiation in humans. *Diabetes* 2001;50:1714–9. PMID 11473029. doi:10.2337/diabetes.50.8.1714
14. Callahan HS, Cummings DE, Pepe MS, et al. Postprandial suppression of plasma ghrelin level is proportional to ingested caloric load but does not predict intermeal interval in humans. *J Clin Endocrinol Metab* 2004;89:1319–24. PMID 15001628. doi:10.1210/jc.2003-031267
15. Akamizu T, Takaya K, Irako T, et al. Pharmacokinetics, safety, and endocrine and appetite effects of ghrelin administration in young healthy subjects. *Eur J Endocrinol* 2004;150:447–55. PMID 15080773. doi:10.1530/eje.0.1500447
16. Taylor R, Magnusson I, Rothman DL, et al. Direct assessment of liver glycogen storage by ¹³C NMR spectroscopy and regulation of glucose homeostasis after a mixed meal in normal subjects. *J Clin Invest* 1996;97:126–32. PMID 8550823. doi:10.1172/JCI118379
17. Klein S, Coppack SW, Mohamed-Ali V, Landt M. Adipose tissue leptin production and plasma leptin kinetics in humans. *Diabetes* 1996;45:984–7. PMID 8666153. doi:10.2337/diab.45.7.984
18. Considine RV, Sinha MK, Heiman ML, et al. Serum immunoreactive-leptin concentrations in normal-weight and obese humans. *N Engl J Med* 1996;334:292–5. PMID 8532024. doi:10.1056/NEJM199602013340503
19. Chan JL, Heist K, DePaoli AM, Veldhuis JD, Mantzoros CS. The role of falling leptin levels in the neuroendocrine and metabolic adaptation to short-term starvation in healthy men. *J Clin Invest* 2003;111:1409–21. PMID 12727933. doi:10.1172/JCI17490
20. Geelen G, Keil LC, Kravik SE, et al. Inhibition of plasma vasopressin after drinking in dehydrated humans. *Am J Physiol* 1984;247:R968–71. PMID 6507654. doi:10.1152/ajpregu.1984.247.6.R968
21. Thompson CJ, Bland J, Burd J, Baylis PH. The osmotic thresholds for thirst and vasopressin release are similar in healthy man. *Clin Sci (Lond)* 1986;71:651–6. PMID 3791867. doi:10.1042/cs0710651
22. Baumann G, Dingman JF. Distribution, blood transport, and degradation of antidiuretic hormone in man. *J Clin Invest* 1976;57:1109–16. PMID 1262458. doi:10.1172/JCI108377
23. Galbo H, Holst JJ, Christensen NJ. Glucagon and plasma catecholamine responses to graded and prolonged exercise in man. *J Appl Physiol* 1975;38:70–6. PMID 1110246. doi:10.1152/jappl.1975.38.1.70
24. Zouhal H, Jacob C, Delamarche P, Gratas-Delamarche A. Catecholamines and the effects of exercise, training and gender. *Sports Med* 2008;38:401–23. PMID 18416594. doi:10.2165/00007256-200838050-00004
25. Hill EE, Zack E, Battaglini C, et al. Exercise and circulating cortisol levels: the intensity threshold effect. *J Endocrinol Invest* 2008;31:587–91. PMID 18787373. doi:10.1007/BF03345606
26. Goldfarb AH, Hatfield BD, Armstrong D, Potts J. Plasma beta-endorphin concentration: response to intensity and duration of exercise. *Med Sci Sports Exerc* 1990;22:241–4. PMID 2141380
27. Foley KM, Kourides IA, Inturrisi CE, et al. β-Endorphin: analgesic and hormonal effects in humans. *Proc Natl Acad Sci USA* 1979;76:5377–81. PMID 291954. doi:10.1073/pnas.76.10.5377
28. Kirschbaum C, Pirke KM, Hellhammer DH. The 'Trier Social Stress Test' — a tool for investigating psychobiological stress responses in a laboratory setting. *Neuropsychobiology* 1993;28:76–81. PMID 8255414. doi:10.1159/000119004
29. Chatterton RT Jr, Vogelsong KM, Lu YC, Hudgens GA. Hormonal responses to psychological stress in men preparing for skydiving. *J Clin Endocrinol Metab* 1997;82:2503–9. PMID 9253325. doi:10.1210/jcem.82.8.4133
30. Kraemer WJ, Fry AC, Rubin MR, et al. Physiological and performance responses to tournament wrestling. *Med Sci Sports Exerc* 2001;33:1367–78. PMID 11474340. doi:10.1097/00005768-200108000-00019
31. Geniole SN, Bird BM, Ruddick EL, Carré JM. Effects of competition outcome on testosterone concentrations in humans: an updated meta-analysis. *Horm Behav* 2017;92:37–50. PMID 27720891. doi:10.1016/j.yhbeh.2016.10.002
32. Johnson DG, Hayward JS, Jacobs TP, et al. Plasma norepinephrine responses of man in cold water. *J Appl Physiol Respir Environ Exerc Physiol* 1977;43:216–20. PMID 911386. doi:10.1152/jappl.1977.43.2.216
33. Šrámek P, Šimečková M, Janský L, Šavlíková J, Vybíral S. Human physiological responses to immersion into water of different temperatures. *Eur J Appl Physiol* 2000;81:436–42. PMID 10751106. doi:10.1007/s004210050065
34. Frank SM, Higgins MS, Fleisher LA, et al. Adrenergic, respiratory, and cardiovascular effects of core cooling in humans. *Am J Physiol* 1997;272:R557–62. PMID 9124478. doi:10.1152/ajpregu.1997.272.2.R557
35. Leppäluoto J, Korhonen I, Hassi J. Habituation of thermal sensations, skin temperatures, and norepinephrine in men exposed to cold air. *J Appl Physiol* 2001;90:1211–8. PMID 11247916. doi:10.1152/jappl.2001.90.4.1211
36. Engler H, Benson S, Wegner A, et al. Men and women differ in inflammatory and neuroendocrine responses to endotoxin but not in the severity of sickness symptoms. *Brain Behav Immun* 2016;52:18–26. PMID 26291403. doi:10.1016/j.bbi.2015.08.013
37. Spiegel K, Tasali E, Penev P, Van Cauter E. Brief communication: sleep curtailment in healthy young men is associated with decreased leptin levels, elevated ghrelin levels, and increased hunger and appetite. *Ann Intern Med* 2004;141:846–50. PMID 15583226. doi:10.7326/0003-4819-141-11-200412070-00008
38. Leproult R, Van Cauter E. Effect of 1 week of sleep restriction on testosterone levels in young healthy men. *JAMA* 2011;305:2173–4. PMID 21632481. doi:10.1001/jama.2011.710
39. Axelsson J, Ingre M, Åkerstedt T, Holmbäck U. Effects of acutely displaced sleep on testosterone. *J Clin Endocrinol Metab* 2005;90:4530–5. PMID 15914523. doi:10.1210/jc.2005-0520
40. Brambilla DJ, Matsumoto AM, Araujo AB, McKinlay JB. The effect of diurnal variation on clinical measurement of serum testosterone and other sex hormone levels in men. *J Clin Endocrinol Metab* 2009;94:907–13. PMID 19088162. doi:10.1210/jc.2008-1902
41. Feldman HA, Longcope C, Derby CA, et al. Age trends in the level of serum testosterone and other hormones in middle-aged men: longitudinal results from the Massachusetts Male Aging Study. *J Clin Endocrinol Metab* 2002;87:589–98. PMID 11836290. doi:10.1210/jcem.87.2.8201
42. Sassin JF, Frantz AG, Weitzman ED, Kapen S. Human prolactin: 24-hour pattern with increased release during sleep. *Science* 1972;177:1205–7. PMID 5057627. doi:10.1126/science.177.4055.1205
43. Molitch ME, Raiti S, Baumann G, Belknap S, Reichlin S. Pharmacokinetic studies of highly purified human prolactin in normal human subjects. *J Clin Endocrinol Metab* 1987;65:299–304. PMID 3597709. doi:10.1210/jcem-65-2-299
44. Johnston JM, Amico JA. A prospective longitudinal study of the release of oxytocin and prolactin in response to infant suckling in long term lactation. *J Clin Endocrinol Metab* 1986;62:653–7. PMID 3949949. doi:10.1210/jcem-62-4-653
45. Dawood MY, Ylikorkala O, Trivedi D, Gupta R. Oxytocin levels and disappearance rate and plasma FSH and LH after oxytocin infusion in men. *J Clin Endocrinol Metab* 1980;50:397–400. PMID 7354123. doi:10.1210/jcem-50-2-397
46. Light KC, Grewen KM, Amico JA. More frequent partner hugs and higher oxytocin levels are linked to lower blood pressure and heart rate in premenopausal women. *Biol Psychol* 2005;69:5–21. PMID 15740822. doi:10.1016/j.biopsycho.2004.11.002
47. Heinrichs M, Baumgartner T, Kirschbaum C, Ehlert U. Social support and oxytocin interact to suppress cortisol and subjective responses to psychosocial stress. *Biol Psychiatry* 2003;54:1389–98. PMID 14675803. doi:10.1016/s0006-3223(03)00465-7
48. Manninen S, Tuominen L, Dunbar RI, et al. Social laughter triggers endogenous opioid release in humans. *J Neurosci* 2017;37:6125–31. PMID 28536272. doi:10.1523/JNEUROSCI.0688-16.2017
49. McCullough ME, Churchland PS, Mendez AJ. Problems with measuring peripheral oxytocin: can the data on oxytocin and human behavior be trusted? *Neurosci Biobehav Rev* 2013;37:1485–92. PMID 23665533. doi:10.1016/j.neubiorev.2013.04.018
50. Krüger TH, Haake P, Haverkamp J, et al. Specificity of the neuroendocrine response to orgasm during sexual arousal in men. *J Endocrinol* 2003;177:57–64. PMID 12697037. doi:10.1677/joe.0.1770057
51. Exton MS, Krüger TH, Bursch N, et al. Coitus-induced orgasm stimulates prolactin secretion in healthy subjects. *Psychoneuroendocrinology* 2001;26:287–94. PMID 11166491. doi:10.1016/s0306-4530(00)00053-6
52. Schultz W, Dayan P, Montague PR. A neural substrate of prediction and reward. *Science* 1997;275:1593–9. PMID 9054347. doi:10.1126/science.275.5306.1593
53. Lambert GW, Reid C, Kaye DM, Jennings GL, Esler MD. Effect of sunlight and season on serotonin turnover in the brain. *Lancet* 2002;360:1840–2. PMID 12480364. doi:10.1016/s0140-6736(02)11737-5
54. Stricker R, Eberhart R, Chevailler MC, et al. Establishment of detailed reference values for LH, FSH, estradiol, and progesterone during different phases of the menstrual cycle on the Abbott ARCHITECT analyzer. *Clin Chem Lab Med* 2006;44:883–7. PMID 16776638. doi:10.1515/CCLM.2006.160
55. Yamada Y, Zhang X, Henderson MET, et al. Variation in human water turnover associated with environmental and lifestyle factors. *Science* 2022;378:909–15. PMID 36423296. doi:10.1126/science.abm8668
56. Sawka MN, Cheuvront SN, Carter R. Human water needs. *Nutr Rev* 2005;63:S30–9. PMID 16028570. doi:10.1111/j.1753-4887.2005.tb00152.x
57. American College of Sports Medicine. Position stand: exercise and fluid replacement. *Med Sci Sports Exerc* 2007;39:377–90. PMID 17277604. doi:10.1249/mss.0b013e31802ca597
58. Holt-Lunstad J, Smith TB, Layton JB. Social relationships and mortality risk: a meta-analytic review. *PLoS Med* 2010;7:e1000316. PMID 20668659. doi:10.1371/journal.pmed.1000316
59. Hill K, Hurtado AM, Walker RS. High adult mortality among Hiwi hunter-gatherers: implications for human evolution. *J Hum Evol* 2007;52:443–54. PMID 17289113. doi:10.1016/j.jhevol.2006.11.003
60. Sugiyama LS. Illness, injury, and disability among Shiwiar forager-horticulturalists. *Am J Phys Anthropol* 2004;123:371–89. PMID 15022365. doi:10.1002/ajpa.10325
61. Raichlen DA, Pontzer H, Harris JA, et al. Physical activity patterns and biomarkers of cardiovascular disease risk in hunter-gatherers. *Am J Hum Biol* 2017;29:e22919. PMID 27723159. doi:10.1002/ajhb.22919
62. Bergman RN, Ider YZ, Bowden CR, Cobelli C. Quantitative estimation of insulin sensitivity. *Am J Physiol* 1979;236:E667–77. PMID 443421. doi:10.1152/ajpendo.1979.236.6.E667
63. Duckworth WC, Bennett RG, Hamel FG. Insulin degradation: progress and potential. *Endocr Rev* 1998;19:608–24. PMID 9793760. doi:10.1210/edrv.19.5.0349
64. Leiter LA, Marliss EB. Survival during fasting may depend on fat as well as protein stores. *JAMA* 1982;248:2306–7. PMID 7131684
65. Hampton SM, Morgan LM, Lawrence N, et al. Postprandial hormone and metabolic responses in simulated shift work. *J Endocrinol* 1996;151:259–67. PMID 8958786. doi:10.1677/joe.0.1510259
66. Hilsted J, Christensen NJ. Plasma adrenaline kinetics in Type 1 (insulin-dependent) diabetic patients with and without autonomic neuropathy. *Diabetologia* 1989;32:810–3. doi:10.1007/BF00264912 — initial plasma disappearance t½ 2.2 min in subjects without neuropathy. **Verify this one against the paper**: it is the only kinetic value here taken from an abstract retrieved by web search rather than from PubMed metadata.

---

## 11. What is still missing

1. **Actor-side social physiology.** No human endocrine time course exists for being
   the one who praises, rejects, isolates or attacks. These are modelling assumptions
   in any simulation, including this one.
2. **`Tend` and `Shelter`** have no endocrine parameters at all — by design.
3. **Insulin half-life and the glucose/insulin pair** are the weakest links in
   Section 2. If the glucose branch matters for the death model, replace the
   single-exponential glucose channel with the minimal model of Bergman 1979 [62],
   which is four parameters and still cheap.
4. **Firelight, moonlight and indoor illuminance values** are assumptions; only the
   10–2000 lux and ~9000 lux conditions actually used in [10] and [9] are sourced.
5. **`τ_wake = 18.2 h` and `τ_sleep = 4.2 h`** are the standard parameterisation of
   [12] but were not confirmed from the paper's own text here.
