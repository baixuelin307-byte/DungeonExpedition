#include "Item.h"

#include "Character.h"

std::string Equipment::describe() const {
    std::string s = name_ + " (";
    bool first = true;
    auto add = [&](const char* label, int v) {
        if (v == 0) return;
        if (!first) s += ", ";
        s += (v > 0 ? "+" : "") + std::to_string(v) + " " + label;
        first = false;
    };
    add("ATK", attack_);
    add("DEF", defense_);
    add("HP", hp_);
    return s + ")";
}

void HealthPotion::use(Character& target) {
    int healed = target.heal(40);
    ui::print("  " + target.name() + " drinks a Health Potion: +" + std::to_string(healed) + " HP");
}

void ManaPotion::use(Character& target) {
    int before = target.mp();
    target.restoreMp(15);
    ui::print("  " + target.name() + " drinks a Mana Potion: +" +
              std::to_string(target.mp() - before) + " MP");
}

std::unique_ptr<Item> makeItem(const std::string& tag) {
    if (tag == "HealthPotion") return std::make_unique<HealthPotion>();
    if (tag == "ManaPotion") return std::make_unique<ManaPotion>();
    return nullptr;
}
