#pragma once
#include "Common.h"

class Character;

enum class TargetType { Enemy, Ally, Self };

class Skill {
public:
    Skill(std::string name, int mpCost, int cooldown, TargetType target)
        : name_(std::move(name)), mpCost_(mpCost), cooldown_(cooldown), target_(target) {}
    virtual ~Skill() = default;

    virtual void execute(Character& user, Character& target) = 0;
    virtual std::string describe() const = 0;

    const std::string& name() const { return name_; }
    int mpCost() const { return mpCost_; }
    int cooldown() const { return cooldown_; }
    int remaining() const { return remaining_; }
    TargetType target() const { return target_; }

    bool ready(const Character& user) const;
    bool use(Character& user, Character& target);
    bool useOnAll(Character& user, std::vector<Character*>& targets);
    void tickCooldown() { if (remaining_ > 0) --remaining_; }
    void resetCooldown() { remaining_ = 0; }

private:
    void pay(Character& user);

    std::string name_;
    int mpCost_;
    int cooldown_;
    int remaining_ = 0;
    TargetType target_;
};

class AttackSkill : public Skill {
public:
    AttackSkill(std::string name, double multiplier, int mp, int cd,
                TargetType t = TargetType::Enemy)
        : Skill(std::move(name), mp, cd, t), multiplier_(multiplier) {}
    void execute(Character& user, Character& target) override;
    std::string describe() const override;

private:
    double multiplier_;
};

class HealSkill : public Skill {
public:
    HealSkill(std::string name, int power, int mp, int cd, TargetType t = TargetType::Ally)
        : Skill(std::move(name), mp, cd, t), power_(power) {}
    void execute(Character& user, Character& target) override;
    std::string describe() const override;

private:
    int power_;
};

class ShieldSkill : public Skill {
public:
    ShieldSkill(std::string name, int points, int mp, int cd, TargetType t = TargetType::Ally)
        : Skill(std::move(name), mp, cd, t), points_(points) {}
    void execute(Character& user, Character& target) override;
    std::string describe() const override;

private:
    int points_;
};

class PoisonSkill : public Skill {
public:
    PoisonSkill(std::string name, int damage, int turns, int mp, int cd)
        : Skill(std::move(name), mp, cd, TargetType::Enemy), damage_(damage), turns_(turns) {}
    void execute(Character& user, Character& target) override;
    std::string describe() const override;

private:
    int damage_;
    int turns_;
};
