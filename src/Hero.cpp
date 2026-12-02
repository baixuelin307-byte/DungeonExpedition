#include "Hero.h"

#include "Skill.h"

Warrior::Warrior() : Hero("Warrior", 120, 20, 14, 8) {
    addSkill(std::make_unique<AttackSkill>("Slash", 1.0, 0, 0));
    addSkill(std::make_unique<AttackSkill>("Power Strike", 1.8, 5, 2));
    addSkill(std::make_unique<ShieldSkill>("Guard", 20, 4, 2));
}

Mage::Mage() : Hero("Mage", 70, 40, 16, 3) {
    addSkill(std::make_unique<AttackSkill>("Staff Hit", 0.7, 0, 0));
    addSkill(std::make_unique<AttackSkill>("Fireball", 2.4, 10, 1));
    addSkill(std::make_unique<PoisonSkill>("Poison Cloud", 8, 4, 8, 2));
}

Healer::Healer() : Hero("Healer", 80, 40, 9, 5) {
    addSkill(std::make_unique<AttackSkill>("Smite", 1.0, 0, 0));
    addSkill(std::make_unique<HealSkill>("Heal", 25, 8, 0));
    addSkill(std::make_unique<ShieldSkill>("Barrier", 18, 6, 2));
}

std::unique_ptr<Hero> makeHero(const std::string& tag) {
    if (tag == "Warrior") return std::make_unique<Warrior>();
    if (tag == "Mage") return std::make_unique<Mage>();
    if (tag == "Healer") return std::make_unique<Healer>();
    return nullptr;
}
