#pragma once
#include "Common.h"

class Character;

class StatusEffect {
public:
    virtual ~StatusEffect() = default;
    virtual std::string name() const = 0;

    virtual void onTurnStart(Character&) {}

    virtual int absorb(int damage) { return damage; }
    void tick() { --turns_; }
    bool expired() const { return turns_ <= 0; }

protected:
    explicit StatusEffect(int turns) : turns_(turns) {}
    int turns_;
};

class ShieldEffect : public StatusEffect {
public:
    explicit ShieldEffect(int points, int turns = 3)
        : StatusEffect(turns), points_(points) {}
    std::string name() const override { return "Shield " + std::to_string(points_); }
    int absorb(int damage) override;

private:
    int points_;
};

class PoisonEffect : public StatusEffect {
public:
    PoisonEffect(int damagePerTurn, int turns)
        : StatusEffect(turns), damage_(damagePerTurn) {}
    std::string name() const override { return "Poison " + std::to_string(damage_); }
    void onTurnStart(Character& owner) override;

private:
    int damage_;
};
