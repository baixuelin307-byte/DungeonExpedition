#pragma once
#include "Hero.h"
#include "Item.h"

class Party {
public:
    void add(std::unique_ptr<Hero> hero) { heroes_.push_back(std::move(hero)); }
    std::vector<std::unique_ptr<Hero>>& members() { return heroes_; }
    const std::vector<std::unique_ptr<Hero>>& members() const { return heroes_; }

    std::vector<Character*> living() {
        std::vector<Character*> out;
        for (auto& h : heroes_) if (h->alive()) out.push_back(h.get());
        return out;
    }
    bool allDown() const {
        for (const auto& h : heroes_) if (h->alive()) return false;
        return true;
    }
    void restAll() {
        for (auto& h : heroes_) h->fullRestore();
    }

    void reviveFallen(int percent) {
        for (auto& h : heroes_) {
            if (!h->alive()) {
                h->setHp(h->maxHp() * percent / 100);
                ui::print("  " + h->name() + " gets back on their feet.");
            }
            h->clearEffects();
        }
    }
    void print() const {
        for (const auto& h : heroes_) {
            std::string line = "  " + h->status();
            if (h->equipment()) line += "  {" + h->equipment()->describe() + "}";
            ui::dump(line);
        }
    }

private:
    std::vector<std::unique_ptr<Hero>> heroes_;
};
