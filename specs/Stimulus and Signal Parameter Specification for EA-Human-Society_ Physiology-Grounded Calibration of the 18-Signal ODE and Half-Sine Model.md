# Stimulus & Signal Parameter Specification for EA-Human-Society

**Physiology-grounded parameters for the 18-signal ODE and the half-sine stimulus model**

Version 1.0 · Prepared as an engineering/medical specification for `AriiiAlves/EA-Human-Society`

---

## TL;DR

- This document supplies, for the repository's 18 hormonal signals and 22 internal actions plus the passive, internal-state and environmental stimuli, the four numbers your half-sine needs — **direction, latency to onset, time-to-peak (or nadir), total duration to baseline, and magnitude** — each tagged as MEASURED in humans, DERIVED, ANIMAL-ONLY or MODELLING ASSUMPTION, with a named source (authors, year, journal, PMID/DOI). Calibrate `a` (amplitude, signed) and `b` (so total duration = π·b and peak at π·b/2) directly from the "time-to-peak" and "duration" columns.
- The single most important correction to the README table: **most endocrine stimuli are minutes-to-an-hour events, not multi-hour ones**. Eating does not raise serotonin for hours, winning raises testosterone only slightly and heterogeneously — a meta-analysis of 60 effect sizes and >2500 participants (Geniole et al. 2017, *Horm Behav* 92:37, PMID 27720891) found "winners of a competition demonstrated a larger increase in testosterone concentrations relative to losers (D=0.20)—an effect that was highly heterogeneous... outside the lab (D=0.43); for studies conducted in the lab... relatively weak (D=0.08), and only found in studies of men (D=0.15; in women: D=−0.04)" — and acute isolation does not have a validated cortisol time course; the literature contradicts the generative-model table, and this spec flags each case.
- For the environment, the evidence supports **per-factor fixed re-sampling intervals**: melatonin suppression by light reacts within minutes (re-sample light every 1–5 min), vasopressin tracks osmolality over minutes-to-tens-of-minutes (re-sample 5–10 min), cold raises noradrenaline over minutes (re-sample 1–5 min), while the circadian time-of-day drive changes slowly (re-sample 5–15 min). Dopamine/serotonin "levels" in this model are proxies only — plasma does not index brain transmission.

---

## 1. How to map physiology onto your half-sine + Euler ODE

Your engine integrates, per signal H:

```
H'(t) = -(H - H0) + Σ stimuli          (decay rate currently = 1 per time unit, all hormones)
H[n+1] = H[n] + E[n] + (H0 - H[n])*step
E(t)   = a * sin((t - t0)/b),   t0 ≤ t ≤ t0 + b*π   (one half sine; peak at t0 + b*π/2)
```

**Calibration recipe (apply per stimulus × signal):**

1. **Direction** → sign of `a` (positive = rise, negative = fall/suppression).
2. **Latency to onset** → set `t0 = t_event + latency`.
3. **Time-from-onset-to-peak** → because a half sine peaks at `π·b/2`, set `b = 2·(time_to_peak)/π`. Total modelled duration is then `π·b = 2·(time_to_peak)`. If the *measured* total duration differs from twice the time-to-peak (asymmetric response — the usual case), prefer matching **time-to-peak for fast-signalling** stimuli and **total duration** for slow ones, or split into two half-sines (rise + decay).
4. **Magnitude** → choose `a` so the integrated peak deviation equals the measured percent/fold change applied to that signal's baseline `H0`.

**Important structural caveats about the current model (MODELLING ASSUMPTION):**

- A uniform decay rate of 1 per time unit is **not physiological**. Half-lives across these 18 signals span ~2 min (catecholamines) to hours (leptin, thyroid-like slow signals). The decay term should ideally be signal-specific: replace the `1` with `k_i = ln(2)/t½_i` in consistent time units. Section 5 gives per-signal half-lives to do this.
- Sleep pressure (adenosine/Process S) is **not** a half-sine pulse; it is a saturating exponential (two-process model, Section 6). Model it separately from event-driven hormones.
- "Overlap by addition" is a reasonable first approximation but real endocrine axes have negative feedback (e.g., insulin↔glucose, cortisol↔ACTH). Treat additive superposition as an approximation.

---

## 2. Signal baselines, ranges and elimination half-lives (the decay constants)

Values below set each signal's `H0`, physiological min/max, and the recommended decay constant `k = ln2/t½`. Unless noted MEASURED, treat half-lives as standard textbook/pharmacokinetic values (Williams Textbook of Endocrinology, Melmed et al. 14th ed., 2020; Guyton & Hall Textbook of Medical Physiology, Hall 2020) and spot-check before publication.

