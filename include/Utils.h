#ifndef EA_HUMAN_SOCIETY_UTILS_H
#define EA_HUMAN_SOCIETY_UTILS_H

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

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

    const R& byLeft(const L& l) const { return left_.at(l); }
    const L& byRight(const R& r) const { return right_.at(r); }
    std::size_t size() const { return left_.size(); }
};

/*
Usage:

const Bimap<int, std::string> actions = {
    {0, "eat"}, {1, "drink"}, {2, "talk"}, {3, "sleep"}, {4, "rest"},
    {5, "touch"}, {6, "flee"}, {7, "confront"}, {8, "court"}, {9, "mate"},
};

actions.byLeft(2)        -> "talk"
actions.byRight("flee") -> 6
actions.size()          -> 10
*/

#endif
