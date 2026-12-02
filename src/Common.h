#pragma once

#include <algorithm>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace ui {

inline std::function<void(const std::string&)>& sink() {
    static std::function<void(const std::string&)> s;
    return s;
}
inline bool graphical() { return static_cast<bool>(sink()); }

inline void print(const std::string& s) {
    if (sink()) sink()(s);
    else std::cout << s << '\n';
}

inline void dump(const std::string& s) { if (!sink()) std::cout << s << '\n'; }
inline void line() { if (!sink()) std::cout << std::string(56, '-') << '\n'; }
}

inline std::mt19937& rng() {
    static std::mt19937 gen{std::random_device{}()};
    return gen;
}
inline void seedRng(unsigned seed) { rng().seed(seed); }
inline int randInt(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng());
}