| Signal | Adult baseline (H0) | Physiological range | Plasma t½ (decay) | Label / source |
|---|---|---|---|---|
| Cortisol | 08:00 ~140–690 nmol/L (5–25 µg/dL); midnight <140 | nadir <50 nmol/L → peak ~700 | ~60–90 min (≈80 min model median) | MEASURED; Brown, Meehan & Dempster 2001, *Am J Physiol Endocrinol Metab* 280:E450, PMID 11171600 |
| Melatonin | daytime <10 pg/mL; night peak 60–200 pg/mL | <5 → ~200 pg/mL | ~20–45 min (biexponential) | MEASURED; Brown et al. melatonin model; St Hilaire et al. 2007, *J Pineal Res* 43:294, PMID 17803528 |
| Adenosine / Process S | n/a (sleep-pressure proxy, 0–1) | 0–1 normalised | rise τ≈18.2 h, decay τ≈4.2 h | MEASURED (SWA); Daan, Beersma & Borbély 1984, *Am J Physiol* 246:R161 |
| Ghrelin (acyl) | fasting ~20–100 pg/mL (total ~500–1000) | postprandial trough → preprandial peak | acyl ~9–13 min; total ~27–35 min | MEASURED; Akamizu et al. 2004, *Eur J Endocrinol* 150:447 |
| Glucose | fasting 3.9–5.5 mmol/L (70–99 mg/dL) | ~3.5 → ~8–9 postprandial | n/a (clamped by insulin) | MEASURED; standard clinical range |
| Insulin | fasting 15–150 pmol/L (2–25 µIU/mL) | up to ~600 pmol/L postprandial | ~4–6 min | MEASURED; standard PK |
| Leptin | ~1–15 ng/mL (∝ fat mass) | higher in women; nocturnal peak | ~25–30 min | DERIVED; Klein et al. 1996, *Diabetes* 45:984 |
| Vasopressin (AVP) | ~1–5 pg/mL | ~0.5 → >20 pg/mL (hypovolaemia) | ~10–20 min | MEASURED textbook; Robertson osmoregulation work |
| Adrenaline | supine <50–100 pg/mL (<0.3–0.5 nmol/L) | up to >20× in max exercise | ~2–3 min | MEASURED; Esler tracer-kinetics |
| Noradrenaline | supine 70–750 pg/mL (0.4–4.4 nmol/L) | ~2× on standing; >5× cold/exercise | ~2–2.5 min | MEASURED; Esler tracer-kinetics |
| Dopamine | free plasma <30 pg/mL (<0.2 nmol/L) | **PROXY ONLY — plasma ≠ brain** | free ~1–3 min | ANIMAL/PROXY; Goldstein et al. 1999 |
| Testosterone | men 8.6–29 nmol/L (250–830 ng/dL); women 0.3–2.4 | diurnal; see Section 8 | total ~10–100 min | MEASURED; standard range |
| Estradiol | men 40–160 pmol/L; women cycle-dependent (Sec. 8) | follicular ~150 → periovulatory ~900 pmol/L | IV kinetic ~13–30 min | MEASURED; Stricker et al. 2006, *Clin Chem Lab Med* 44:883, PMID 16776638 |
| Progesterone | follicular <2–3 nmol/L; mid-luteal ~36 nmol/L | see Section 8 | ~5–20 min | MEASURED; Stricker et al. 2006, PMID 16776638 |
| Oxytocin | assay-dependent: ~1–10 pg/mL (extracted RIA) | **unextracted EIA 10–100× higher — unreliable** | plasma ~3–5 min | MEASURED + CAVEAT; McCullough, Churchland & Mendez 2013, *Neurosci Biobehav Rev* 37:1485 |
| Prolactin | men 2–18 ng/mL; women 3–30 ng/mL | nocturnal/sleep rise; ×2+ postpartum suckling | ~20–50 min | MEASURED; standard range |
| Serotonin | free plasma ~1–5 nmol/L; whole-blood 0.3–1.5 µmol/L | **PROXY ONLY — >95% platelet/gut** | free: minutes (lung/liver MAO) | ANIMAL/PROXY; plasma ≠ brain |
| Endorphin (β-endorphin) | ~1–10 pmol/L (≈5–40 pg/mL), AM peak | co-secreted with ACTH | plasma ~20–37 min | DERIVED; Foley et al. 1979, *PNAS* |

**Dopamine/serotonin/noradrenaline/endorphin "brain vs blood" caveat (CONTROVERSY):** Dopamine and serotonin do not cross the blood–brain barrier, and peripheral levels do not index central neurotransmission. In this simulation, "dopamine" and "serotonin" should be read as **reward/mood proxies**, calibrated from *behavioural/PET* timing (e.g., reward-prediction-error dopamine phasic bursts of ~100–500 ms in primate VTA; Schultz, Dayan & Montague 1997, *Science* 275:1593, PMID 9054347), not from plasma assays. The same caution applies to β-endorphin (central μ-opioid release measured by PET, e.g., laughter) versus plasma β-endorphin.

---

## 3. OWN ACTIONS — stimulus × signal parameters (all 22)

