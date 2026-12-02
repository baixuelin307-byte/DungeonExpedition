#include "StatusEffect.h"

#include "Character.h"

int ShieldEffect::absorb(int damage) {
    int taken = std::min(points_, damage);
    points_ -= taken;
    if (points_ <= 0) turns_ = 0;
    return damage - taken;
}

void PoisonEffect::onTurnStart(Character& owner) {
    int lost = owner.loseHp(damage_);
    ui::print("  " + owner.name() + " takes " + std::to_string(lost) + " poison damage.");
}
