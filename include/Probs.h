#ifndef EA_HUMAN_SOCIETY_PROBS_H
#define EA_HUMAN_SOCIETY_PROBS_H

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <random>

typedef int8_t weightType;

inline std::mt19937 rng(42);  // fixed seed = reproductible execution

// Death Chance: returns true/false with probability of true = p
inline double h = 35.0, k = 0.03;
inline std::bernoulli_distribution death_dist(std::exp(-std::pow(k * h, 2)));
inline bool randomDeath(){ return death_dist(rng); }

// Dano de machucado com distribuição normal (média 10, desvio 3)
inline std::normal_distribution<double> dano(10.0, 3.0);
inline double d = std::max(0.0, dano(rng));

// Weighted Actions
inline std::uniform_int_distribution<weightType> weight_distr(-128, 127); // 127 = 12.7
inline weightType randomWeight(){ return weight_distr(rng); }

// ============================================================================
// <random> - Standard probability distributions (C++11 and later)
// ============================================================================
//
// --- Uniform -----------------------------------------------------------------
// std::uniform_int_distribution<int>(a, b)          Integers evenly spread on [a, b]
// std::uniform_real_distribution<double>(a, b)      Reals evenly spread on [a, b)
// std::generate_canonical<double, bits>(rng)        Real in [0, 1) (function, not a class)
//
// --- Bernoulli ---------------------------------------------------------------
// std::bernoulli_distribution(p)                    true with probability p
// std::binomial_distribution<int>(t, p)             Successes in t trials with probability p
// std::negative_binomial_distribution<int>(k, p)    Failures before k successes
// std::geometric_distribution<int>(p)               Failures before the first success
//
// --- Poisson -----------------------------------------------------------------
// std::poisson_distribution<int>(mean)              Events in a fixed interval
// std::exponential_distribution<double>(lambda)     Time between events (rate lambda)
// std::gamma_distribution<double>(alpha, beta)      Shape alpha, scale beta
// std::weibull_distribution<double>(a, b)            Shape a, scale b (lifetimes)
// std::extreme_value_distribution<double>(a, b)     Gumbel: location a, scale b
//
// --- Normal ------------------------------------------------------------------
// std::normal_distribution<double>(mean, stddev)    Gaussian
// std::lognormal_distribution<double>(m, s)         exp(X)
// std::chi_squared_distribution<double>(n)          n degrees of freedom
// std::cauchy_distribution<double>(a, b)            Location a, scale b (heavy tails)
// std::fisher_f_distribution<double>(m, n)          F distribution with m, n degrees of freedom
// std::student_t_distribution<double>(n)             t distribution with n degrees of freedom
//
// --- Sampling (custom shapes) ------------------------------------------------
// std::discrete_distribution<int>(w.begin(), w.end())
//     Index i chosen with probability w[i] / sum(w)
// std::piecewise_constant_distribution<double>(b.begin(), b.end(), w.begin())
//     Histogram: interval [b[i], b[i+1]), uniform inside it
// std::piecewise_linear_distribution<double>(b.begin(), b.end(), w.begin())
//     Density linear between points b[i], with density weights w[i] at each point
//
// ============================================================================
// Not in the standard (Boost.Random, <boost/random.hpp>)
// ============================================================================
// boost::random::beta_distribution<double>(alpha, beta)   Values in [0, 1]
// boost::random::triangular_distribution<double>(a, c, b) Min a, mode c, max b
// boost::random::laplace_distribution<double>(mean, beta) Double exponential
// boost::random::hyperexponential_distribution<double>    Mix of exponentials
// boost::random::non_central_chi_squared_distribution<double>(k, lambda)
// boost::random::uniform_on_sphere<double>(dim)           Values in [0, 1]
// ============================================================================

#endif