Format for each: **direction · latency · time-to-peak(or nadir) · total duration · magnitude · label/source.** Where no human time course exists, it is stated plainly.

### 3.1 Wake up
- **Cortisol (CAR):** ↑ · latency ~0 min (begins at awakening) · peak **30–45 min** post-awakening · duration ~60 min (returns toward diurnal decline) · magnitude **+38–75% (avg ~50%), up to +156%**\[1\] over wake value. MEASURED; Stalder et al. 2016, *Psychoneuroendocrinology* 72:67, PMID 26657641; Clow et al. 2004. **CONTROVERSY:** CAR magnitude/validity is sampling-sensitive; requires strict wake-time adherence. Flag as an area of debate.
- **Melatonin offset:** ↓ · falls through late night, reaching daytime baseline shortly after wake in light · nadir within ~30–60 min of light exposure. MEASURED; St Hilaire et al. 2007, PMID 17803528.

### 3.2 Sleep
- **Adenosine/Process S:** ↓ · exponential decay during sleep, τ ≈ **4.2 h** (not a half-sine). MEASURED (SWA); Daan, Beersma & Borbély 1984.
- **Testosterone:** ↑ · rises with sleep onset, peaks at/around waking (sleep-dependent). MEASURED; diurnal T literature (Sec. 8).
- **Cortisol:** ↓ suppressed in first half of night, nadir around sleep onset/midnight. MEASURED.
- **Prolactin:** ↑ · sleep-onset rise, peak in mid-sleep. MEASURED.

### 3.3 Stay awake / sleep deprivation
- **Cortisol:** ↑ (evening elevation after sleep loss). MEASURED; Leproult/Van Cauter metabolic work.
- **Ghrelin:** ↑ **+28%** after 2 nights of 4 h. MEASURED; Spiegel et al. 2004, *Ann Intern Med* 141:846, PMID 15583226.
- **Leptin:** ↓ **−18%**. MEASURED; Spiegel et al. 2004, PMID 15583226.
- **Testosterone:** ↓ **−10–15%** after 1 week of 5-h nights. MEASURED; Leproult & Van Cauter 2011, *JAMA* 305:2173, PMID 21632481.
- **Adenosine/Process S:** ↑ accumulates with rise-time τ ≈ **18.2 h**. MEASURED; Daan et al. 1984.

### 3.4 Eat a mixed meal
- **Ghrelin:** ↓ · nadir **within 60 min** (preprandial rise +~78%, then suppressed to trough).\[2\] MEASURED; Cummings et al. 2001, *Diabetes* 50:1714, PMID 11473029.
- **Glucose:** ↑ · peak ~30–60 min · back to baseline ~2–3 h. MEASURED; standard OGTT.
- **Insulin:** ↑ · peak ~30–60 min · baseline ~2–3 h. MEASURED.
- **Leptin:** ↑ slow postprandial/diurnal rise over hours. MEASURED; Cummings et al. 2001.
- **Cortisol:** small food-related response (variable). MEASURED (weak).
- **Serotonin:** **CONTROVERSY/CORRECTION** — the README claim that eating raises serotonin "for hours" is not supported by plasma serotonin data; any effect is a gut/platelet proxy, not brain serotonin. Flag as unsupported; do not model multi-hour serotonin rise.

### 3.5 Eat very tasty food (hedonic)
- **Dopamine:** ↑ phasic reward signal (sub-second bursts centrally; PET shows striatal DA release to palatable food). PROXY; model as short reward pulse. Schultz et al. 1997, PMID 9054347. Not a plasma measurement.

### 3.6 Drink water
- **Vasopressin:** ↓ · **fast pre-absorptive (oropharyngeal) drop within 3 min,\[3\] maximal ~15 min**, before any osmolality change (fall e.g. from 6.3→3.5 pmol/L). MEASURED; Geelen et al. 1984, *Am J Physiol* 247:R968; Thompson et al. 1986, *Am J Physiol* 251:R1138.

### 3.7 Exercise — moderate
- **Adrenaline:** ↑ onset within minutes; rises with intensity. MEASURED; Zouhal et al. 2008, *Sports Med* 38:401, PMID 18416594.
- **Noradrenaline:** ↑ earlier/faster than adrenaline; rises exponentially with intensity (e.g., 0.2 → 2–3 ng/mL). MEASURED; Zouhal et al. 2008, PMID 18416594.
- **Cortisol:** ↑ at higher intensity; modest at moderate. MEASURED.
- **β-endorphin:** ↑ with sustained/intense exercise. DERIVED.
- **Glucose/Insulin:** glucose stable/↑, insulin ↓ during exercise. MEASURED.
- **Vasopressin:** ↑ with exertion/osmotic/volume shift. MEASURED.

### 3.8 Exercise — intense
- **Catecholamines:** ↑ **1.5× to >20× basal** depending on intensity/duration; NA exponential with intensity. MEASURED; Zouhal et al. 2008, PMID 18416594.
- **Cortisol, prolactin, β-endorphin, testosterone (acute transient ↑):** MEASURED/DERIVED. Decay within tens of minutes post-exercise (catecholamines t½ ~2 min → fast return).

