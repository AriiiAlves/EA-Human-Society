#ifndef EA_HUMAN_SOCIETY_UTILS_H
#define EA_HUMAN_SOCIETY_UTILS_H

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

// ----------------------- Conversions -----------------------

// Time of day, in seconds since midnight, as decimal hours. 30600 -> 8.5, that is 08:30.
inline double hours(double secondsSinceMidnight) {
    return secondsSinceMidnight / 3600.0;
}

// A percentage of a reference level, in level units. Limited to +-100% of it.
// Ex: levelUnits(20.0, H0) is a fifth of H0.
inline double levelUnits(double percent, double referential) {
    return std::clamp(percent / 100.0, -1.0, 1.0) * referential;
}

// Bidiretional unordered_map
template <typename L, typename R>
class Bimap {
    std::unordered_map<L, R> left_;
    std::unordered_map<R, L> right_;
public:
    Bimap(std::initializer_list<std::pair<L, R>> init) {
        for (const auto& [l, r] : init) insert(l, r);
    }

    void insert(const L& l, const R& r) {
        if (left_.count(l) || right_.count(r))
            throw std::logic_error("chave duplicada no Bimap");
        left_.emplace(l, r);
        right_.emplace(r, l);
    }

    const R& byId(const L& l) const { return left_.at(l); }
    const L& byLabel(const R& r) const { return right_.at(r); }
    std::size_t size() const { return left_.size(); }
};

/*
Usage:

const Bimap<int, std::string> actions = {
    {0, "eat"}, {1, "drink"}, {2, "talk"}, {3, "sleep"}, {4, "rest"},
    {5, "touch"}, {6, "flee"}, {7, "confront"}, {8, "court"}, {9, "mate"},
};

actions.byId(2)         -> "talk"
actions.byLabel("flee") -> 6
actions.size()          -> 10
*/

#endif
