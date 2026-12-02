#include "Skill.h"

#include "Character.h"
#include "StatusEffect.h"

bool Skill::ready(const Character& user) const {
    return remaining_ == 0 && user.mp() >= mpCost_;
}

void Skill::pay(Character& user) {
    user.spendMp(mpCost_);
    remaining_ = cooldown_;
}

bool Skill::use(Character& user, Character& target) {
    if (!ready(user)) return false;
    pay(user);
    execute(user, target);
    return true;
}

bool Skill::useOnAll(Character& user, std::vector<Character*>& targets) {
    if (!ready(user)) return false;
    pay(user);
    for (Character* t : targets) {
        if (t->alive()) execute(user, *t);
    }
    return true;
}

void AttackSkill::execute(Character& user, Character& target) {
    int raw = static_cast<int>(user.attack() * multiplier_);
    int dealt = target.takeDamage(raw);
    std::string msg = "  " + user.name() + " uses " + name() + " on " + target.name() + ": ";
    msg += dealt > 0 ? std::to_string(dealt) + " damage" : "blocked by the shield";
    if (!target.alive()) msg += "  -- " + target.name() + " is down!";
    ui::print(msg);
}

std::string AttackSkill::describe() const {
    return "attack x" + std::to_string(multiplier_).substr(0, 3);
}

void HealSkill::execute(Character& user, Character& target) {
    int healed = target.heal(power_ + user.attack());
    ui::print("  " + user.name() + " uses " + name() + " on " + target.name() + ": +" +
              std::to_string(healed) + " HP");
}

std::string HealSkill::describe() const {
    return "heal " + std::to_string(power_) + " + attack";
}

void ShieldSkill::execute(Character& user, Character& target) {
    target.addEffect(std::make_unique<ShieldEffect>(points_));
    ui::print("  " + user.name() + " uses " + name() + " on " + target.name() +
              ": shield " + std::to_string(points_));
}

std::string ShieldSkill::describe() const {
    return "shield " + std::to_string(points_);
}

void PoisonSkill::execute(Character& user, Character& target) {
    target.addEffect(std::make_unique<PoisonEffect>(damage_, turns_));
    ui::print("  " + user.name() + " uses " + name() + " on " + target.name() +
              ": poison " + std::to_string(damage_) + " x " + std::to_string(turns_) + " turns");
}

std::string PoisonSkill::describe() const {
    return "poison " + std::to_string(damage_) + " x" + std::to_string(turns_);
}