### 3.9 Follow routine
- No acute endocrine pulse; models as anticipatory conditioning (e.g., habitual-meal ghrelin, Section 7). MODELLING ASSUMPTION.

### 3.10 Breastfeed
- **Oxytocin:** ↑ **pulsatile**, 3–4 pulses within first 10 min of suckling; onset seconds-to-minutes. MEASURED; Johnston & Amico 1986, *J Clin Endocrinol Metab* 62:653, PMID 3949949.\[4\] **CAVEAT:** peripheral OT assay reliability (McCullough et al. 2013).
- **Prolactin:** ↑ · peak **~15–45 min** after suckling onset; roughly doubles; elevated ~30+ min. MEASURED; Johnston & Amico 1986, PMID 3949949;\[5\] Noel et al. 1974.
- **Estradiol:** low during lactational amenorrhoea. MEASURED.

### 3.11 Touch / hug / massage
- **Oxytocin:** ↑ (correlational: more frequent partner hugs → higher baseline OT). MEASURED but correlational; Light, Grewen & Amico 2005, *Biol Psychol* 69:5, PMID 15740822. **CAVEAT:** assay reliability; abstract reports baseline association, not a validated single-hug acute rise.
- **Cortisol:** ↓ (stress-buffering). DERIVED.

### 3.12 Positive talk / social support
- **Oxytocin:** ↑ (weak/variable). DERIVED + CAVEAT.
- **Cortisol:** ↓ (social support buffers HPA). DERIVED.

### 3.13 Laugh
- **Endorphin (central μ-opioid):** ↑ endogenous opioid release measured by PET ([11C]carfentanil) after social laughter.\[6\] MEASURED (central, PET, n=12 males); Manninen et al. 2017, *J Neurosci* 37:6125, PMID 28536272. Not a plasma value.
- **Cortisol:** ↓ (modest). DERIVED.

### 3.14 Mating / orgasm
- **Prolactin:** ↑ · immediate post-orgasm rise, **still elevated 60 min** later. MEASURED; Krüger et al. 2003, *J Endocrinol* 177:57, PMID 12697037; Exton et al. 2001, PMID 11166491.
- **Adrenaline/Noradrenaline:** ↑ transient peri-orgasm, rapid decline. MEASURED; Krüger et al. 2003, PMID 12697037.
- **Oxytocin:** ↑ peri-orgasm (inconsistent, often non-significant). MEASURED + CAVEAT; Krüger et al. 2003.
- **Dopamine:** ↑ (central reward). PROXY.
- **Testosterone:** small/variable. MEASURED (weak).

### 3.15 Confront / argue
- **Adrenaline/Noradrenaline:** ↑ within seconds-minutes (acute sympathetic). MEASURED; TSST literature (Section 4).
- **Cortisol:** ↑ peak ~10–20 min post-stressor. MEASURED; Kirschbaum et al. 1993 / Goodman et al. 2017.
- **Testosterone:** variable (status/aggression context). MEASURED (weak).

### 3.16 Rest / relaxation
- **Cortisol:** ↓ toward nadir. MEASURED.
- **Catecholamines:** ↓ toward supine baseline (t½ ~2 min, fast). MEASURED.

### 3.17 Court (meeting a potential mate)
- **Testosterone:** ↑ modest/variable in men interacting with potential mates. MEASURED (weak/heterogeneous).
- **Dopamine:** ↑ (reward/anticipation proxy). PROXY.
- **Cortisol:** ↑ (arousal). DERIVED.

### 3.18 Flee
- Model as **acute threat (Section 4) + intense exertion (Section 3.8)** superposed: catecholamines ↑↑ fast, cortisol ↑ ~10–20 min. MEASURED (composite).

### 3.19 Praise someone (give praise) / 3.20 Reject someone (act of rejecting) / 3.21 Isolate oneself / 3.22 Attack
- **No validated acute human hormone time courses** exist for *being the actor* of praising, rejecting, self-isolating, or attacking as discrete endocrine events. The receiving side (being praised / being rejected / being isolated / being attacked) has better data — see Section 4. For attack/aggression as an actor, use the confront/compete catecholamine+cortisol template (Sections 3.15, 3.23). **State plainly: actor-side parameters are MODELLING ASSUMPTIONS**, not measured.

### 3.23 Compete (with win/lose outcomes)
- **Testosterone (winner vs loser):** ↑ in winners vs losers but **small and highly heterogeneous: meta-analytic D ≈ 0.20**\[7\] (field d≈0.43; lab d≈0.08; significant mainly in men). MEASURED META-ANALYSIS; Geniole et al. 2017, *Horm Behav* 92:37, PMID 27720891. **CORRECTION:** README's "winning raises testosterone for hours" overstates a small, context-dependent, often-null effect — flag as a replication/effect-size controversy.
- **Cortisol:** ↑ with competition stress (outcome-dependent). MEASURED.

