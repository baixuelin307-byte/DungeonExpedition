#pragma once
#include <stdexcept>

#include "Common.h"

struct GameContext;

class Input {
public:
    virtual ~Input() = default;

    virtual int choose(const std::string& prompt, int lo, int hi) = 0;

    virtual int pick(const std::string& title, const std::vector<std::string>& labels,
                     bool back = false, const std::vector<bool>& enabled = {}) {
        (void)enabled;
        ui::print(title + ":");
        for (std::size_t i = 0; i < labels.size(); ++i)
            ui::print("  " + std::to_string(i + 1) + ") " + labels[i]);
        if (back) ui::print("  0) Back");
        return choose(title, back ? 0 : 1, static_cast<int>(labels.size()));
    }

    virtual void attach(const GameContext*) {}

    virtual void showEnd(const std::string& headline, bool victory) { (void)headline; (void)victory; }
    virtual bool automatic() const { return false; }
};

class ConsoleInput : public Input {
public:
    int choose(const std::string& prompt, int lo, int hi) override {
        while (true) {
            std::cout << prompt << " [" << lo << "-" << hi << "]: " << std::flush;
            std::string text;
            if (!std::getline(std::cin, text)) throw std::runtime_error("input closed");
            try {
                std::size_t used = 0;
                int value = std::stoi(text, &used);
                if (used == text.size() && value >= lo && value <= hi) return value;
            } catch (...) {
            }
            ui::print("Please enter a number from " + std::to_string(lo) + " to " + std::to_string(hi) + ".");
        }
    }
};

class AutoInput : public Input {
public:
    int choose(const std::string&, int lo, int hi) override {
        int value = randInt(lo, hi);
        ui::print("  > " + std::to_string(value));
        return value;
    }
    bool automatic() const override { return true; }
};
