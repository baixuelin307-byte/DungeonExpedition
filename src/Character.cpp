#include "Character.h"

#include "Item.h"
#include "Skill.h"

Character::Character(std::string name, int hp, int mp, int attack, int defense)
    : name_(std::move(name)),
      baseMaxHp_(hp),
      maxMp_(mp),
      baseAttack_(attack),
      baseDefense_(defense),
      hp_(hp),
      mp_(mp) {}

Character::~Character() = default;

int Character::maxHp() const {
    return baseMaxHp_ + (equipment_ ? equipment_->hpBonus() : 0);
}
int Character::attack() const {
    return baseAttack_ + (equipment_ ? equipment_->attackBonus() : 0);
}
int Character::defense() const {
    return baseDefense_ + (equipment_ ? equipment_->defenseBonus() : 0);
}

int Character::takeDamage(int rawDamage) {
    int damage = std::max(1, rawDamage - defense());
    for (auto& effect : effects_) damage = effect->absorb(damage);
    hp_ = std::max(0, hp_ - damage);
    return damage;
}

int Character::loseHp(int amount) {
    int lost = std::min(amount, hp_);
    hp_ -= lost;
    return lost;
}

int Character::heal(int amount) {
    int healed = std::max(0, std::min(amount, maxHp() - hp_));
    hp_ += healed;
    return healed;
}

void Character::restoreMp(int amount) { mp_ = std::min(maxMp_, mp_ + amount); }

bool Character::spendMp(int amount) {
    if (mp_ < amount) return false;
    mp_ -= amount;
    return true;
}

void Character::addEffect(std::unique_ptr<StatusEffect> effect) {
    effects_.push_back(std::move(effect));
}

void Character::beginTurn() {
    for (auto& effect : effects_) {
        effect->onTurnStart(*this);
        if (!alive()) return;
    }
    for (auto& effect : effects_) effect->tick();
    effects_.erase(std::remove_if(effects_.begin(), effects_.end(),
                                  [](const std::unique_ptr<StatusEffect>& e) { return e->expired(); }),
                   effects_.end());
    for (auto& skill : skills_) skill->tickCooldown();
    restoreMp(2);
}

void Character::addSkill(std::unique_ptr<Skill> skill) { skills_.push_back(std::move(skill)); }

std::unique_ptr<Equipment> Character::equip(std::unique_ptr<Equipment> gear) {
    std::swap(equipment_, gear);
    hp_ = std::min(hp_, maxHp());
    return gear;
}

void Character::setHp(int hp) { hp_ = std::max(0, std::min(hp, maxHp())); }
void Character::setMp(int mp) { mp_ = std::max(0, std::min(mp, maxMp_)); }

void Character::fullRestore() {
    hp_ = maxHp();
    mp_ = maxMp_;
    clearEffects();
    for (auto& skill : skills_) skill->resetCooldown();
}

void Character::clearEffects() { effects_.clear(); }

std::string Character::status() const {
    std::string s = name_ + "  HP " + std::to_string(hp_) + "/" + std::to_string(maxHp()) +
                    "  MP " + std::to_string(mp_) + "/" + std::to_string(maxMp_);
    for (const auto& effect : effects_) s += " [" + effect->name() + "]";
    return s;
}

std::vector<std::string> Character::effectNames() const {
    std::vector<std::string> names;
    for (const auto& effect : effects_) names.push_back(effect->name());
    return names;
}