---

## 4. PASSIVE / SOCIAL EVENTS (receiving side)

### 4.1 Social-evaluative threat / rejection (Trier Social Stress Test)
- **Salivary cortisol:** ↑ · **2–3× in 70–80% of subjects**; peak **~10–20 min after cessation** of the ~10-min stressor (i.e., ~+20–30 min from onset); return to baseline **~60–90 min**. MEASURED; Kirschbaum et al. 1993, *Neuropsychobiology* 28:76; Goodman et al. 2017 meta-analysis; Allen et al. 2017 (TSST guide).
- **ACTH:** peaks at end of stressor (~0 min post), baseline within ~40 min. MEASURED.
- **Adrenaline/Noradrenaline:** ↑ rapid, peak during/immediately after stressor, fast decline (t½ ~2 min). MEASURED.
- Use these TSST curves as the canonical template for confront/argue/flee/being-attacked psychosocial components.

### 4.2 Being attacked / acute threat / predator
- Catecholamines ↑↑ within seconds (sympatho-adrenal), cortisol ↑ ~10–20 min. MEASURED composite (TSST + threat literature).

### 4.3 Receiving praise / status gain
- No clean validated acute hormone time course; may overlap reward-dopamine (proxy) and small testosterone/status effects (heterogeneous). MODELLING ASSUMPTION + Geniole et al. 2017 for the status-testosterone caveat.

### 4.4 Social isolation
- **CORRECTION:** The README claim that "isolation raises cortisol" lacks a validated acute human time course; chronic loneliness has mixed associations with diurnal cortisol slope, not a discrete pulse. Flag as unsupported for an acute half-sine. MODELLING ASSUMPTION.

### 4.5 Injury / pain
- Catecholamines + cortisol ↑ acute (nociceptive stress); β-endorphin ↑. DERIVED/MEASURED (stress-response literature).

### 4.6 Childbirth
- **Oxytocin:** ↑↑ pulsatile (labour); **Prolactin, catecholamines, cortisol** ↑. MEASURED + OT assay caveat.

### 4.7 Reward better than expected / omitted reward (reward prediction error)
- **Dopamine (central):** phasic **burst (~100–500 ms latency)** to better-than-expected reward; **dip/pause** to omitted reward, at the expected reward time. MEASURED (primate electrophysiology); Schultz, Dayan & Montague 1997, *Science* 275:1593, PMID 9054347. PROXY for this model — sub-second, not plasma.

---

## 5. INTERNAL STATES

| State | Signal(s) | Direction / magnitude / timing | Label / source |
|---|---|---|---|
| Empty stomach / preprandial | Ghrelin ↑ | +~78% rise before meals, ~nearly 2× | MEASURED; Cummings et al. 2001, PMID 11473029 |
| Habitual meal time (anticipatory) | Ghrelin ↑ | learned preprandial surge at customary times | MEASURED; Cummings et al. 2001 |
| Prolonged fasting | Ghrelin ↑, Insulin ↓, Glucose ↓ | ghrelin rises over hours–days of fasting | MEASURED |
| Fat gain | Leptin ↑ | serum leptin 31.3±24.1 ng/mL in obese vs 7.5±9.3 ng/mL in normal-weight; r=0.85 (P<0.001) with % body fat | MEASURED; Considine RV et al. 1996, *N Engl J Med* 334(5):292, PMID 8532024 (n=275) |
| Illness / infection | Cortisol ↑, (cytokine-driven) | acute-phase HPA activation | DERIVED |
| Menstrual cycle | Estradiol, Progesterone | see Section 8 | MEASURED; Stricker et al. 2006, PMID 16776638 |
| Puberty | Testosterone/Estradiol ↑ | large developmental rise over years | MEASURED |
| Ageing | Testosterone ↓ **~1.6%/yr total (2–3%/yr free)**;\[8\] Melatonin ↓ | within-person decline | MEASURED; Feldman et al. 2002, *JCEM* 87:589, PMID 11836290 |

---

## 6. ENVIRONMENT — stimuli, dose-response, and re-sampling intervals

### 6.1 Time of day (24-h circadian profiles)
- **Cortisol:** acrophase early morning (~awakening), nadir around midnight; diurnal amplitude large (peak ~5× nadir). MEASURED; Brown et al. 2001, PMID 11171600 (15–21 pulses/day).
- **Melatonin:** onset ~21:00–22:00 (DLMO), peak ~02:00–04:00, offset after wake. MEASURED; St Hilaire et al. 2007, PMID 17803528.
- **Testosterone:** diurnal, morning peak, ~25–30% amplitude in young men. MEASURED.
- **Prolactin:** nocturnal/sleep rise. **Leptin:** nocturnal peak. **Ghrelin:** rises through day to ~01:00 zenith, nadir ~09:00. MEASURED; Cummings et al. 2001.
- **Vasopressin:** modest nocturnal rise. MEASURED.
- **Re-sampling interval:** circadian drive changes slowly → **re-sample 5–15 min**.

### 6.2 Light intensity (lux) → melatonin suppression
- **Dose-response:** logistic; Zeitzer et al. 2000 (*J Physiol* 526:695, PMID 10922269) found "half of the maximum-phase resetting and melatonin-suppression responses are achieved at light levels of only ∼100 lux. Nearly all of the change from no responsiveness to maximal responsiveness occurred between 30 and 300 lux." MEASURED.
- **Time course:** suppression begins within minutes of light onset, substantial within ~10–20 min; recovery over tens of minutes after light off. MEASURED.
- **Newer data show even higher sensitivity:** Phillips et al. 2019 (*PNAS* 116:12019) reported "50% suppression of melatonin occurred at <30 lux" and "observed >50% melatonin suppression at 30 lux" — markedly more sensitive than Zeitzer's ~100 lux. MEASURED.
- **Typical illuminances (lux) for the environment model (MEASURED/standard):** direct sunlight 32,000–100,000; full daylight (shade) ~10,000–25,000; overcast day ~1,000–10,000; sunrise/sunset ~400; indoor office 300–500; living room ~50–200; twilight ~10; firelight/candle ~1–10 (single candle ~1 lux at ~1 m); full moon ~0.1–0.3; starlight ~0.001.
- **Bright light & serotonin / morning light & cortisol:** bright light is associated with higher serotonergic turnover (proxy; not plasma) and morning light augments the CAR. DERIVED/PROXY; flag brain-vs-blood caveat.
- **Re-sampling interval:** melatonin reacts fast → **re-sample light every 1–5 min**.

### 6.3 Darkness
- Permits melatonin rise (releases the suppression term). Model as absence of the light-suppression input. MEASURED (inverse of 6.2).

### 6.4 Ambient heat / sweating / dehydration
- **Vasopressin vs osmolality:** AVP release threshold **~280–285 mOsm/kg**, then **linear: +0.4–1.0 pg/mL per +1 mOsm/kg**; a **1% osmolality rise** triggers measurable AVP. MEASURED; Robertson (Zerbe & Robertson); systematic review Bichet-style, threshold 284.3 ± 0.71 mOsm/kg.\[9\]
- **Thirst threshold:** ~**285 mOsm/kg** (slope ~0.5 cm VAS per mOsm/kg); historically cited ~290–295. MEASURED; Thompson et al. 1986, PMID 3791867;\[10\] systematic review *Perioper Med* 2017.
- **Sweat rates:** typical 0.5–1.5 L/h, up to ~2–3 L/h in heat (standard exercise-physiology range). MEASURED.
- **Re-sampling interval:** AVP tracks osmolality over minutes → **re-sample 5–10 min**.

### 6.5 Cold — sudden and sustained
- **Cold-water immersion (14 °C, 1 h):** **noradrenaline +530%, dopamine +250%, adrenaline unchanged**, metabolic rate +350%; cortisol unchanged/tended down. MEASURED; Šrámek et al. 2000, *Eur J Appl Physiol* 81:436, PMID 10751106.
- **Onset:** NA rises within minutes of cold exposure. **Re-sampling interval: 1–5 min.**

### 6.6 Threat / predator
- See Section 4.2: catecholamines ↑↑ fast, cortisol ↑ 10–20 min. MEASURED composite.

### 6.7 Other environment (model if well supported)
- **Noise, humidity, altitude/hypoxia, season/photoperiod:** altitude/hypoxia raises catecholamines and EPO (well supported); seasonal photoperiod shifts melatonin duration (well supported). Noise/humidity acute hormone curves are weaker — treat as MODELLING ASSUMPTIONS unless a specific source is added.

### 6.8 Summary — recommended fixed re-sampling interval `T` per environmental factor

| Factor | Governing signal | Reaction speed | Recommended T |
|---|---|---|---|
| Light intensity | melatonin suppression | minutes | **1–5 min** |
| Cold | noradrenaline | minutes | **1–5 min** |
| Heat/dehydration | vasopressin↔osmolality | minutes–tens of min | **5–10 min** |
| Acute threat | catecholamines | seconds | **0.5–2 min** |
| Time-of-day circadian | cortisol/melatonin phase | slow | **5–15 min** |
| Season/photoperiod | melatonin duration | days | **hours–daily** |

---

## 7. Lightweight published models that justify this approach

- **Two-process model of sleep (Process S/C):** homeostatic sleep pressure rises during wake (τ ≈ **18.2 h**) and decays during sleep (τ ≈ **4.2 h**); standard parameters χ_s=4.2 h, χ_w=18.2 h, upper/lower thresholds H⁺=0.67, H⁻=0.17.\[11\] MEASURED; Borbély 1982, *Hum Neurobiol* 1:195; Daan, Beersma & Borbély 1984, *Am J Physiol* 246:R161. Use for adenosine/sleep-pressure signal — **not** a half-sine.
- **Minimal/Bergman glucose-insulin model:** low-dimensional ODEs for glucose-insulin dynamics; appropriate lightweight substitute for the eat-meal glucose/insulin pair. MODELLING; Bergman RN, Ider YZ, Bowden CR, Cobelli C. Quantitative estimation of insulin sensitivity. *Am J Physiol* 1979;236(6):E667–E677.
- **Cortisol pulsatile secretion-elimination:** stochastic diurnal cortisol model, **15–21 secretory pulses/day**,\[12\] clearance half-life ~80 min.\[13\] MEASURED; Brown, Meehan & Dempster 2001, PMID 11171600. Supports modelling cortisol as summed pulses (your half-sine superposition) with an elimination term.
- **St Hilaire melatonin model:** physiologically-based plasma+saliva melatonin with ocular light suppression and circadian coupling (extends Brown et al.; uses Kronauer light input). MEASURED; St Hilaire et al. 2007, *J Pineal Res* 43:294, PMID 17803528.\[14\] Supports the lux→melatonin suppression term and fixed light re-sampling.

---

## 8. Reproductive / cyclic reference values (for menstrual phases, Section 5/6)

From Stricker et al. 2006 (*Clin Chem Lab Med* 44:883, PMID 16776638; 20 women, days counted from LH peak = day 0), median (5th–95th pct):

| Phase (days vs LH peak) | Estradiol | Progesterone |
|---|---|---|
| Early follicular (−15…−6) | ~150 pmol/L | 0.64 (0.32–1.59) nmol/L |
| Late follicular / preovulatory peak (day 0) | 671 (482–1425) pmol/L (~183 pg/mL) | 2.54 (1.24–4.13) nmol/L |
| Early luteal (+1…+4) | 313 (178–566) pmol/L | 13.67 (3.15–39.65) nmol/L |
| Mid-luteal peak (+5…+9) | ~496 pmol/L (~135 pg/mL) | **36.25 (21.21–54.28) nmol/L** (~11.4 ng/mL) |
| Late luteal (+10…+14) | declining | 13.99 (1.96–49.18) nmol/L |

MEASURED; Stricker et al. 2006, PMID 16776638. Model estradiol as a broad periovulatory half-sine peaking at day 0 and progesterone as a luteal half-sine peaking mid-luteal (~day +7).

---

## 9. Controversies & README corrections (read before trusting any value)

1. **Peripheral oxytocin assays:** unextracted EIA/ELISA values are 10–100× higher than extracted RIA and may be uncorrelated with true OT. Treat all oxytocin magnitudes as **qualitative**. McCullough, Churchland & Mendez 2013, *Neurosci Biobehav Rev* 37:1485.
2. **Cortisol awakening response validity:** real but highly sampling-sensitive; requires strict awakening-time control. Stalder et al. 2016, PMID 26657641.
3. **Winner effect / testosterone:** small (D≈0.20), heterogeneous, mostly in men/field settings, weak/null in lab. **README's multi-hour T surge is an overstatement.** Geniole et al. 2017, PMID 27720891.
4. **Blood vs brain for dopamine, serotonin, noradrenaline, endorphin:** plasma does not index brain transmission; dopamine/serotonin here are **proxies** calibrated from behaviour/PET timing, not assays.
5. **README-specific contradictions to override:** eating does **not** raise serotonin for hours; winning does **not** raise testosterone for hours; isolation does **not** have a validated acute cortisol pulse. Do not encode these as the README table states.
6. **Uniform decay = 1:** unphysiological; replace with per-signal `k = ln2/t½` (Section 2).

---

## 10. Quick-reference calibration table (one row per high-confidence stimulus×signal)

| Stimulus | Signal | Dir | Latency | Time-to-peak/nadir | Duration | Magnitude | Source (PMID) |
|---|---|---|---|---|---|---|---|
| Wake | Cortisol (CAR) | ↑ | 0 | 30–45 min | ~60 min | +38–75% (≤156%) | 26657641 |
| Sleep | Process S | ↓ | 0 | τ=4.2 h decay | hours | to baseline | Daan 1984 |
| Sleep deprivation | Ghrelin | ↑ | hours | — | days | +28% | 15583226 |
| Sleep deprivation | Leptin | ↓ | hours | — | days | −18% | 15583226 |
| Sleep deprivation | Testosterone | ↓ | 1 wk | — | — | −10–15% | 21632481 |
| Mixed meal | Ghrelin | ↓ | 0 | <60 min | ~2–3 h | trough | 11473029 |
| Mixed meal | Glucose | ↑ | 10 min | 30–60 min | 2–3 h | +30–60% | OGTT |
| Drink water | Vasopressin | ↓ | <3 min | ~15 min | ~30 min | −40–50% | 3791867 |
| Intense exercise | Noradrenaline | ↑ | min | end of bout | mins post | ×1.5–>20 | 18416594 |
| Cold immersion 14°C | Noradrenaline | ↑ | min | ~end 1 h | — | +530% | 10751106 |
| TSST / threat | Cortisol | ↑ | 0 | +10–20 min post | 60–90 min | ×2–3 | Kirschbaum 1993 |
| Orgasm | Prolactin | ↑ | 0 | post-orgasm | >60 min | substantial | 12697037 |
| Suckling | Prolactin | ↑ | 0 | 15–45 min | 30+ min | ~×2 | 3949949 |
| Suckling | Oxytocin | ↑ | <1 min | pulses in 10 min | pulsatile | pulsatile | 3949949 |
| Laughter | β-endorphin (PET) | ↑ | min | — | — | central release | 28536272 |
| Compete-win | Testosterone | ↑ | 0 | post | — | D≈0.20 (small) | 27720891 |
| Ageing | Testosterone | ↓ | — | — | years | −1.6%/yr | 11836290 |
| Light | Melatonin | ↓ | min | 10–20 min | mins recovery | ED50~25–100 lux | 10922269 |
| Cold water | Dopamine (plasma) | ↑ | min | ~end 1 h | — | +250% | 10751106 |

---

*End of specification. All magnitudes should be re-checked against the cited primary source before final numerical calibration of `a` and `b`. Where a value is labelled PROXY, ANIMAL-ONLY or MODELLING ASSUMPTION, it must not be presented to end-users as a measured human plasma value.*

## Fontes

1. [Assessment of the cortisol awakening response: Expert consensus guidelines](https://file.medtrib.cn/pdf/64e188c2-a406-4d04-a860-d8b6254f262f/2015%20ISPNE%E4%B8%93%E5%AE%B6%E5%85%B1%E8%AF%86%E6%8C%87%E5%8D%97%EF%BC%9A%E7%9A%AE%E8%B4%A8%E9%86%87%E8%A7%89%E9%86%92%E5%8F%8D%E5%BA%94%E7%9A%84%E8%AF%84%E4%BC%B0.pdf)
2. [(PDF) A Preprandial Rise in Plasma Ghrelin Levels Suggests a Role in Meal Initiation in Humans](https://www.researchgate.net/publication/11869670_A_Preprandial_Rise_in_Plasma_Ghrelin_Levels_Suggests_a_Role_in_Meal_Initiation_in_Humans)
3. [Downward resetting of the osmotic threshold for thirst in patients with SIADH](https://journals.physiology.org/doi/full/10.1152/ajpendo.00033.2004)
4. [Maternal plasma levels of oxytocin during breastfeeding—A systematic review - PMC](https://pmc.ncbi.nlm.nih.gov/articles/PMC7406087/)
5. [A prospective longitudinal study of the release of oxytocin and prolactin in response to infant suckling in long term lactation - PubMed](https://ncbi.nlm.nih.gov/pubmed/3949949)
6. [Google Scholar](https://scholar.google.com/scholar_lookup?doi=10.1523%2FJNEUROSCI.0688-16.2017&amp=&pmid=28536272)
7. [Effects of competition outcome on testosterone concentrations in humans: An updated meta-analysis - PubMed](https://pubmed.ncbi.nlm.nih.gov/27720891)
8. [Google Scholar](https://scholar.google.com/scholar_lookup?title=Age+trends+in+the+level+of+serum+testosterone+and+other+hormones+in+middle-aged+men:+longitudinal+results+from+the+Massachusetts+male+aging+study&amp=&author=HA+Feldman&amp=&author=C+Longcope&amp=&author=CA+Derby&amp=&publication_year=2002&amp=&journal=J+Clin+Endocrinol+Metab&amp=&volume=87&amp=&pages=589-598)
9. [Disorders of Water Balance - Brenner and Rector's The Kidney, 8th ed](https://doctorlib.org/nephrology/kidney/14.html)
10. [The osmotic thresholds for thirst and vasopressin release are similar in healthy man - PubMed](https://pubmed.ncbi.nlm.nih.gov/3791867/)
11. [The two-process model: How simple, complex, unique is it from a mathematical perspective?](https://www.biorxiv.org/content/10.1101/2025.01.22.634299v1.full)
12. [A stochastic differential equation model of diurnal cortisol patterns](https://journals.physiology.org/doi/full/10.1152/ajpendo.2001.280.3.e450)
13. [Deconvolution - IEEE Pulse](https://www.embs.org/pulse/articles/deconvolution/)
14. [A physiologically based mathematical model of melatonin including ocular light suppression and interactions with the circadian pacemaker — Physiome Model Repository](https://models.cellml.org/exposure/f2c0c0fd4454565406b48a6d8a876b59/sthilaire_gronfier_zeitzer_klerman_2007.cellml/view)
